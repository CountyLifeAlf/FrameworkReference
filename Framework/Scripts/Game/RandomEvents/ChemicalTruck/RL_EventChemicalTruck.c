modded class RL_RandomEventManager {
	static const string CHEMICAL_TRUCK_PREFAB = "{83FAFBE1A74E5C9C}Prefabs/Vehicles/Wheeled/HualHogan/HaulHoganDuPont.et";
	protected static Vehicle m_eChemTruck;
	protected static ref array<RL_TruckEventDropoffLocationComponent> m_aTruckDropoffLocations = {};

	void InitializeTruckDropoffLocations() {
		m_aTruckDropoffLocations = RL_TruckEventDropoffLocationComponent.GetAllDropoffLocations();
		PrintFormat("[RL_EventChemicalTruck] Found %1 truck dropoff locations", m_aTruckDropoffLocations.Count());
	}

	void EventChemicalTruck() {
		SpawnChemicalTruckEvent("chemicalTruck", CHEMICAL_TRUCK_PREFAB, "chemical truck");
	}

	void SetChemTruck(IEntity truck) {
		if (!Replication.IsServer()) return;

		Print("[EventChemicalTruck] SetChemTruck " + truck);
		m_eChemTruck = Vehicle.Cast(truck);
		if (!m_eChemTruck) return;

		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
		if (!truckEventComponent || !truckEventComponent.HasDropoffLocation()) return;

		RL_TruckEventDropoffLocationComponent selectedDropoff = RL_TruckEventDropoffLocationComponent.GetDropoffByLocation(truckEventComponent.GetDropoffLocation());
		if (selectedDropoff) selectedDropoff.SetAsActiveDropoff(true);
	}

	protected void SpawnChemicalTruckEvent(string spawnPointType, string prefabPath, string eventName) {
		if (!Replication.IsServer()) return;

		array<RL_RandomEventSpawnPoint> spawnPoints = GetAvailableSpawnPoints(spawnPointType);

		if (!spawnPoints || spawnPoints.Count() == 0) {
			PrintFormat("[RL_EventChemicalTruck] No available %1 spawn points found", spawnPointType);
			return;
		}

		if (m_aTruckDropoffLocations.Count() == 0) InitializeTruckDropoffLocations();

/*
		RL_TruckEventDropoffLocationComponent activeDropoff = RL_TruckEventDropoffLocationComponent.GetActiveDropoffLocation();
		if (activeDropoff) {
			Print("[RL_EventChemicalTruck] active dropoff found");
			return;
		}
*/

		if (m_aTruckDropoffLocations.Count() == 0) {
			Print("[RL_EventChemicalTruck] No truck dropoff locations found");
			return;
		}

		RL_TruckEventDropoffLocationComponent selectedDropoff = m_aTruckDropoffLocations.GetRandomElement();
		if (!selectedDropoff) {
			Print("[RL_EventChemicalTruck] Failed to select dropoff location");
			return;
		}

		RL_RandomEventSpawnPoint spawnPoint = spawnPoints.GetRandomElement();
		if (!spawnPoint) {
			Print("[RL_EventChemicalTruck] Failed to select spawnPoint location");
			return;
		}

		IEntity spawnedEntity;
		if (m_eChemTruck && !m_eChemTruck.IsDeleted()) {
			SCR_VehicleBuoyancyComponent vehicleBuoyancy = SCR_VehicleBuoyancyComponent.Cast(m_eChemTruck.FindComponent(SCR_VehicleBuoyancyComponent));
			if (!vehicleBuoyancy) {
				Print("[RL_EventChemicalTruck] shits fucked no floaty");
				return;
			}

			if (vehicleBuoyancy.IsInWater()) {
				Print("[RL_EventChemicalTruck] previous truck in water, continue with new and setting smoke");

				SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(m_eChemTruck);
				if (damageManager) {
					if (damageManager.GetState() != EDamageState.DESTROYED) {
						SCR_FlammableHitZone flammableHitZone = SCR_FlammableHitZone.Cast(damageManager.GetDefaultHitZone());
						if (flammableHitZone) {
							flammableHitZone.SetFireState(30, -1);
							flammableHitZone.LockFireRate();
						}
					}
				}

				spawnedEntity = spawnPoint.SpawnEntity(prefabPath, 120);
			} else {
				Print("[RL_EventChemicalTruck] previous truck still exists");
				spawnedEntity = m_eChemTruck;
			}
		} else {
			spawnedEntity = spawnPoint.SpawnEntity(prefabPath, 120);
		}

		if (!spawnedEntity) {
			PrintFormat("[RL_EventChemicalTruck] Failed to spawn %1", eventName);
			return;
		}

		PrintFormat("[RL_EventChemicalTruck] Spawned %1 at spawn point %2 location %3 entOrigin %4", eventName, spawnPoint.GetSpawnId(), spawnPoint.GetWorldPosition(), spawnedEntity.GetOrigin());
		Vehicle truck = Vehicle.Cast(spawnedEntity);
		if (!truck) {
			Print("[RL_EventChemicalTruck] shits fucked");
			return;
		}

		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(truck);
		if (!vehicleManagerComponent) {
			Print("[RL_EventChemicalTruck] shits fucked more");
			return;
		}
		//set propsm didnt work i think due to being called close to setlocked
		vehicleManagerComponent.m_sGarageId = -1;
		vehicleManagerComponent.m_sOwnerId = "SYSTEM";
		vehicleManagerComponent.m_sOwnerName = "Chemical Truck Event";
		vehicleManagerComponent.SetLockedState(true);

		//RL_TruckEventDropoffLocationComponent.ClearAllActiveDropoffs();
		selectedDropoff.SetAsActiveDropoff(true);

		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
		if (truckEventComponent) truckEventComponent.SetDropoffLocation(selectedDropoff.GetWorldPosition());

		m_eChemTruck = truck;

		string markerText = "Chemical Truck";
		RL_MapUtils.CreateMarkerServer(truck.GetOrigin(), markerText, "TRUCK", Color.Yellow, 7200000, RL_MARKER_TYPE.CivOnly);
		RL_Utils.NotifyAllCivs("A Dulect chemical truck has been spotted in the area", "TRUCK");
		RollPoliceDetectionChemicalTruck(selectedDropoff.GetWorldPosition());
	}

	protected void RollPoliceDetectionChemicalTruck(vector position) {
		int randomChance = Math.RandomInt(1, 3);
		if (randomChance == 1) {
			string message = "An informant has reported the future drop-off location of a stolen chemical truck";
			string markerMessage = "Stolen Chemical Truck Dropoff";
			IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", markerMessage, 1800000);
			int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
			RL_Utils.NotifyAllPolice(message, "Chemical Truck", "Informant Report", position, -1, "", 1800, markerRplId);
		}
	}
}
