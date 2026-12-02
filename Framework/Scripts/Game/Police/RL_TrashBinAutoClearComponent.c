class RL_TrashBinAutoClearComponentClass: ScriptComponentClass {}

class RL_TrashBinAutoClearComponent : ScriptComponent {
	protected static ref array<RL_TrashBinAutoClearComponent> m_aGarbageBins = {};
	protected IEntity m_eOwnerBin;

	override void OnPostInit(IEntity owner) {
		if (!Replication.IsServer()) return;

		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[RL_TrashBinAutoClearComponent] SUS SPAWN " + this);
			return;
		}

		m_eOwnerBin = GetOwner();
		if (GetGame().InPlayMode() && m_aGarbageBins) m_aGarbageBins.Insert(this);
	}

	static void ClearAllGarbageBins() {
		if (!Replication.IsServer() || !m_aGarbageBins) return;

		foreach (RL_TrashBinAutoClearComponent garbageBin : m_aGarbageBins) {
			if (garbageBin) garbageBin.ClearGarbageBin();
		}
	}

	void ClearGarbageBin(SCR_ChimeraCharacter character = null) {
		if (!Replication.IsServer()) return;
		string characterId = "0";
		if (character) characterId = character.GetCharacterId();

		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(m_eOwnerBin);
		if (!storageManager) return;

		array<BaseInventoryStorageComponent> storages = {};
		storageManager.GetStorages(storages);

		int deletedItemCount = 0;
		array<string> deletedItems = {};
		foreach (BaseInventoryStorageComponent storage : storages) {
			//Print("[RL_TrashBinAutoClearComponent] ClearGarbageBin foreach");
			if (storage.GetPurpose() != EStoragePurpose.PURPOSE_DEPOSIT) continue;

			array<IEntity> storageItems = {};
			storage.GetAll(storageItems);

			foreach (IEntity item : storageItems) {
				//Print("[RL_TrashBinAutoClearComponent] ClearGarbageBin foreach 2");
				if (!item || item.IsDeleted()) continue;
				ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
				if (!prefab.IsEmpty()) deletedItems.Insert(prefab);
				Print("[DeleteDebug] RL_TrashBinAutoClearComponent");
				SCR_EntityHelper.DeleteEntityAndChildren(item);
				deletedItemCount++;
			}
		}

		if (deletedItemCount > 0) {
			if (character) character.Notify(string.Format("Seized %1 items", deletedItemCount), "SEIZE", 5, RL_NotificationType.SUCCESS);

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			jsonData.WriteValue("sizedCount", deletedItemCount);
			jsonData.WriteValue("items", deletedItems);
			jsonData.WriteValue("location", m_eOwnerBin.GetOrigin().ToString());
			string logType = "AutoSeizeBin";
			if (character) logType = "SeizeBinAction";
			if (characterHelper) characterHelper.PlayerLog(characterId, logType, jsonData.SaveToString());
		} else {
			if (character) character.Notify("No items to seize", "SEIZE", 5, RL_NotificationType.ERROR);
		}
	}
}
