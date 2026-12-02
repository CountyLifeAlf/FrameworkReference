// Only value identifiers cross the asynchronous boundary; never retain an entity.
class RL_ClothingTxnContext : Managed
{
	string m_sCharacterId;
	int m_iRequestId;
	int m_iTotalPrice;
	// Garments first, then accessories (accessories need their parent garment worn).
	ref array<string> m_aPrefabs = {};
}

// Persistent receiver for clothing purchases. The debit is durable on the backend, so the
// outcome is reconciled here even if the character is gone (logged for staff).
class RL_ClothingTxnHelper : Managed
{
	protected static ref RL_ClothingTxnHelper s_Instance;

	static RL_ClothingTxnHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_ClothingTxnHelper();
		return s_Instance;
	}

	void BeginPurchase(string characterId, int requestId, array<string> prefabs, int totalPrice)
	{
		RL_ClothingTxnContext context = new RL_ClothingTxnContext();
		context.m_sCharacterId = characterId;
		context.m_iRequestId = requestId;
		context.m_iTotalPrice = totalPrice;
		context.m_aPrefabs.Copy(prefabs);
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, -totalPrice, 0, this, "OnPaymentResult", context);
	}

	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnPaymentResult(bool success, Managed callbackContext)
	{
		RL_ClothingTxnContext context = RL_ClothingTxnContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character)
		{
			if (success) LogUndelivered(context);
			return;
		}

		character.OnItemShopTxnFinished(context.m_iRequestId);
		if (success) GrantOutfit(character, context.m_aPrefabs);
		character.SendClothingPurchaseResult(success, context.m_iTotalPrice);
	}

	//! Server: equips each purchased prefab. Items stored inside a garment that gets replaced
	//! (pocket contents, attached pouches/plates) are moved to the inventory first, or dropped
	//! at the character's feet when there is no room, so nothing is deleted with the old garment.
	protected void GrantOutfit(SCR_ChimeraCharacter character, array<string> prefabs)
	{
		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(character);
		array<IEntity> displaced = {};

		foreach (string prefab : prefabs)
		{
			if (!character || character.IsDeleted()) return;
			typename areaType;
			if (!RL_ShopUtils.GetClothingAreaType(prefab, areaType)) continue;

			IEntity replaced = FindWornInArea(character, areaType);
			if (replaced && storageManager) TakeStoredItems(storageManager, replaced, displaced);

			// Accessory: free its slot on the parent garment so the new part can attach.
			if (!replaced && storageManager)
			{
				IEntity parent = RL_ShopUtils.FindParentClothingForAccessory(character, areaType);
				IEntity existing;
				if (parent) existing = RL_ShopUtils.FindAccessoryInClothing(parent, areaType);
				if (existing) TakeItem(storageManager, existing, displaced);
			}

			RL_ShopUtils.SwapEntityClothing(character, prefab, false);
		}

		if (!storageManager || displaced.IsEmpty()) return;
		int dropped;
		foreach (IEntity item : displaced)
		{
			if (!item || item.IsDeleted()) continue;
			if (!storageManager.TryInsertItem(item)) dropped++;
		}
		if (dropped > 0)
			character.Notify(string.Format("%1 item(s) from your old clothing didn't fit and were dropped at your feet.", dropped), "SHOP", 6, RL_NotificationType.WARNING);
	}

	protected IEntity FindWornInArea(SCR_ChimeraCharacter character, typename areaType)
	{
		foreach (IEntity garment : RL_ShopUtils.GetEntityClothing(character))
		{
			BaseLoadoutClothComponent cloth = BaseLoadoutClothComponent.Cast(garment.FindComponent(BaseLoadoutClothComponent));
			if (cloth && cloth.GetAreaType() && cloth.GetAreaType().Type() == areaType) return garment;
		}
		return null;
	}

	//! Removes the items held directly by the garment's storages (not nested contents, which
	//! travel with their container) and collects them for re-insertion.
	protected void TakeStoredItems(InventoryStorageManagerComponent storageManager, IEntity garment, array<IEntity> outItems)
	{
		array<Managed> storages = {};
		garment.FindComponents(BaseInventoryStorageComponent, storages);
		foreach (Managed storageRef : storages)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(storageRef);
			if (!storage) continue;
			array<IEntity> items = {};
			storage.GetAll(items);
			foreach (IEntity item : items)
			{
				if (!item || outItems.Contains(item)) continue;
				InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(item);
				if (!itemComp || !itemComp.GetParentSlot() || itemComp.GetParentSlot().GetStorage() != storage) continue;
				if (storageManager.TryRemoveItemFromStorage(item, storage)) outItems.Insert(item);
			}
		}
	}

	protected void TakeItem(InventoryStorageManagerComponent storageManager, IEntity item, array<IEntity> outItems)
	{
		InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(item);
		if (!itemComp || !itemComp.GetParentSlot()) return;
		BaseInventoryStorageComponent storage = itemComp.GetParentSlot().GetStorage();
		if (storage && storageManager.TryRemoveItemFromStorage(item, storage)) outItems.Insert(item);
	}

	protected SCR_ChimeraCharacter ResolveCharacter(RL_ClothingTxnContext context)
	{
		if (!Replication.IsServer() || !context || context.m_sCharacterId.IsEmpty()) return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return null;
		return character;
	}

	protected void LogUndelivered(RL_ClothingTxnContext context)
	{
		PrintFormat("[RL_ClothingTxnHelper] UNDELIVERED cid=%1 total=%2 prefabs=%3", context.m_sCharacterId, context.m_iTotalPrice, context.m_aPrefabs.Count());
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("prefabs", context.m_aPrefabs);
		jsonData.WriteValue("totalPrice", context.m_iTotalPrice);
		jsonData.WriteValue("shop", "Clothing");
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, "Shop Undelivered", jsonData.SaveToString());
	}
}
