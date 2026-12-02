// Only value identifiers cross the asynchronous boundary; never retain an entity.
class RL_ItemShopTxnContext : Managed
{
	string m_sCharacterId;
	int m_iRequestId;
	string m_sPrefab;
	int m_iQuantity;
	int m_iTotalPrice;
	bool m_bSelling;
	RplId m_ShopRplId;
	// Cart checkout (parallel arrays; parents[i] = weapon entry index or -1)
	ref array<string> m_aPrefabs;
	ref array<int> m_aQuantities;
	ref array<int> m_aParents;
}

// Persistent receiver for item-shop money results. The debit/credit is durable on
// the backend, so the outcome is reconciled here even if the character is gone.
class RL_ItemShopTxnHelper : Managed
{
	protected static ref RL_ItemShopTxnHelper s_Instance;
	protected static int s_iNextRequestId = 1;

	static RL_ItemShopTxnHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_ItemShopTxnHelper();
		return s_Instance;
	}

	static int NextRequestId()
	{
		return s_iNextRequestId++;
	}

	void BeginPurchase(string characterId, int requestId, string prefab, int quantity, int totalPrice, RplId shopRplId)
	{
		RL_ItemShopTxnContext context = CreateContext(characterId, requestId, prefab, quantity, totalPrice, false, shopRplId);
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, -totalPrice, 0, this, "OnPurchaseResult", context);
	}

	void BeginSellCredit(string characterId, int requestId, string prefab, int quantityRemoved, int totalPrice)
	{
		RL_ItemShopTxnContext context = CreateContext(characterId, requestId, prefab, quantityRemoved, totalPrice, true, RplId.Invalid());
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, totalPrice, 0, this, "OnSellResult", context);
	}

	void BeginCartPurchase(string characterId, int requestId, array<string> prefabs, array<int> quantities, array<int> parents, int totalPrice, RplId shopRplId)
	{
		RL_ItemShopTxnContext context = CreateContext(characterId, requestId, string.Empty, prefabs.Count(), totalPrice, false, shopRplId);
		context.m_aPrefabs = {};
		context.m_aQuantities = {};
		context.m_aParents = {};
		context.m_aPrefabs.Copy(prefabs);
		context.m_aQuantities.Copy(quantities);
		context.m_aParents.Copy(parents);
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, -totalPrice, 0, this, "OnCartResult", context);
	}

	void OnCartResult(bool success, Managed callbackContext)
	{
		RL_ItemShopTxnContext context = RL_ItemShopTxnContext.Cast(callbackContext);
		if (!context || !context.m_aPrefabs) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character)
		{
			if (success) LogUndelivered(context);
			return;
		}

		character.OnItemShopTxnFinished(context.m_iRequestId);

		int lineCount = 0;
		if (success)
		{
			int srcId = context.m_sCharacterId.ToInt();
			int count = context.m_aPrefabs.Count();
			for (int i = 0; i < count; i++)
			{
				if (context.m_aParents[i] != -1) continue;
				lineCount++;

				array<ResourceName> attachments = {};
				for (int a = i + 1; a < count; a++)
				{
					if (context.m_aParents[a] == i) attachments.Insert(context.m_aPrefabs[a]);
				}

				// GrantItems prints the buyer's identity on ID cards; other items are granted as AddAmount does
				if (attachments.IsEmpty())
					RL_IdCardUtils.GrantItems(character, context.m_aPrefabs[i], context.m_aQuantities[i], "shop_item", srcId);
				else
					RL_ItemShopWeaponBuild.GrantBuild(character, context.m_aPrefabs[i], attachments, "shop_item", srcId);
			}
			ApplyShopRona(character, context.m_ShopRplId);
		}

		character.SendItemShopCartResult(success, lineCount, context.m_iTotalPrice);
	}

	protected RL_ItemShopTxnContext CreateContext(string characterId, int requestId, string prefab, int quantity, int totalPrice, bool selling, RplId shopRplId)
	{
		RL_ItemShopTxnContext context = new RL_ItemShopTxnContext();
		context.m_sCharacterId = characterId;
		context.m_iRequestId = requestId;
		context.m_sPrefab = prefab;
		context.m_iQuantity = quantity;
		context.m_iTotalPrice = totalPrice;
		context.m_bSelling = selling;
		context.m_ShopRplId = shopRplId;
		return context;
	}

	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnPurchaseResult(bool success, Managed callbackContext)
	{
		RL_ItemShopTxnContext context = RL_ItemShopTxnContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character)
		{
			// Paid while the character no longer exists: record for reconciliation.
			if (success) LogUndelivered(context);
			return;
		}

		character.OnItemShopTxnFinished(context.m_iRequestId);

		if (success)
		{
			// GrantItems prints the buyer's identity on ID cards; other items are granted as AddAmount does
			int added = RL_IdCardUtils.GrantItems(character, context.m_sPrefab, context.m_iQuantity, "shop_item", context.m_sCharacterId.ToInt());
			if (added < context.m_iQuantity)
				PrintFormat("[RL_ItemShopTxnHelper] Partial grant cid=%1 prefab=%2 requested=%3 added=%4", context.m_sCharacterId, context.m_sPrefab, context.m_iQuantity, added);
			ApplyShopRona(character, context.m_ShopRplId);
		}

		character.SendItemShopTxnResult(success, context.m_sPrefab, context.m_iQuantity, context.m_iTotalPrice, false);
	}

	void OnSellResult(bool success, Managed callbackContext)
	{
		RL_ItemShopTxnContext context = RL_ItemShopTxnContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character)
		{
			if (!success) LogUndelivered(context);
			return;
		}

		character.OnItemShopTxnFinished(context.m_iRequestId);

		// Items were removed before the credit. If the credit failed, give them back.
		if (!success && context.m_iQuantity > 0)
			RL_InventoryUtils.AddAmount(character, context.m_sPrefab, context.m_iQuantity, true, "shop_sell_refund", context.m_sCharacterId.ToInt());

		character.SendItemShopTxnResult(success, context.m_sPrefab, context.m_iQuantity, context.m_iTotalPrice, true);
	}

	//! Furniture shop: one item for cash, granted as shop_furniture (RL_FurnitureShopUI).
	void BeginFurniturePurchase(string characterId, int requestId, string prefab, int price, RplId shopRplId)
	{
		RL_ItemShopTxnContext context = CreateContext(characterId, requestId, prefab, 1, price, false, shopRplId);
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, -price, 0, this, "OnFurniturePurchaseResult", context);
	}

	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnFurniturePurchaseResult(bool success, Managed callbackContext)
	{
		RL_ItemShopTxnContext context = RL_ItemShopTxnContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character)
		{
			if (!success) return;
			PrintFormat("[RL_ItemShopTxnHelper] UNDELIVERED furniture cid=%1 prefab=%2 total=%3", context.m_sCharacterId, context.m_sPrefab, context.m_iTotalPrice);
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("prefab", context.m_sPrefab);
			jsonData.WriteValue("quantity", 1);
			jsonData.WriteValue("totalPrice", context.m_iTotalPrice);
			jsonData.WriteValue("shop", "Furniture");
			RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, "Shop Undelivered", jsonData.SaveToString());
			return;
		}

		character.OnItemShopTxnFinished(context.m_iRequestId);

		if (success)
		{
			if (RL_InventoryUtils.AddAmount(character, context.m_sPrefab, 1, true, "shop_furniture", context.m_sCharacterId.ToInt()) < 1)
				PrintFormat("[RL_ItemShopTxnHelper] Furniture grant failed cid=%1 prefab=%2", context.m_sCharacterId, context.m_sPrefab);
			ApplyShopRona(character, context.m_ShopRplId);
		}

		character.SendItemShopTxnResult(success, context.m_sPrefab, 1, context.m_iTotalPrice, false);
	}

	protected SCR_ChimeraCharacter ResolveCharacter(RL_ItemShopTxnContext context)
	{
		if (!Replication.IsServer() || !context || context.m_sCharacterId.IsEmpty()) return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return null;
		return character;
	}

	protected void ApplyShopRona(SCR_ChimeraCharacter character, RplId shopRplId)
	{
		if (!shopRplId.IsValid()) return;
		IEntity shop = EPF_NetworkUtils.FindEntityByRplId(shopRplId);
		if (!shop || shop.IsDeleted()) return;
		RL_RonaSpreadComponent ronaComp = RL_Comp<RL_RonaSpreadComponent>.Find(shop);
		if (!ronaComp) return;
		ronaComp.ChanceToInfectThem(character);
		ronaComp.ChanceToInfectThis(character);
	}

	protected void LogUndelivered(RL_ItemShopTxnContext context)
	{
		PrintFormat("[RL_ItemShopTxnHelper] UNDELIVERED cid=%1 selling=%2 prefab=%3 quantity=%4 total=%5", context.m_sCharacterId, context.m_bSelling, context.m_sPrefab, context.m_iQuantity, context.m_iTotalPrice);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("prefab", context.m_sPrefab);
		if (context.m_aPrefabs)
		{
			jsonData.WriteValue("prefabs", context.m_aPrefabs);
			jsonData.WriteValue("quantities", context.m_aQuantities);
			jsonData.WriteValue("parents", context.m_aParents);
		}
		jsonData.WriteValue("quantity", context.m_iQuantity);
		jsonData.WriteValue("totalPrice", context.m_iTotalPrice);
		jsonData.WriteValue("selling", context.m_bSelling);
		jsonData.WriteValue("shop", "Items");
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, "Shop Undelivered", jsonData.SaveToString());
	}
}
