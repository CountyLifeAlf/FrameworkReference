[EntityEditorProps(category: "GameScripted/Housing", description: "House component for buyable properties")]
class RL_HouseComponentClass : RL_BaseHousingComponentClass {}

class RL_HouseComponent : RL_BaseHousingComponent {
	[RplProp()]
	protected string m_sHouseId = "";

	[RplProp()]
	protected bool m_bIsLocked = false;

	// Player-to-player sale through the title office (Scripts/Game/Property/Sale, RL_HouseSaleRules). Kept here, not in
	// a modded layer, because the bank sale, upgrade and furniture code that reads it compiles earlier.
	[RplProp()]
	protected int m_iSaleAskingPrice;		// 0: not for sale
	[RplProp()]
	protected int m_iSaleOriginalPrice;		// purchase price the backend confirmed when it was listed
	[RplProp()]
	protected bool m_bSalePending;			// an offer is out or the transfer is running
	protected int m_iSaleListedBy = -1;		// server: the owner who listed it
	protected int m_iSaleFines;				// server: the owner's unpaid fines when it was listed
	protected bool m_bSaleFinesAccepted;	// server: the owner accepted that unpaid fines are paid from the sale

	protected RplId m_RegisteredSellingSignId;
	protected RplId m_RegisteredSpawnPointId;
	protected RplId m_RegisteredStorageBoxId;
	protected ref array<RplId> m_aRegisteredDoorIds;
	protected ref array<RplId> m_aRegisteredBlindIds;
	protected WorldTimestamp m_AlarmAlertedAt;	// server: last police alert from this house's alarm (RL_HouseDoorComponent)

	int GetBuyPrice() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return 0;
		RL_BaseHousingComponentClass componentData = RL_BaseHousingComponentClass.Cast(GetComponentData(eOwner));
		if (componentData) return componentData.m_iBuyPrice;
		return 0;
	}

	int GetSellPrice() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return 0;
		RL_BaseHousingComponentClass componentData = RL_BaseHousingComponentClass.Cast(GetComponentData(eOwner));
		if (componentData) return componentData.m_iSellPrice;
		return 0;
	}

	override void SetOwnerCid(int ownerCid, bool lockHouse = true) {
		if (ownerCid != m_iOwnerCid) ClearSaleListing();
		m_iOwnerCid = ownerCid;
		
		if (ownerCid != -1) {
			if(lockHouse) SetLocked(true);
		} else {
			SetLocked(false);
			if (Replication.IsServer()) {
				ClearUpgrades();
				ClearDynamicUpgrades();
				DeleteHouseStorageBoxes();
				if (m_aUpgrades) m_aUpgrades.Clear();
				if (m_aDynamicUpgrades) m_aDynamicUpgrades.Clear();
				if (m_aOwnedUpgradeTypes) m_aOwnedUpgradeTypes.Clear();
			}
		}
		//Print("------UpdateSellingSignVisibility for "+m_iOwnerCid);	
		UpdateSellingSignVisibility();

		if (Replication.IsServer())  {
			Rpc(RpcDo_UpdateSellingSignVisibility);
			UpdateSpawnPointRestriction();
		}

		Replication.BumpMe();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_UpdateSellingSignVisibility() {
		//Print("RpcDo_UpdateSellingSignVisibility");
		UpdateSellingSignVisibility();
	}

	override protected void OnOwnerCidChanged() {
		//Print("[RL_HouseComponent] OnOwnerCidChanged");
		UpdateSellingSignVisibility();
	}

	protected void UpdateSellingSignVisibility() {
		if (m_RegisteredSellingSignId == Replication.INVALID_ID) return;

		IEntity signEntity = EPF_NetworkUtils.FindEntityByRplId(m_RegisteredSellingSignId);
		if (!signEntity) return;

		RL_HouseSellSignComponent signComponent = RL_Comp<RL_HouseSellSignComponent>.Find(signEntity);
		if (signComponent) signComponent.UpdateVisibility(IsOwned());
	}

	void RegisterSellingSign(RplId signId) {
		m_RegisteredSellingSignId = signId;
	}

	void UnregisterSellingSign(RplId signId) {
		if (m_RegisteredSellingSignId == signId) m_RegisteredSellingSignId = Replication.INVALID_ID;
	}

	void RegisterSpawnPoint(RplId spawnId) {
		m_RegisteredSpawnPointId = spawnId;
	}

	void UnregisterSpawnPoint(RplId spawnId) {
		//Print("[RL_HouseComponent] UnregisterSpawnPoint called with ID: " + spawnId);
		if (m_RegisteredSpawnPointId == spawnId) m_RegisteredSpawnPointId = Replication.INVALID_ID;
	}

	void RegisterStorageBox(IEntity storageEntity, RplId storageBoxId) {
		if(!m_aSpawnedUpgradeRplIds) m_aSpawnedUpgradeRplIds = {};
		if(!m_aSpawnedUpgradeRplIds.Contains(storageBoxId)) {
			//Print("[RL_HouseComponent] RegisterStorageBox adding to spawned upgrades");
			m_aSpawnedUpgradeRplIds.Insert(storageBoxId);
		}
		//Print("[RL_HouseComponent] RegisterStorageBox called with ID: " + storageBoxId);
		if(m_RegisteredStorageBoxId != Replication.INVALID_ID) {
			//Print("[RL_HouseComponent] Deleting previous storage box. This should not happen?");
			IEntity oldStorage = EPF_NetworkUtils.FindEntityByRplId(m_RegisteredStorageBoxId);
			string persistenceId = EPF_PersistenceComponent.GetPersistentId(oldStorage);
			//Print("Old storage persistence ID: " + persistenceId);
			Print("[DeleteDebug] RegisterStorageBox");
			if(oldStorage) SCR_EntityHelper.DeleteEntityAndChildren(oldStorage);
		}
		m_RegisteredStorageBoxId = storageBoxId;
	}

	void UnregisterStorageBox(RplId storageBoxId) {
		if (m_RegisteredStorageBoxId == storageBoxId) m_RegisteredStorageBoxId = Replication.INVALID_ID;
	}

	void RegisterDoor(RplId doorId) {
		if (!m_aRegisteredDoorIds) m_aRegisteredDoorIds = new array<RplId>();

		if (m_aRegisteredDoorIds.Find(doorId) == -1) m_aRegisteredDoorIds.Insert(doorId);
	}

	void UnregisterDoor(RplId doorId) {
		if (!m_aRegisteredDoorIds) return;

		int index = m_aRegisteredDoorIds.Find(doorId);
		if (index != -1) m_aRegisteredDoorIds.RemoveOrdered(index);
	}

	void RegisterBlind(RplId blindId) {
		//Print("[RL_HouseComponent] RegisterBlind " + blindId);
		if (!m_aRegisteredBlindIds) m_aRegisteredBlindIds = new array<RplId>();

		if (m_aRegisteredBlindIds.Find(blindId) == -1) m_aRegisteredBlindIds.Insert(blindId);
	}

	void UnregisterBlind(RplId blindId) {
		//Print("[RL_HouseComponent] UnregisterBlind " + blindId);
		if (!m_aRegisteredBlindIds) return;

		int index = m_aRegisteredBlindIds.Find(blindId);
		if (index != -1) m_aRegisteredBlindIds.RemoveOrdered(index);
	}

	void ShowBlinds() {
		SetBlindHiddenState(false);
	}

	void HideBlinds() {
		SetBlindHiddenState(true);
	}

	protected void SetBlindHiddenState(bool state) {
		Print("[RL_HouseComponent] SetBlindHiddenState " + state);
		if (!m_aRegisteredBlindIds) return;

		foreach (RplId blindId : m_aRegisteredBlindIds) {
			IEntity blindEntity = EPF_NetworkUtils.FindEntityByRplId(blindId);
			if (!blindEntity) continue;

			RL_HouseBlindComponent blindComponent = RL_Comp<RL_HouseBlindComponent>.Find(blindEntity);
			if (blindComponent) blindComponent.SetBlindHiddenState(state);
		}
	}

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode()) return;
		if (!Replication.IsServer()) return;
		GetGame().GetCallqueue().CallLater(RegisterDelayed, 100, false);
	}

	void RegisterDelayed() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		if (!m_aOwnedUpgradeTypes) m_aOwnedUpgradeTypes = new array<int>();
		if (!m_aRegisteredDoorIds) m_aRegisteredDoorIds = new array<RplId>();

		m_RegisteredSellingSignId = Replication.INVALID_ID;
		m_RegisteredSpawnPointId = Replication.INVALID_ID;
		m_RegisteredStorageBoxId = Replication.INVALID_ID;

		//Print("[RL_HouseComponent] RegisterDelayed GetOrigin");
		vector position = eOwner.GetOrigin();
		m_sHouseId = string.Format("%1_%2_%3", Math.Round(position[0]), Math.Round(position[1]), Math.Round(position[2]));
		eOwner.GetWorldBounds(m_vHouseBoundsMin, m_vHouseBoundsMax);

		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		houseManager.RegisterHouse(eOwner, this);

		GetGame().GetCallqueue().CallLater(UpdateSellingSignVisibility, 1000, false);
		UpdateSpawnPointRestriction();
	}

	bool IsLocked() { return m_bIsLocked; }

	void SetLocked(bool locked) {
		m_bIsLocked = locked;

		if (locked) CloseAllDoors();
		Replication.BumpMe();
	}

	void ToggleLock() { SetLocked(!m_bIsLocked); }

	//! Server: true at most once per cooldown, so picking every door of one house sends one dispatch
	bool TakeAlarmAlert(int cooldownMs) {
		ChimeraWorld world = GetGame().GetWorld();
		if (!world) return false;

		WorldTimestamp now = world.GetServerTimestamp();
		if (m_AlarmAlertedAt && now.DiffMilliseconds(m_AlarmAlertedAt) < cooldownMs) return false;

		m_AlarmAlertedAt = now;
		return true;
	}

	protected void CloseAllDoors() {
		if (!m_aRegisteredDoorIds) return;

		foreach (RplId doorId : m_aRegisteredDoorIds) {
			IEntity doorEntity = EPF_NetworkUtils.FindEntityByRplId(doorId);
			if (!doorEntity) continue;

			RL_HouseDoorComponent doorComponent = RL_Comp<RL_HouseDoorComponent>.Find(doorEntity);
			if (doorComponent) doorComponent.CloseDoor();
		}
	}

	bool IsPlayerOwner(int characterId) { return IsOwned() && m_iOwnerCid == characterId; }

	string GetHouseId() { return m_sHouseId; }

	void SetUpgrades(array<ref RL_BaseUpgradeData> upgrades) {
		m_aUpgrades = upgrades;
		RL_BaseUpgradeHelper.UpdateOwnedUpgradeTypes(m_aUpgrades, m_aOwnedUpgradeTypes);

		if (Replication.IsServer()) {
			//SpawnUpgrades();
			UpdateSpawnPointRestriction();
		}

		Replication.BumpMe();
	}

	override void AddUpgrade(RL_BaseUpgradeData upgrade) {
		super.AddUpgrade(upgrade);
		UpdateSpawnPointRestriction();
		Replication.BumpMe();
	}

	protected void UpdateSpawnPointRestriction() {
		if (!Replication.IsServer()) return;
		if (m_RegisteredSpawnPointId == Replication.INVALID_ID) return;

		IEntity spawnEntity = EPF_NetworkUtils.FindEntityByRplId(m_RegisteredSpawnPointId);
		if (!spawnEntity) return;

		RL_HouseSpawnComponent spawnComponent = RL_Comp<RL_HouseSpawnComponent>.Find(spawnEntity);
		if (spawnComponent) {
			bool hasPlayerSpawnUpgrade = HasUpgradeType(HouseUpgrades.PLAYER_SPAWN);
			bool isOwned = IsOwned();
			spawnComponent.UpdateSpawnRestriction(isOwned, m_iOwnerCid, hasPlayerSpawnUpgrade);
		}
	}

	protected void DeleteHouseStorageBoxes() {
		if (!Replication.IsServer()) return;
		if (m_RegisteredStorageBoxId == Replication.INVALID_ID) return;

		IEntity storageBoxEntity = EPF_NetworkUtils.FindEntityByRplId(m_RegisteredStorageBoxId);
		if (!storageBoxEntity) return;

		RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageBoxEntity);
		Print("[DeleteDebug] DeleteHouseStorageBoxes");
		if (storageBox) SCR_EntityHelper.DeleteEntityAndChildren(storageBox);
	}

	bool GetHouseBounds(out vector houseBoundsMin, out vector houseBoundsMax) {
		houseBoundsMin = m_vHouseBoundsMin;
		houseBoundsMax = m_vHouseBoundsMax;
		return true;
	}

	bool IsListedForSale() { return m_iSaleAskingPrice > 0; }
	int GetSaleAskingPrice() { return m_iSaleAskingPrice; }
	int GetSaleOriginalPrice() { return m_iSaleOriginalPrice; }
	int GetSaleListedBy() { return m_iSaleListedBy; }
	bool IsSalePending() { return m_bSalePending; }
	int GetSaleFines() { return m_iSaleFines; }
	bool IsSaleFinesAccepted() { return m_bSaleFinesAccepted; }

	//! Server: a listing only stands while the owner who made it still owns the house.
	bool HasValidSaleListing() {
		return m_iSaleAskingPrice > 0 && IsOwned() && m_iSaleListedBy == m_iOwnerCid;
	}

	//! Server only. fines: the owner's unpaid fines the listing check saw; finesAccepted: the owner accepted that the
	//! fines are paid from the sale (the backend checks the fines again when the deed transfers).
	void SetSaleListing(int ownerCid, int askingPrice, int originalPrice, int fines = 0, bool finesAccepted = false) {
		if (!Replication.IsServer()) return;
		m_iSaleListedBy = ownerCid;
		m_iSaleAskingPrice = askingPrice;
		m_iSaleOriginalPrice = originalPrice;
		m_iSaleFines = fines;
		m_bSaleFinesAccepted = finesAccepted;
		Replication.BumpMe();
	}

	//! Server only. Also ends a pending sale.
	void ClearSaleListing() {
		if (!Replication.IsServer()) return;
		if (m_iSaleAskingPrice == 0 && m_iSaleListedBy == -1 && !m_bSalePending) return;
		m_iSaleListedBy = -1;
		m_iSaleAskingPrice = 0;
		m_iSaleOriginalPrice = 0;
		m_iSaleFines = 0;
		m_bSaleFinesAccepted = false;
		m_bSalePending = false;
		Replication.BumpMe();
	}

	//! Server only. While pending the house can't be sold to the bank, upgraded or furnished.
	void SetSalePending(bool pending) {
		if (!Replication.IsServer() || m_bSalePending == pending) return;
		m_bSalePending = pending;
		Replication.BumpMe();
	}

	//! Server: a completed player-to-player sale. The bought upgrades stay with the house; the seller's spawned
	//! upgrades and storage box and the placed furniture go, as in a bank sale (SetOwnerCid -1). The caller
	//! respawns the upgrades for the new owner.
	void TransferOwnership(int newOwnerCid) {
		if (!Replication.IsServer() || newOwnerCid <= 0) return;
		ClearUpgrades();
		DeleteHouseStorageBoxes();
		ClearDynamicUpgrades();
		if (m_aDynamicUpgrades) m_aDynamicUpgrades.Clear();
		SetOwnerCid(newOwnerCid);
	}
}
