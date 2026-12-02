modded class SCR_ChimeraCharacter
{
	
	protected ref array<string> m_test = {};
	
	// Key = ShopType_ShopId (e.g. clothing_1)
	protected ref map<string, string> m_aShopCacheData = new map<string, string>();
	protected ref map<string, int> m_iShopCacheTimeStamp = new map<string, int>();
	protected int m_iCurrentShopId = 0;
	protected string m_currentCacheKey = "";
	protected static const int m_iShopCacheExpire = 300;
	protected static const int SHOP_LOAD_TIMEOUT_SEC = 10;
	protected int m_iShopLoadPendingUntil = 0;

	// Item shop limits shared by UI feedback and server enforcement.
	static const int ITEM_SHOP_MAX_BUY_QUANTITY = 15;
	static const int ITEM_SHOP_MAX_SELL_QUANTITY = 1000;
	protected static const int ITEM_SHOP_TXN_TIMEOUT_SEC = 20;
	// Minimum gap between accepted checkouts (item cart, single item, outfit).
	static const int SHOP_CHECKOUT_COOLDOWN_MS = 5000;

	// Server-only in-flight guard for item shop transactions (value state only).
	protected int m_iItemShopTxnRequestId;
	protected int m_iItemShopTxnPendingUntil;
	// Server-only tick of the last accepted checkout; 0 = none yet.
	protected int m_iShopLastCheckoutTick;

	// Client-side notification for the open shop UI: (bool success, bool selling)
	protected ref ScriptInvoker m_OnItemShopTxn;

	ScriptInvoker GetOnItemShopTxn()
	{
		if (!m_OnItemShopTxn) m_OnItemShopTxn = new ScriptInvoker();
		return m_OnItemShopTxn;
	}

	// The payer is always the requesting character; the server derives it.
	void PurchaseItems(int quantity, int shopId, int shopItemId)
	{
		if (IsDeleted()) return;
		if (quantity < 1 || quantity > ITEM_SHOP_MAX_BUY_QUANTITY) return;
		Rpc(RpcAsk_PurchaseItems, quantity, shopId, shopItemId);
	}

	protected bool TryBeginItemShopTxn(out int requestId)
	{
		requestId = 0;
		int now = System.GetUnixTime();
		if (m_iItemShopTxnPendingUntil > now) return false;
		requestId = RL_ItemShopTxnHelper.NextRequestId();
		m_iItemShopTxnRequestId = requestId;
		m_iItemShopTxnPendingUntil = now + ITEM_SHOP_TXN_TIMEOUT_SEC;
		return true;
	}

	//! Checkout variant of TryBeginItemShopTxn: also enforces SHOP_CHECKOUT_COOLDOWN_MS
	//! between accepted purchases. Rejects (and notifies) on failure.
	protected bool TryBeginShopCheckout(out int requestId)
	{
		requestId = 0;
		int now = System.GetTickCount();
		if (m_iShopLastCheckoutTick != 0)
		{
			int remainingMs = SHOP_CHECKOUT_COOLDOWN_MS - (now - m_iShopLastCheckoutTick);
			if (remainingMs > 0)
			{
				int remainingSec = (remainingMs + 999) / 1000;
				RejectItemShopRequest(string.Format("Please wait %1s before checking out again.", remainingSec));
				return false;
			}
		}
		if (!TryBeginItemShopTxn(requestId))
		{
			RejectItemShopRequest("Please wait for your last transaction.");
			return false;
		}
		m_iShopLastCheckoutTick = now;
		if (m_iShopLastCheckoutTick == 0) m_iShopLastCheckoutTick = 1;
		return true;
	}

	// Called by RL_ItemShopTxnHelper on the server when a transaction completes.
	void OnItemShopTxnFinished(int requestId)
	{
		if (requestId != m_iItemShopTxnRequestId) return;
		m_iItemShopTxnRequestId = 0;
		m_iItemShopTxnPendingUntil = 0;
	}

	void SendItemShopTxnResult(bool success, string prefab, int quantity, int totalPrice, bool selling)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_TransactCallbackItems, success, prefab, quantity, totalPrice, selling);
	}

	protected void RejectItemShopRequest(string reason)
	{
		Notify(reason, "SHOP", 5, RL_NotificationType.ERROR);
		Rpc(RpcDo_ItemShopRequestRejected);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ItemShopRequestRejected()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(false, false);
	}

	static const int ITEM_SHOP_MAX_CART_LINES = 8;
	static const int ITEM_SHOP_MAX_CART_ENTRIES = 40;

	// Cart checkout. Parallel arrays: entry i buys shop item itemIds[i] x quantities[i];
	// parents[i] is the index of the weapon entry it is fitted to, or -1 for a cart line.
	// The server re-resolves every ID, price and fit; nothing here is trusted.
	void PurchaseCart(int shopId, notnull array<int> itemIds, notnull array<int> quantities, notnull array<int> parents)
	{
		if (IsDeleted()) return;
		if (itemIds.IsEmpty() || itemIds.Count() > ITEM_SHOP_MAX_CART_ENTRIES) return;
		Rpc(RpcAsk_PurchaseCart, shopId, itemIds, quantities, parents);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchaseCart(int shopId, array<int> itemIds, array<int> quantities, array<int> parents)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchaseCart", this);
		if (IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return;

		string characterId = character.GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;
		if (!itemIds || !quantities || !parents) return;

		int count = itemIds.Count();
		if (count < 1 || count > ITEM_SHOP_MAX_CART_ENTRIES || quantities.Count() != count || parents.Count() != count) return;

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(character, shopId, "Item", shopEntity, failReason))
		{
			PrintFormat("RpcAsk_PurchaseCart - access denied cid=%1 shopId=%2 reason=%3", characterId, shopId, failReason);
			RejectItemShopRequest(failReason);
			return;
		}

		array<ref RL_BaseShopItem> items = {};
		int lineCount = 0;
		int totalPrice = 0;
		for (int i = 0; i < count; i++)
		{
			RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(character, shopId, itemIds[i], "Item");
			if (!shopItem || shopItem.GetPrice() < 1 || shopItem.GetPrefab().IsEmpty())
			{
				RejectItemShopRequest("An item in your cart is no longer available.");
				return;
			}
			if (RL_ShopAccessUtils.IsDonatorLocked(character, shopItem))
			{
				RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
				return;
			}

			int quantity = quantities[i];
			int parent = parents[i];
			if (parent < 0)
			{
				if (quantity < 1 || quantity > ITEM_SHOP_MAX_BUY_QUANTITY) return;
				lineCount++;
			}
			else
			{
				// Attachments: one each, fitted to an earlier top-level weapon bought singly.
				if (parent >= i || parents[parent] != -1 || quantity != 1 || quantities[parent] != 1) return;
				if (shopItem.GetCategory() != RL_ItemShopWeaponBuild.CATEGORY_ATTACHMENTS) return;
				if (!RL_ItemShopWeaponBuild.IsWeaponCategory(items[parent].GetCategory())) return;
			}

			int price = shopItem.GetPrice();
			if (price > (int.MAX - totalPrice) / quantity) return;
			totalPrice += price * quantity;
			items.Insert(shopItem);
		}
		if (lineCount < 1 || lineCount > ITEM_SHOP_MAX_CART_LINES || totalPrice < 1) return;

		// Every attachment must fit a distinct compatible slot on its weapon.
		for (int w = 0; w < count; w++)
		{
			if (parents[w] != -1) continue;
			array<typename> attachmentTypes = {};
			for (int a = w + 1; a < count; a++)
			{
				if (parents[a] != w) continue;
				typename attachmentType;
				if (!RL_ShopUtils.GetAttachmentType(items[a].GetPrefab(), attachmentType))
				{
					RejectItemShopRequest("An attachment in your cart can't be fitted.");
					return;
				}
				attachmentTypes.Insert(attachmentType);
			}
			if (attachmentTypes.IsEmpty()) continue;

			array<int> slotIndices;
			if (!RL_ItemShopWeaponBuild.AssignToSlots(RL_ItemShopWeaponBuild.GetSlotTypes(items[w].GetPrefab()), attachmentTypes, slotIndices))
			{
				RejectItemShopRequest("Those attachments don't fit that weapon.");
				return;
			}
		}

		if (totalPrice > character.GetCash())
		{
			RejectItemShopRequest("You don't have enough cash.");
			return;
		}

		int requestId;
		if (!TryBeginShopCheckout(requestId)) return;

		array<string> prefabs = {};
		foreach (RL_BaseShopItem resolved : items) prefabs.Insert(resolved.GetPrefab());

		RL_ItemShopTxnHelper.GetInstance().BeginCartPurchase(characterId, requestId, prefabs, quantities, parents, totalPrice, EPF_NetworkUtils.GetRplId(shopEntity));

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("prefabs", prefabs);
		jsonData.WriteValue("quantities", quantities);
		jsonData.WriteValue("parents", parents);
		jsonData.WriteValue("totalPrice", totalPrice);
		jsonData.WriteValue("shop", "Items");
		RL_CharacterDbHelper.GetInstance().PlayerLog(characterId, "Shop Purchase", jsonData.SaveToString());
	}

	void SendItemShopCartResult(bool success, int lineCount, int totalPrice)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_ItemShopCartResult, success, lineCount, totalPrice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ItemShopCartResult(bool success, int lineCount, int totalPrice)
	{
		if (IsDeleted()) return;
		if (RL_Utils.IsDedicatedServer()) return;
		if (success)
			RL_Utils.Notify(string.Format("Purchased %1 cart item(s) for %2", lineCount, RL_Utils.FormatMoney(totalPrice)), "SHOP");
		else
			RL_Utils.Notify("Transaction Failed.", "SHOP", 5, RL_NotificationType.ERROR);
		if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(success, false);
	}

	// One furniture item for cash; the server derives the payer and re-resolves the price.
	void PurchaseFurniture(int shopId, int shopItemId)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_PurchaseFurniture, shopId, shopItemId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchaseItems(int quantity, int shopId, int shopItemId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchaseItems", this);
		if (IsDeleted()) return;
		if (quantity < 1 || quantity > ITEM_SHOP_MAX_BUY_QUANTITY) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return;

		// Never trust a client-supplied payer: charge the character that sent the RPC.
		string characterId = character.GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(character, shopId, "Item", shopEntity, failReason))
		{
			PrintFormat("RpcAsk_PurchaseItems - access denied cid=%1 shopId=%2 reason=%3", characterId, shopId, failReason);
			RejectItemShopRequest(failReason);
			return;
		}

		RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(character, shopId, shopItemId, "Item");
		if(!shopItem)
		{
			PrintFormat("RpcAsk_PurchaseItems - GetShopItemFromCache failed shopId=%1, shopItemId=%2, characterId=%3", shopId, shopItemId, characterId);
			RejectItemShopRequest("This item is no longer available.");
			return;
		}
		if (RL_ShopAccessUtils.IsDonatorLocked(character, shopItem))
		{
			RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
			return;
		}

		string prefab = shopItem.GetPrefab();
		int price = shopItem.GetPrice();
		if (price < 1 || prefab.IsEmpty())
		{
			RejectItemShopRequest("You can't purchase this item here.");
			return;
		}

		// Guard against integer overflow before multiplying.
		if (price > int.MAX / quantity) return;
		int totalPrice = quantity * price;
		if (totalPrice < 1) return;

		if (totalPrice > character.GetCash())
		{
			RejectItemShopRequest("You don't have enough cash.");
			return;
		}

		int requestId;
		if (!TryBeginShopCheckout(requestId)) return;

		RplId shopRplId = EPF_NetworkUtils.GetRplId(shopEntity);
		RL_ItemShopTxnHelper.GetInstance().BeginPurchase(characterId, requestId, prefab, quantity, totalPrice, shopRplId);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		//Print("[RL_ShopCharacter] RpcAsk_PurchaseItems GetOrigin");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("prefab", prefab);
		jsonData.WriteValue("quantity", quantity);
		jsonData.WriteValue("totalPrice", totalPrice);
		jsonData.WriteValue("shop", "Items");

		characterHelper.PlayerLog(characterId, "Shop Purchase", jsonData.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchaseFurniture(int shopId, int shopItemId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchaseFurniture", this);
		if (IsDeleted() || !IsValidCharacter()) return;
		// Never trust a client-supplied payer: charge the character that sent the RPC.
		string characterId = GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(this, shopId, "Furniture", shopEntity, failReason))
		{
			PrintFormat("RpcAsk_PurchaseFurniture - access denied cid=%1 shopId=%2 reason=%3", characterId, shopId, failReason);
			RejectItemShopRequest(failReason);
			return;
		}

		RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(this, shopId, shopItemId, "Furniture");
		if (!shopItem)
		{
			PrintFormat("RpcAsk_PurchaseFurniture - GetShopItemFromCache failed shopId=%1, shopItemId=%2, characterId=%3", shopId, shopItemId, characterId);
			RejectItemShopRequest("This item is no longer available.");
			return;
		}
		if (RL_ShopAccessUtils.IsDonatorLocked(this, shopItem))
		{
			RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
			return;
		}

		string prefab = shopItem.GetPrefab();
		int price = RL_FurnitureShopUtils.GetPrice(this, shopItem.GetPrice());
		if (price < 1 || prefab.IsEmpty())
		{
			RejectItemShopRequest("You can't purchase this item here.");
			return;
		}
		if (price > GetCash())
		{
			RejectItemShopRequest("You don't have enough cash.");
			return;
		}

		int requestId;
		if (!TryBeginShopCheckout(requestId)) return;

		RL_ItemShopTxnHelper.GetInstance().BeginFurniturePurchase(characterId, requestId, prefab, price, EPF_NetworkUtils.GetRplId(shopEntity));

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("prefab", prefab);
		jsonData.WriteValue("quantity", 1);
		jsonData.WriteValue("totalPrice", price);
		jsonData.WriteValue("shop", "Furniture");
		RL_CharacterDbHelper.GetInstance().PlayerLog(characterId, "Shop Purchase", jsonData.SaveToString());
	}

	static const int CLOTHING_MAX_CART_ITEMS = 24;

	// Outfit checkout: garments and accessories by shop item ID. The server re-resolves
	// every ID/price, enforces one item per clothing slot and that each accessory has a
	// parent garment (bought or worn), and moves displaced pocket contents itself.
	void PurchaseOutfit(int shopId, notnull array<int> itemIds)
	{
		if (IsDeleted()) return;
		if (itemIds.IsEmpty() || itemIds.Count() > CLOTHING_MAX_CART_ITEMS) return;
		Rpc(RpcAsk_PurchaseOutfit, shopId, itemIds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchaseOutfit(int shopId, array<int> itemIds)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchaseOutfit", this);
		if (IsDeleted() || !IsValidCharacter()) return;
		string characterId = GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;
		if (!itemIds || itemIds.IsEmpty() || itemIds.Count() > CLOTHING_MAX_CART_ITEMS) return;

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(this, shopId, "Clothing", shopEntity, failReason))
		{
			Print("RpcAsk_PurchaseOutfit - access denied cid=" + characterId + " shopId=" + shopId + " reason=" + failReason);
			RejectItemShopRequest(failReason);
			return;
		}

		array<string> garments = {};
		array<string> accessories = {};
		array<typename> accessoryAreas = {};
		set<int> seenIds = new set<int>();
		set<string> seenAreas = new set<string>();
		int totalPrice = 0;
		EquipedLoadoutStorageComponent loadout = EquipedLoadoutStorageComponent.Cast(FindComponent(EquipedLoadoutStorageComponent));
		if (!loadout) return;

		foreach (int shopItemId : itemIds)
		{
			if (seenIds.Contains(shopItemId)) return;
			seenIds.Insert(shopItemId);

			RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(this, shopId, shopItemId, "Clothing");
			if (!shopItem || shopItem.GetPrice() < 0 || shopItem.GetPrefab().IsEmpty())
			{
				RejectItemShopRequest("An item in your cart is no longer available.");
				return;
			}
			if (RL_ShopAccessUtils.IsDonatorLocked(this, shopItem))
			{
				RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
				return;
			}

			typename areaType;
			if (!RL_ShopUtils.GetClothingAreaType(shopItem.GetPrefab(), areaType)) return;
			string areaKey = areaType.ToString();
			if (seenAreas.Contains(areaKey))
			{
				RejectItemShopRequest("Your cart has two items for the same slot.");
				return;
			}
			seenAreas.Insert(areaKey);

			if (shopItem.GetPrice() > int.MAX - totalPrice) return;
			totalPrice += shopItem.GetPrice();

			if (!RL_ShopUtils.IsAttachmentArea(this, areaType))
				garments.Insert(shopItem.GetPrefab());
			else
			{
				accessories.Insert(shopItem.GetPrefab());
				accessoryAreas.Insert(areaType);
			}
		}
		if (totalPrice < 1) return;

		// Each accessory needs a garment offering its slot: one being bought, or one worn now
		// that isn't being replaced in this purchase.
		foreach (typename accessoryArea : accessoryAreas)
		{
			if (!HasParentForAccessory(garments, accessoryArea))
			{
				RejectItemShopRequest("An attachment in your cart has nothing to attach to.");
				return;
			}
		}

		if (totalPrice > GetCash())
		{
			RejectItemShopRequest("You don't have enough cash.");
			return;
		}

		int requestId;
		if (!TryBeginShopCheckout(requestId)) return;

		array<string> ordered = {};
		ordered.InsertAll(garments);
		ordered.InsertAll(accessories);
		RL_ClothingTxnHelper.GetInstance().BeginPurchase(characterId, requestId, ordered, totalPrice);

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("prefabs", ordered);
		jsonData.WriteValue("totalPrice", totalPrice);
		jsonData.WriteValue("shop", "Clothing");
		RL_CharacterDbHelper.GetInstance().PlayerLog(characterId, "Shop Purchase", jsonData.SaveToString());
	}

	protected bool HasParentForAccessory(array<string> garments, typename accessoryArea)
	{
		set<string> replacedAreas = new set<string>();
		foreach (string garment : garments)
		{
			array<typename> slots;
			if (RL_ShopUtils.GetClothingSlotAreaTypes(garment, slots) && slots.Contains(accessoryArea)) return true;
			typename garmentArea;
			if (RL_ShopUtils.GetClothingAreaType(garment, garmentArea)) replacedAreas.Insert(garmentArea.ToString());
		}

		IEntity wornParent = RL_ShopUtils.FindParentClothingForAccessory(this, accessoryArea);
		if (!wornParent) return false;
		// A worn parent only counts if this purchase doesn't replace it.
		foreach (IEntity worn : RL_ShopUtils.GetEntityClothing(this))
		{
			if (worn != wornParent) continue;
			BaseLoadoutClothComponent cloth = BaseLoadoutClothComponent.Cast(worn.FindComponent(BaseLoadoutClothComponent));
			if (cloth && cloth.GetAreaType() && replacedAreas.Contains(cloth.GetAreaType().Type().ToString())) return false;
		}
		return true;
	}

	void SendClothingPurchaseResult(bool success, int totalPrice)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_ClothingPurchaseResult, success, totalPrice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ClothingPurchaseResult(bool success, int totalPrice)
	{
		if (IsDeleted()) return;
		if (RL_Utils.IsDedicatedServer()) return;
		if (success)
			RL_Utils.Notify(string.Format("Outfit purchased for %1", RL_Utils.FormatMoney(totalPrice)), "SHOP", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify("Transaction Failed.", "SHOP", 5, RL_NotificationType.ERROR);
		if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(success, false);
	}

	void SellAllItems(int shopId, int shopItemId, string prefab)
	{
		if (IsDeleted()) return;
		int totalQuantity = RL_InventoryUtils.GetAmount(this, prefab);
		PrintFormat("[RL_ShopCharacter] SellAllItems shopId=%1, shopItemId=%2, foundQuantity=%3", shopId, shopItemId, totalQuantity);
		if (!totalQuantity || totalQuantity < 1)
		{
			RL_Utils.Notify("You don't have any of these items to sell.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		Rpc(RpcAsk_SellItems, shopId, shopItemId, totalQuantity);
	}

	void SellItems(int shopId, int shopItemId, string prefab, int quantity)
	{
		if (IsDeleted()) return;
		PrintFormat("[RL_ShopCharacter] SellItems shopId=%1, shopItemId=%2, quantity=%3", shopId, shopItemId, quantity);
		int totalQuantity = RL_InventoryUtils.GetAmount(this, prefab);
		if (!totalQuantity || totalQuantity < quantity)
		{
			RL_Utils.Notify("You don't have this many items to sell.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		Rpc(RpcAsk_SellItems, shopId, shopItemId, quantity);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SellItems(int shopId, int shopItemId, int quantity) {
		RL_Utils.LogRpcAsk("RpcAsk_SellItems", this);
		if (IsDeleted()) return;
		if (quantity < 1 || quantity > ITEM_SHOP_MAX_SELL_QUANTITY) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted() || !character.IsValidCharacter()) return;
		string characterId = character.GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("shopId", shopId);
		jsonData.WriteValue("shopItemId", shopItemId);
		jsonData.WriteValue("quantity", quantity);

		int requestId;
		if (!TryBeginItemShopTxn(requestId)) {
			RejectItemShopRequest("Please wait for your last transaction.");
			Print("[RL_ShopCharacter] excessive RpcAsk_SellItems for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Shop excessive SellItems");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(character, shopId, "Item", shopEntity, failReason)) {
			Print("RpcAsk_SellItems - access denied cid=" + characterId + " shopId=" + shopId + " reason=" + failReason);
			RejectItemShopRequest(failReason);
			jsonData.WriteValue("type", "Shop access denied SellItems");
			jsonData.WriteValue("failReason", failReason);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(character, shopId, shopItemId, "Item");
		if(!shopItem) {
			Print("RpcAsk_SellItems - GetShopItemFromCache failed shopId=" + shopId + ", shopItemId=" + shopItemId + ", characterId=" + characterId);
			failReason = "This shop doesn't buy that item.";
			RejectItemShopRequest(failReason);
			jsonData.WriteValue("type", "Shop access denied SellItems");
			jsonData.WriteValue("failReason", failReason);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		if (RL_ShopAccessUtils.IsDonatorLocked(character, shopItem)) {
			RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
			return;
		}

		string prefab = shopItem.GetPrefab();
		int baseSellPrice = shopItem.GetSellPrice();
		if (baseSellPrice < 1 || prefab.IsEmpty()) {
			RejectItemShopRequest("You can't sell this item here.");
			return;
		}

		int availableQuantity = RL_InventoryUtils.GetAmount(character, prefab);
		if(quantity > availableQuantity) {
			Print("RpcAsk_SellItems - Quantity mismatch, Character ID: " + characterId + ", Requested: " + quantity + ", Available: " + availableQuantity + ", Prefab: " + prefab);
		}

		int actualQuantityToSell = Math.Min(quantity, availableQuantity);
		if (actualQuantityToSell < 1) {
			RejectItemShopRequest("You don't have any of these items to sell.");
			return;
		}

		if (RL_MajorCrimeComponent.IsLootBagPrefab(prefab) && !RL_ShopUtils.ValidateMajorItem(character, prefab, actualQuantityToSell, jsonData)) {
			RejectItemShopRequest("You can't sell sus items here.");
			jsonData.WriteValue("prefab", prefab);
			jsonData.WriteValue("shop", "Items");
			jsonData.WriteValue("type", "Shop access denied SellItems");
			jsonData.WriteValue("failReason", "invalidMajorItem");

			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		int currentPlayers = RL_ShopUtils.GetCurrentPlayerCount();
		int currentPolice = RL_Utils.GetPoliceOnlineCount();
		int dynamicSellPrice = RL_ShopUtils.CalculateDynamicSellPrice(shopItem, currentPlayers, currentPolice);
		int sellPriceToUse = baseSellPrice;

		if (dynamicSellPrice > 0) sellPriceToUse = dynamicSellPrice;

		int totalSellPrice = RL_ShopUtils.CalculateTotalQualityAdjustedSellPrice(character, prefab, actualQuantityToSell, sellPriceToUse);
		int quantityRemoved = RL_InventoryUtils.RemoveAmount(character, prefab, actualQuantityToSell, "sell", false);
		if (quantityRemoved < 1 || totalSellPrice < 1) {
			if (quantityRemoved > 0) RL_InventoryUtils.AddAmount(character, prefab, quantityRemoved, true, "shop_sell_refund", characterId.ToInt());
			OnItemShopTxnFinished(requestId);
			RejectItemShopRequest("Nothing was sold.");
			return;
		}

		// Pay only for what was actually removed (price was computed before removal).
		if (quantityRemoved < actualQuantityToSell) {
			float removedRatio = quantityRemoved;
			removedRatio /= actualQuantityToSell;
			totalSellPrice = Math.Floor(totalSellPrice * removedRatio);
		}

		RL_ItemShopTxnHelper.GetInstance().BeginSellCredit(characterId, requestId, prefab, quantityRemoved, totalSellPrice);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		//Print("[RL_ShopCharacter] RpcAsk_SellItems GetOrigin");
		jsonData.WriteValue("prefab", prefab);
		jsonData.WriteValue("sellPriceEach", sellPriceToUse);
		jsonData.WriteValue("totalSellPrice", totalSellPrice);
		jsonData.WriteValue("shop", "Items");

		if (characterHelper) characterHelper.PlayerLog(characterId, "Shop Sell", jsonData.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TransactCallbackItems(bool success, string prefab, int quantity, int totalPrice, bool selling)
	{
		if (IsDeleted()) return;
		if(RL_Utils.IsDedicatedServer()) return;
		string displayName = RL_ShopUtils.GetEntityDisplayName(prefab);
		if (!displayName)
			displayName = "ERROR";

		if (!success)
		{
			if (selling)
				RL_Utils.Notify("Sale failed. Your items were returned.", "SHOP", 5, RL_NotificationType.ERROR);
			else
				RL_Utils.Notify("Transaction Failed.", "SHOP", 5, RL_NotificationType.ERROR);
		}
		else if (selling)
			RL_Utils.Notify(string.Format("Sold %1 x %2 for %3", quantity, displayName, RL_Utils.FormatMoney(totalPrice)), "SHOP");
		else
			RL_Utils.Notify(string.Format("Purchased %1 x %2 for %3", quantity, displayName, RL_Utils.FormatMoney(totalPrice)), "SHOP");

		if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(success, selling);
	}

	protected Managed m_currentShopUi;
	protected string m_currentShopType;
	
	void LoadShop(Managed shopUi, int shopId, string shopType)
	{
		if (RplSession.Mode() == RplMode.Dedicated && Replication.IsServer())
			return;
		
		m_currentShopUi = shopUi;
		m_currentShopType = shopType;
		Rpc(Rpc_LoadShop, shopId, shopType);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void Rpc_LoadShop(int shopId, string shopType)
	{
		RL_Utils.LogRpcAsk("Rpc_LoadShop", this);
		if (IsDeleted()) return;
		if (shopId > 255 || shopId < 1 || !m_aShopCacheData || !m_iShopCacheTimeStamp || !shopType) return;

		// Shops: only load a catalogue the character is standing at and allowed to use.
		// Purchases resolve prices from this cache, so it must never hold another shop's data.
		if (shopType == "Item" || shopType == "Vehicle" || shopType == "Clothing" || shopType == "Furniture")
		{
			IEntity shopEntity;
			string failReason;
			if (!RL_ShopAccessUtils.FindAuthorizedShop(this, shopId, shopType, shopEntity, failReason))
			{
				PrintFormat("Rpc_LoadShop - access denied cid=%1 shopId=%2 reason=%3", GetCharacterId(), shopId, failReason);
				Notify(failReason, "SHOP", 5, RL_NotificationType.ERROR);
				Rpc(RpcDo_LoadShopCallback, false, string.Empty);
				return;
			}
		}

		string cacheKey = string.Format("%1_%2", shopType, shopId);

		// One backend load at a time: the callback stores results under m_currentCacheKey,
		// so a second overlapping load could file one shop's catalogue under another key.
		int now = System.GetUnixTime();
		if (m_iShopLoadPendingUntil > now && cacheKey != m_currentCacheKey)
		{
			Rpc(RpcDo_LoadShopCallback, false, string.Empty);
			return;
		}
		
		string cacheData = string.Empty;
		int cacheTs;
		bool hasCacheData = m_aShopCacheData.Find(cacheKey, cacheData);
		bool hasCacheTs = m_iShopCacheTimeStamp.Find(cacheKey, cacheTs);

		if (!hasCacheTs || !hasCacheData || System.GetUnixTime() > cacheTs || cacheData.IsEmpty())
		{
			m_iCurrentShopId = shopId;
			m_currentCacheKey = cacheKey;
			m_iShopLoadPendingUntil = now + SHOP_LOAD_TIMEOUT_SEC;

			RL_BaseShopDbHelper shopHelper = RL_BaseShopDbHelper.GetInstance();
			
			if (shopType == "Item")
				shopHelper.LoadItemShop(this, "LoadShopCallback", shopId, m_sCFaction, m_iCFactionRank, m_iCFactionDept, m_iCFactionType, m_iDonatorLevel, m_iAdminLevel);
			else if (shopType == "Furniture")
				shopHelper.LoadFurnitureShop(this, "LoadShopCallback", shopId, m_sCFaction, m_iCFactionRank, m_iCFactionDept, m_iCFactionType, m_iDonatorLevel, m_iAdminLevel);
			else if (shopType == "Clothing")
				shopHelper.LoadClothingShop(this, "LoadShopCallback", shopId, m_sCFaction, m_iCFactionRank, m_iCFactionDept, m_iCFactionType, m_iDonatorLevel, m_iAdminLevel);
			else if (shopType == "Vehicle")
				shopHelper.LoadVehicleShop(this, "LoadShopCallback", shopId, m_sCFaction, m_iCFactionRank, m_iCFactionDept, m_iCFactionType, m_iDonatorLevel, m_iAdminLevel);
		} 
		else 
		{
			Rpc(RpcDo_LoadShopCallback, true, cacheData);
		}
	}
	
	void LoadShopCallback(bool success, string results)
	{
		if (IsDeleted()) return;
		m_iShopLoadPendingUntil = 0;
		if (!m_iCurrentShopId || !m_currentCacheKey || !m_iShopCacheExpire || !m_aShopCacheData || !m_iShopCacheTimeStamp || !results) return;
		Print("LoadShopCallback shopid=" + m_iCurrentShopId + " cacheKey=" + m_currentCacheKey);
		
		int newTs = System.GetUnixTime();
		newTs += m_iShopCacheExpire;
		m_aShopCacheData.Set(m_currentCacheKey, results);
		m_iShopCacheTimeStamp.Set(m_currentCacheKey, newTs);

		Rpc(RpcDo_LoadShopCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LoadShopCallback(bool success, string results)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if(m_currentShopUi)
			GetGame().GetScriptModule().Call(m_currentShopUi, "OnShopLoaded", true, null, success, results);
	}

	string GetShopCache(int shopId, string shopType)
	{
		string cacheKey = string.Format("%1_%2", shopType, shopId);
		string cacheData;
		if (m_aShopCacheData && m_aShopCacheData.Find(cacheKey, cacheData))
			return cacheData;
		return "";
	}

}
