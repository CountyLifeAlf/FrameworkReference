class RL_VehiclePurchaseContext : Managed {
	RplId entityId;
	string prefabName;
	string characterId;
	string characterName;
	int price;
	string licensePlate;
	int requestId;

	void RL_VehiclePurchaseContext(RplId id, string prefab, string charId, string charName, int vehiclePrice) {
		entityId = id;
		prefabName = prefab;
		characterId = charId;
		characterName = charName;
		price = vehiclePrice;
		licensePlate = string.Empty;
	}
}

class RL_VehicleRetrievalContext : Managed {
	RplId entityId;
	string prefabName;
	int garageId;
	string characterId;
	string characterName;
	int retrievalCost;
	int vehiclePrice;
	string vehicleColors;
	string licensePlate;
	RL_ELicensePlateType plateType;
	vector spawnTransform[4];
	float fuel;
	string hitZones;
	int garageStatus; // status before the retrieve locked the row (0, 98 or 99); restored if nothing comes out

	void RL_VehicleRetrievalContext(RplId id, string prefab, int garage, string charId, string charName, int cost, int price, string colors = string.Empty, string plate = string.Empty, RL_ELicensePlateType type = RL_ELicensePlateType.CIV, vector transform[4] = vector.Zero, float vehFuel = -1, string vehHitZones = string.Empty) {
		entityId = id;
		prefabName = prefab;
		garageId = garage;
		characterId = charId;
		characterName = charName;
		retrievalCost = cost;
		vehiclePrice = price;
		vehicleColors = colors;
		licensePlate = plate;
		plateType = type;
		spawnTransform = transform;
		fuel = vehFuel;
		hitZones = vehHitZones;
	}
}

modded class SCR_ChimeraCharacter {
	protected static const int m_iGarageRetrieveCost = 300;
	protected static const int m_iGarageRetrieveImpoundedCost = 1000; // status 2 = impounded
	protected static const float m_fGarageRetrieveChoppedMultiplier = 0.1; // status 3 = chopped
	protected static const float m_fGarageStoreRadius = 18.0;
	protected static const int GARAGE_STATUS_STORED = 0;
	protected static const int GARAGE_STATUS_RETRIEVING = 90;
	protected static const int GARAGE_STATUS_IMPOUNDED = 98;
	protected static const int GARAGE_STATUS_CHOPPED = 99;

	//! Stored, impounded and chopped vehicles can come out (each at its own fee). Out (1) and mid-retrieve (90) can't.
	protected static bool IsRetrievableGarageStatus(int status) {
		return status == GARAGE_STATUS_STORED || status == GARAGE_STATUS_IMPOUNDED || status == GARAGE_STATUS_CHOPPED;
	}

	protected RL_GarageUI m_garageMenu;
	protected ref array<ref RL_GarageItem> m_garageData;

	// Vehicles owned per make (RL_EVehicleMake -> count) for RL_VehicleOwnershipLimit. Server: read from the garage
	// when the dealership opens, raised on each paid purchase. Owner client: the copy the dealership shows. At most one
	// entry per make; dies with the character.
	protected static const int VEHICLE_MAKE_COUNTS_FRESH_SEC = 60;
	protected static const int VEHICLE_MAKE_COUNTS_COOLDOWN_SEC = 5;
	protected ref map<int, int> m_mVehicleMakeCounts;
	protected int m_iVehicleMakeCountsAt;
	protected int m_iVehicleMakeCountsAskedAt;
	protected ref ScriptInvoker m_OnVehicleMakeCounts;

	//! Owner client: ask for the per-make counts (the dealership asks when it opens).
	void RequestVehicleMakeCounts() {
		if (IsDeleted()) return;
		Rpc(RpcAsk_VehicleMakeCounts);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_VehicleMakeCounts() {
		RL_Utils.LogRpcAsk("RpcAsk_VehicleMakeCounts", this);
		if (IsDeleted() || !IsValidCharacter()) return;
		string characterId = GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;

		int now = System.GetUnixTime();
		if (m_mVehicleMakeCounts && now - m_iVehicleMakeCountsAt < VEHICLE_MAKE_COUNTS_FRESH_SEC) {
			SendVehicleMakeCounts();
			return;
		}
		// At most one garage read per character every few seconds (also covers a read still in flight).
		if (now - m_iVehicleMakeCountsAskedAt < VEHICLE_MAKE_COUNTS_COOLDOWN_SEC) return;
		m_iVehicleMakeCountsAskedAt = now;
		RL_VehiclePurchaseHelper.GetInstance().LoadMakeCounts(characterId);
	}

	//! Server: counts read from the garage (RL_VehiclePurchaseHelper).
	void SetVehicleMakeCounts(map<int, int> counts) {
		if (!counts) return;
		m_mVehicleMakeCounts = counts;
		m_iVehicleMakeCountsAt = System.GetUnixTime();
	}

	bool HasVehicleMakeCounts() { return m_mVehicleMakeCounts != null; }

	int GetVehicleMakeCount(int make) {
		int count;
		if (m_mVehicleMakeCounts) m_mVehicleMakeCounts.Find(make, count);
		return count;
	}

	//! Server: a vehicle of this make was paid for; its garage row follows.
	void AddVehicleMakeCount(int make) {
		if (!m_mVehicleMakeCounts || !RL_VehicleClassification.IsKnownMake(make)) return;
		m_mVehicleMakeCounts.Set(make, GetVehicleMakeCount(make) + 1);
	}

	//! Server: a player-to-player sale moved a garage row, so the next limit check reads the garage again.
	void ForgetVehicleMakeCounts() {
		m_mVehicleMakeCounts = null;
		m_iVehicleMakeCountsAt = 0;
	}

	//! Server: the garage list a retrieval trusts is stale (a sold vehicle's row is gone); the menu reloads it.
	void ForgetGarageData() {
		m_garageData = null;
	}

	void SendVehicleMakeCounts() {
		if (IsDeleted() || !m_mVehicleMakeCounts) return;
		Rpc(RpcDo_VehicleMakeCounts, RL_VehicleOwnershipLimit.Encode(m_mVehicleMakeCounts));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_VehicleMakeCounts(string counts) {
		if (RL_Utils.IsDedicatedServer()) return;
		m_mVehicleMakeCounts = RL_VehicleOwnershipLimit.Decode(counts);
		if (m_OnVehicleMakeCounts) m_OnVehicleMakeCounts.Invoke();
	}

	ScriptInvoker GetOnVehicleMakeCounts() {
		if (!m_OnVehicleMakeCounts) m_OnVehicleMakeCounts = new ScriptInvoker();
		return m_OnVehicleMakeCounts;
	}

	//! Server: requestId is the shop transaction still waiting (not finished, timed out or replaced).
	bool IsCurrentItemShopTxn(int requestId) {
		return requestId != 0 && requestId == m_iItemShopTxnRequestId && m_iItemShopTxnPendingUntil > System.GetUnixTime();
	}

	void RejectVehiclePurchase(string reason) { RejectItemShopRequest(reason); }

	bool StoreVehicle(IEntity garage) {
		if (IsDeleted() || !garage || garage.IsDeleted()) return false;

		//Print("[RL_VehicleSystem] StoreVehicle GetOrigin");
		array<IEntity> nearbyVehicles = RL_Utils.GetNearbyVehicles(garage.GetOrigin(), m_fGarageStoreRadius);

		if (!nearbyVehicles || nearbyVehicles.IsEmpty()) {
			RL_Utils.Notify("No nearby vehicles to store.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}

		IEntity vehicleToStore = null;
		foreach (IEntity vehicle : nearbyVehicles) {
			if (!vehicle || vehicle.IsDeleted()) continue;

			RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (!vehicleManagerComponent) continue;

			string ownerId = vehicleManagerComponent.GetOwnerId();
			if (!ownerId || GetCharacterId() != ownerId) continue;

			if (!vehicleManagerComponent.GetGarageId()) continue;

			if (vehicleManagerComponent.IsOnTowTruck() || vehicleManagerComponent.IsSalePending()) continue;

			RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(vehicle);
			if (towTruckComp && towTruckComp.GetLoadedVehicle()) continue;

			vehicleToStore = vehicle;
			break;
		}

		if (!vehicleToStore) {
			RL_Utils.Notify("No owned vehicles nearby to store.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}

		RplId vehicleRplId = EPF_NetworkUtils.GetRplId(vehicleToStore);
		if (!vehicleRplId.IsValid()) return false;
		RplId garageRplId = EPF_NetworkUtils.GetRplId(garage);
		if (!garageRplId.IsValid()) return false;

		Rpc(RpcAsk_StoreVehicle, vehicleRplId, garageRplId);
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_StoreVehicle(RplId vehicleRplId, RplId garageRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_StoreVehicle", this);

		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted()) {
			Print("Cancel StoreVehicle. Vehicle not found");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		IEntity garage = EPF_NetworkUtils.FindEntityByRplId(garageRplId);
		if (!garage || garage.IsDeleted()) {
			Print("Cancel StoreVehicle. Garage not found");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		RL_VehicleSystemComponent vehicleSystemComponent = RL_Comp<RL_VehicleSystemComponent>.Find(garage);
		if (!vehicleSystemComponent) {
			Print("Cancel StoreVehicle. Invalid garage");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!vehicleManagerComponent) {
			Print("Cancel StoreVehicle. No vehicle manager component");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		string ownerId = vehicleManagerComponent.GetOwnerId();
		if (!ownerId || GetCharacterId() != ownerId) {
			Print("Cancel StoreVehicle. Player is not owner");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		int garageId = vehicleManagerComponent.GetGarageId();
		if (!garageId) {
			Print("Cancel StoreVehicle. No garage ID");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		// A pending sale may already have moved the garage row to the buyer.
		if (vehicleManagerComponent.IsSalePending()) {
			Notify("That vehicle is in a sale that hasn't finished.", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}

		// Storing deletes the vehicle with its children: a towed vehicle, or the one on a loaded tow truck, would go
		// with it. The client checks this too, but it can't see a loaded vehicle that hasn't streamed in yet.
		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(vehicle);
		if (vehicleManagerComponent.IsOnTowTruck() || (towTruckComp && towTruckComp.GetLoadedVehicle())) {
			Print("Cancel StoreVehicle. Vehicle is on a tow truck or carrying one");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		if (!RL_Utils.WithinDistance(vehicle, garage, m_fGarageStoreRadius)) {
			Print("Cancel StoreVehicle. Vehicle too far from garage");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		if (!RL_Utils.WithinDistance(this, garage, m_fGarageStoreRadius)) {
			Print("Cancel StoreVehicle. Garage too far from player");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		if (!RL_Utils.WithinDistance(this, vehicle, m_fGarageStoreRadius)) {
			Print("Cancel StoreVehicle. Vehicle too far from player");
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		vehicleManagerComponent.SetLockedState(true);
		DeleteVehicleAndUpdate(vehicle, garageId);
	}

	protected void DeleteVehicleAndUpdate(IEntity vehicle, int garageId, int retryI = 1) {
		Print("[RL_VehicleSystem] DeleteVehicleAndUpdate");
		if (retryI > 4 || !vehicle || vehicle.IsDeleted()) {
			Rpc(RpcDo_StoreVehicleCallback, false);
			return;
		}

		if (RL_Utils.EjectAllPlayers(vehicle)) {
			retryI++;
			GetGame().GetCallqueue().CallLater(DeleteVehicleAndUpdate, (500*retryI), false, vehicle, garageId, retryI);
			return;
		}

		// No plate write here: the vehicle comes back out with its registered plate, so a swapped or
		// removed plate must not reach the garage row (it also wiped plateType on every store).

		float fuelPct = ReadVehicleFuel(vehicle);
		string hitZonesJson = ReadVehicleHitZones(vehicle);

		SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
		UpdateGarageState(garageId, 0, fuelPct, hitZonesJson);
		Rpc(RpcDo_StoreVehicleCallback, true);
	}

	protected float ReadVehicleFuel(IEntity vehicle) {
		SCR_FuelManagerComponent fuelMgr = SCR_FuelManagerComponent.Cast(vehicle.FindComponent(SCR_FuelManagerComponent));
		if (!fuelMgr) return -1;

		float currentFuel, maxFuel, percentage;
		fuelMgr.GetTotalValuesOfFuelNodes(currentFuel, maxFuel, percentage);
		if (maxFuel <= 0) return -1;

		return percentage;
	}

	protected string ReadVehicleHitZones(IEntity vehicle) {
		SCR_VehicleDamageManagerComponent damageMgr = SCR_VehicleDamageManagerComponent.Cast(vehicle.FindComponent(SCR_VehicleDamageManagerComponent));
		if (!damageMgr) return string.Empty;

		array<HitZone> hitZones = {};
		damageMgr.GetAllHitZonesInHierarchy(hitZones);
		if (!hitZones || hitZones.IsEmpty()) return string.Empty;

		JsonSaveContext jsonCtx = new JsonSaveContext();

		array<string> zoneNames = {};
		array<float> zoneHealths = {};

		foreach (HitZone hz : hitZones) {
			if (!hz) continue;

			string name = hz.GetName();
			if (!name || name.IsEmpty()) continue;

			zoneNames.Insert(name);
			zoneHealths.Insert(hz.GetHealthScaled());
		}

		jsonCtx.WriteValue("names", zoneNames);
		jsonCtx.WriteValue("healths", zoneHealths);
		return jsonCtx.SaveToString();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StoreVehicleCallback(bool vehicleStored) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (vehicleStored)
			RL_Utils.Notify("Succesfully stored vehicle in garage.", "GARAGE", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify("No owned vehicles nearby to store.", "GARAGE", 5, RL_NotificationType.ERROR);
	}

	bool RetrieveVehicle(RplId entityRplId, RL_GarageItem garageItem) {
		SCR_ChimeraCharacter localChar = RL_Utils.GetLocalCharacter();
		if (!localChar || localChar.IsDeleted()) return false;
		int vehicleStatus = garageItem.GetStatus();
		int baseCost = GetRetrievalCostForStatus(vehicleStatus, garageItem.GetVehiclePrice());
		if (baseCost > localChar.GetBank()) {
			string statusText = string.Empty;
			if (vehicleStatus == 98)
				statusText = " (impounded)";
			else if (vehicleStatus == 99)
				statusText = " (chopped)";
				
			RL_Utils.Notify(string.Format("You need at least $%1 in the bank to retrieve this vehicle%2!", baseCost, statusText), "GARAGE");
			return false;
		}

		if (!IsRetrievableGarageStatus(vehicleStatus)) {
			RL_Utils.Notify("Vehicle unavailable.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}

		// Get free spawn position client-side
		IEntity npcEntity = EPF_NetworkUtils.FindEntityByRplId(entityRplId);
		if (!npcEntity || npcEntity.IsDeleted()) {
			RL_Utils.Notify("Garage location not found.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}

		RL_VehicleSystemComponent vehicleSystem = RL_Comp<RL_VehicleSystemComponent>.Find(npcEntity);
		if (!vehicleSystem) {
			RL_Utils.Notify("Garage system not available.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}

		if(vehicleSystem.IsPrefabSpawnBlocked(garageItem.GetPrefab())) {
			RL_Utils.Notify("You cannot spawn that vehicle here.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}
		EntitySpawnParams spawnParams = vehicleSystem.GetFreeSpawn(garageItem.GetPrefab());
		vector spawnTransform[4];

		// If null returned and house ask server for ai road spawn
		if (!spawnParams && !vehicleSystem.GetIsHouse()) {
			RL_Utils.Notify("The spawnpoint is blocked.", "GARAGE", 5, RL_NotificationType.ERROR);
			return false;
		}
		if(spawnParams) spawnTransform = spawnParams.Transform;

		Rpc(RpcAsk_RetrieveVehicle, entityRplId, garageItem.GetVehicleId(), spawnTransform);
		return true;
	}

	protected int GetRetrievalCostForStatus(int status, int vehiclePrice = 0) {
		if (status == 98) {
			return m_iGarageRetrieveImpoundedCost;
		} else if (status == 99) {
			if (vehiclePrice > 0) {
				return (int)Math.Max(300, Math.Min(30000, Math.Round(vehiclePrice * m_fGarageRetrieveChoppedMultiplier)));
			} else {
				return 300;
			}
		} else {
			return m_iGarageRetrieveCost;
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RetrieveVehicle(RplId entityId, int vehicleGarageId, vector spawnTransform[4]) {
		RL_Utils.LogRpcAsk("RpcAsk_RetrieveVehicle", this);
		if (!m_garageData) {
			Print("RpcAsk_RetrieveVehicle: Invalid garageData");
			return;
		}

		if (IsDeleted()) {
			Print("RpcAsk_RetrieveVehicle: Invalid character");
			return;
		}

		string characterId = GetCharacterId();
		string characterName = GetCharacterName();

		if (!characterId || characterId.IsEmpty()) {
			Print("RpcAsk_RetrieveVehicle: Invalid character ID");
			return;
		}

		IEntity actionEntity = EPF_NetworkUtils.FindEntityByRplId(entityId);
		if (actionEntity && !actionEntity.IsDeleted()) {
			EL_NpcBaseEntity npcBase = EL_NpcBaseEntity.Cast(actionEntity);
			if (npcBase) {
				if (npcBase.GetNextAllowedTS() > System.GetUnixTime()) {
					Rpc(RpcDo_RetrieveVehicleCallback, false, 0, true);
					return;
				}
				npcBase.SetNextAllowedTS(System.GetUnixTime() + 2);
			}

			RL_VehicleSystemComponent vehicleSystem = RL_Comp<RL_VehicleSystemComponent>.Find(actionEntity);
			if (!vehicleSystem) {
				Print("Cancel RetrieveVehicle. no vehicleSystem found on " + actionEntity);
				Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
				return;
			}

			if (!RL_Utils.WithinDistance(this, actionEntity, 5)) {
				Print("Cancel RetrieveVehicle. actionEntity too far from player");
				Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
				return;
			}
		} else {
			Print("Cancel RetrieveVehicle. no actionEntity");
			Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
			return;
		}

		RL_GarageItem garageItem;
		foreach (RL_GarageItem item : m_garageData) {
			if (!item) continue;
			if (item.GetVehicleId() == vehicleGarageId) {
				garageItem = item;
				break;
			}
		}

		if (!garageItem) {
			Print("Cancel RetrieveVehicle. invalid garageItem vId=" + vehicleGarageId + " cId=" + characterId);
			Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
			return;
		}

		// Status comes from the server's own garage list, never the client. 1 (out) and 90 (a retrieve
		// already in flight) are refused quietly: a double press reaches this legitimately.
		int vehicleStatus = garageItem.GetStatus();
		if (!IsRetrievableGarageStatus(vehicleStatus)) return;

		// Refuse before charging: Spawn() refuses these too, but only after the money was taken.
		RL_VehicleSystemComponent garageSystem = RL_Comp<RL_VehicleSystemComponent>.Find(actionEntity);
		if (!garageSystem || garageSystem.IsPrefabSpawnBlocked(garageItem.GetPrefab()) || !RL_VehicleClassification.Get(garageItem.GetPrefab()).m_bHasManager) {
			Notify("You cannot spawn that vehicle here.", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}
		garageItem.SetStatus(GARAGE_STATUS_RETRIEVING);

		string prefabName = garageItem.GetPrefab();
		int garageId = garageItem.GetVehicleId();
		int vehiclePrice = garageItem.GetVehiclePrice();
		string vehicleColors = garageItem.GetVehicleColors();
		string licensePlate = garageItem.GetLicensePlate();
		int plateTypeInt = garageItem.GetPlateType();
		float vehicleFuel = garageItem.GetFuel();
		string vehicleHitZones = garageItem.GetHitZones();

		RL_ELicensePlateType plateType = plateTypeInt;

		int retrievalCost = GetRetrievalCostForStatus(vehicleStatus, vehiclePrice);
		if (retrievalCost < 0) {
			garageItem.SetStatus(vehicleStatus);
			return;
		}
		RL_VehicleRetrievalContext context = new RL_VehicleRetrievalContext(entityId, prefabName, garageId, characterId, characterName, retrievalCost, vehiclePrice, vehicleColors, licensePlate, plateType, spawnTransform, vehicleFuel, vehicleHitZones);
		context.garageStatus = vehicleStatus;
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(characterId, 0, -retrievalCost, this, "RetrieveVehicleTransactionCallback", context);
	}

	void RetrieveVehicleTransactionCallback(bool success, Managed context) {
		Print("RetrieveVehicleTransactionCallback");
		RL_VehicleRetrievalContext typedContext = RL_VehicleRetrievalContext.Cast(context);
		if (!success || !typedContext) {
			ReleaseRetrieval(typedContext, false);
			Rpc(RpcDo_RetrieveVehicleCallback, false, 0, false);
			return;
		}

		RplId entityId = typedContext.entityId;
		string prefabName = typedContext.prefabName;
		int garageId = typedContext.garageId;
		string characterId = typedContext.characterId;
		string characterName = typedContext.characterName;
		int retrievalCost = typedContext.retrievalCost;
		int vehiclePrice = typedContext.vehiclePrice;
		string vehicleColors = typedContext.vehicleColors;
		string licensePlate = typedContext.licensePlate;
		RL_ELicensePlateType plateType = typedContext.plateType;
		vector spawnTransform[4] = typedContext.spawnTransform;
		float vehicleFuel = typedContext.fuel;
		string vehicleHitZones = typedContext.hitZones;

		if (!prefabName || prefabName.IsEmpty() || !characterId || characterId.IsEmpty()) {
			ReleaseRetrieval(typedContext, true);
			Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
			return;
		}

		IEntity actionEntity = EPF_NetworkUtils.FindEntityByRplId(entityId);
		if (!actionEntity || actionEntity.IsDeleted()) {
			ReleaseRetrieval(typedContext, true);
			Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
			return;
		}

		EL_NpcBaseEntity npcBase = EL_NpcBaseEntity.Cast(actionEntity);
		if (npcBase) npcBase.SetNextAllowedTS(System.GetUnixTime() + 5);

		RL_VehicleSystemComponent vehicleSystem = RL_Comp<RL_VehicleSystemComponent>.Find(actionEntity);
		if (!vehicleSystem) {
			ReleaseRetrieval(typedContext, true);
			Rpc(RpcDo_RetrieveVehicleCallback, false, 1, false);
			return;
		}

		IEntity spawnResult = vehicleSystem.Spawn(prefabName, garageId, characterId, characterName, vehiclePrice, spawnTransform, licensePlate, plateType);
		bool wasVehicleSpawned = false;

		if (spawnResult && !spawnResult.IsDeleted()) {
			wasVehicleSpawned = true;
			UpdateGarageState(garageId, 1);

			RplId vehicleRplId = EPF_NetworkUtils.GetRplId(spawnResult);
			if (vehicleRplId.IsValid()) {
				if (vehicleColors && !vehicleColors.IsEmpty()) GetGame().GetCallqueue().CallLater(ApplyColorsFromJson, 1000, false, vehicleRplId, vehicleColors);
				if (vehicleFuel >= 0 || (vehicleHitZones && !vehicleHitZones.IsEmpty())) GetGame().GetCallqueue().CallLater(ApplyVehicleCondition, 1500, false, vehicleRplId, vehicleFuel, vehicleHitZones);
			}

			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", spawnResult.GetOrigin().ToString());
			jsonData.WriteValue("prefab", prefabName);
			jsonData.WriteValue("retrievalCost", retrievalCost);
			jsonData.WriteValue("vehiclePrice", vehiclePrice);
			jsonData.WriteValue("licensePlate", licensePlate);
			jsonData.WriteValue("plateType", (int)plateType);
			jsonData.WriteValue("garageId", garageId);
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			if (characterHelper) characterHelper.PlayerLog(characterId, "Retrieved Vehicle", jsonData.SaveToString());

			GetGame().GetCallqueue().CallLater(DelayedSave, 3000, false, spawnResult);
		} else {
			ReleaseRetrieval(typedContext, true);
		}

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(this);
		if (keysComp) keysComp.ReceiveVehicleKey(garageId, prefabName);

		Rpc(RpcDo_RetrieveVehicleCallback, wasVehicleSpawned, retrievalCost, false);
	}

	//! Nothing came out: make the vehicle retrievable again and, when it was paid for, refund the fee.
	protected void ReleaseRetrieval(RL_VehicleRetrievalContext context, bool paid) {
		if (!context) return;
		if (paid && context.retrievalCost > 0) {
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			if (characterHelper) characterHelper.TransactMoney(context.characterId, 0, context.retrievalCost);
			Print("[RL_VehicleSystem] Retrieve refunded cid=" + context.characterId + " garageId=" + context.garageId + " cost=" + context.retrievalCost);
		}
		if (!m_garageData) return;
		foreach (RL_GarageItem item : m_garageData) {
			if (item && item.GetVehicleId() == context.garageId && item.GetStatus() == GARAGE_STATUS_RETRIEVING) {
				// Back to what it was, so a failed chopped/impounded retrieve keeps its fee.
				item.SetStatus(context.garageStatus);
				return;
			}
		}
	}

	protected void DelayedSave(IEntity vehicle) {
		EPF_PersistenceComponent epfComp = RL_Comp<EPF_PersistenceComponent>.Find(vehicle);
		if (epfComp) epfComp.Save();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_RetrieveVehicleCallback(bool spawnResult, int retrievalCost, bool waitResult) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (spawnResult) {
			RL_Utils.Notify(string.Format("Vehicle retrieved from garage. $%1 was removed from your bank", retrievalCost), "GARAGE", 5, RL_NotificationType.SUCCESS);
		} else {
			if (waitResult) {
				RL_Utils.Notify("You need to wait to spawn another vehicle here.", "GARAGE", 5, RL_NotificationType.ERROR);
				return;
			}

			if (retrievalCost == 0) {
				RL_Utils.Notify("You don't have enough money in the bank to retrieve this vehicle.", "GARAGE", 5, RL_NotificationType.ERROR);
			} else {
				RL_Utils.Notify("Vehicle returned to your garage and you were not charged. The spawn point might be blocked.", "GARAGE", 5, RL_NotificationType.ERROR);
			}
		}
	}

	// The buyer is the requesting character and the shop is the one it stands at;
	// both are derived on the server. Paid from the bank; see RL_VehiclePurchaseHelper.
	bool PurchaseVehicle(int shopId, int shopItemId)
	{
		if (IsDeleted()) return false;
		Rpc(RpcAsk_PurchaseVehicle, shopId, shopItemId);
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchaseVehicle(int shopId, int shopItemId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchaseVehicle", this);
		if (IsDeleted() || !IsValidCharacter()) return;
		string characterId = GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return;

		IEntity shopEntity;
		string failReason;
		if (!RL_ShopAccessUtils.FindAuthorizedShop(this, shopId, "Vehicle", shopEntity, failReason) || !RL_Comp<RL_VehicleSystemComponent>.Find(shopEntity))
		{
			Print("RpcAsk_PurchaseVehicle - access denied cid=" + characterId + " shopId=" + shopId + " reason=" + failReason);
			if (failReason.IsEmpty()) failReason = "This shop can't sell vehicles right now.";
			RejectItemShopRequest(failReason);
			return;
		}

		RL_BaseShopItem shopItem = RL_ShopUtils.GetShopItemFromCache(this, shopId, shopItemId, "Vehicle");
		if (!shopItem || shopItem.GetPrice() < 1 || shopItem.GetPrefab().IsEmpty())
		{
			Print("RpcAsk_PurchaseVehicle - GetShopItemFromCache failed shopId=" + shopId + " shopItemId=" + shopItemId + " characterId=" + characterId);
			RejectItemShopRequest("This vehicle is no longer available.");
			return;
		}
		if (RL_ShopAccessUtils.IsDonatorLocked(this, shopItem))
		{
			RejectItemShopRequest(RL_ShopAccessUtils.GetDonatorLockMessage(shopItem.GetDonatorLevel()));
			return;
		}

		int price = shopItem.GetPrice();
		if (price > GetBank())
		{
			RejectItemShopRequest("You don't have enough money in the bank.");
			return;
		}

		// Owned-vehicle limit per make (admin level 3+ exempt). The counts are normally loaded when the dealership
		// opened; a paid purchase raises them before the next one can start, so they can't be raced.
		int make = RL_VehicleClassification.GetMake(shopItem.GetPrefab());
		bool limited = RL_VehicleOwnershipLimit.Applies(this, make);
		if (limited && m_mVehicleMakeCounts && GetVehicleMakeCount(make) >= RL_VehicleOwnershipLimit.MAX_PER_MAKE)
		{
			RejectItemShopRequest(RL_VehicleOwnershipLimit.LimitMessage(make));
			return;
		}

		int requestId;
		if (!TryBeginItemShopTxn(requestId))
		{
			RejectItemShopRequest("Please wait for your last transaction.");
			return;
		}

		RL_VehiclePurchaseHelper helper = RL_VehiclePurchaseHelper.GetInstance();
		if (limited && !m_mVehicleMakeCounts)
			helper.CheckLimitThenPurchase(characterId, GetCharacterName(), requestId, shopItem.GetPrefab(), price, EPF_NetworkUtils.GetRplId(shopEntity));
		else
			helper.BeginPurchase(characterId, GetCharacterName(), requestId, shopItem.GetPrefab(), price, EPF_NetworkUtils.GetRplId(shopEntity));

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("prefab", shopItem.GetPrefab());
		jsonData.WriteValue("totalPrice", price);
		jsonData.WriteValue("shop", "Vehicles");
		RL_CharacterDbHelper.GetInstance().PlayerLog(characterId, "Shop Purchase", jsonData.SaveToString());
	}

	void SendVehiclePurchaseResult(bool success)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_PurchaseVehicleCallback, success);
	}

	void SendVehicleSpawnResult(bool success)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_AddToGarageCallback, success);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PurchaseVehicleCallback(bool success) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success) {
			RL_Utils.Notify("You don't have enough money in the bank.", "SHOP", 5, RL_NotificationType.ERROR);
			if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(false, false);
			return;
		}
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if(character) RL_Utils.PlaySound("SOUND_NICERIDE", character.GetOrigin(), character);
		RL_Utils.Notify("Vehicle successfully purchased. It should spawn in the parking lot.", "SHOP", 5, RL_NotificationType.SUCCESS);
		if (m_OnItemShopTxn) m_OnItemShopTxn.Invoke(true, false);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_AddToGarageCallback(bool success) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success) RL_Utils.Notify("Failed to spawn your new ride. It should be in your garage.", "SHOP", 5, RL_NotificationType.ERROR);
	}

	protected void UpdateGarageState(int garageId, int active, float fuel = -1, string hitZonesJson = string.Empty) {
		RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
		if (garageHelper) garageHelper.UpdateGarageState(garageId, active, fuel, hitZonesJson);
	}

	void LoadGarage(RL_GarageUI garageMenu) {
		m_garageMenu = garageMenu;
		Rpc(RpcAsk_LoadGarage);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_LoadGarage() {
		RL_Utils.LogRpcAsk("RpcAsk_LoadGarage", this);
		RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
		garageHelper.LoadGarage(this, "LoadGarageCallback", GetCharacterId());
	}

	void LoadGarageCallback(bool success, string results) {
		Print("LoadGarageCallback");

		RL_GarageArray castedResults = new RL_GarageArray();
		castedResults.ExpandFromRAW(results);
		if (!castedResults.data) return;
		m_garageData = castedResults.data;

		Rpc(RpcDo_LoadGarageCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LoadGarageCallback(bool success, string results) {
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_LoadGarageCallback");
		if(!m_garageMenu) return;
		GetGame().GetScriptModule().Call(m_garageMenu, "OnGarageLoaded", true, null, success, results);
	}

	protected void ApplyColorsFromJson(RplId vehicleRplId, string colorsJson) {
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted()) return;

		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(colorsJson)) return;

		array<string> slotNames = {};
		array<int> slotColors = {};
		int bodyColor = -1;

		jsonCtx.ReadValue("slotNames", slotNames);
		jsonCtx.ReadValue("slotColors", slotColors);
		jsonCtx.ReadValue("bodyColor", bodyColor);

		RL_VehicleModsComponent modsComponent = RL_Comp<RL_VehicleModsComponent>.Find(vehicle);
		if (modsComponent) modsComponent.ApplyColorsWithAuthority(slotNames, slotColors, bodyColor);
	}

	protected void ApplyVehicleCondition(RplId vehicleRplId, float fuelPct, string hitZonesJson) {
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted()) return;

		if (fuelPct >= 0) {
			SCR_FuelManagerComponent fuelMgr = SCR_FuelManagerComponent.Cast(vehicle.FindComponent(SCR_FuelManagerComponent));
			if (fuelMgr) fuelMgr.SetTotalFuelPercentage(fuelPct);
		}

		if (!hitZonesJson || hitZonesJson.IsEmpty()) return;

		SCR_VehicleDamageManagerComponent damageMgr = SCR_VehicleDamageManagerComponent.Cast(vehicle.FindComponent(SCR_VehicleDamageManagerComponent));
		if (!damageMgr) return;

		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(hitZonesJson)) return;

		array<string> zoneNames = {};
		array<float> zoneHealths = {};
		jsonCtx.ReadValue("names", zoneNames);
		jsonCtx.ReadValue("healths", zoneHealths);

		if (!zoneNames || !zoneHealths || zoneNames.Count() != zoneHealths.Count()) return;

		array<HitZone> allHitZones = {};
		damageMgr.GetAllHitZonesInHierarchy(allHitZones);

		array<HitZone> namedHitZones = {};
		foreach (HitZone hzEntry : allHitZones) {
			if (!hzEntry) continue;
			string hzName = hzEntry.GetName();
			if (!hzName || hzName.IsEmpty()) continue;
			namedHitZones.Insert(hzEntry);
		}

		int count = Math.Min(namedHitZones.Count(), zoneNames.Count());
		for (int i = 0; i < count; i++) {
			HitZone hz = namedHitZones[i];
			float savedHealth = zoneHealths[i];
			if (savedHealth < hz.GetHealthScaled()) hz.SetHealthScaled(savedHealth);
		}
	}

}
