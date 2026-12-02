modded class RL_RandomEventManager
{
	const int MINUTES_AFTER_ALERT = 2;
	const int MINUTES_MARKER_TOTAL = 20;
	
	const string HELI_CRASH_PREFAB = "{B93D3EE058C9011B}Prefabs/RandomEvents/CartelShipments/CartelHeliCrash.et";
	const string SHIPMENT_PREFAB = "{5C72091CB5B5AF13}Prefabs/RandomEvents/CartelShipments/CartelShipmentCrate.et";
	const string COCAINE_PREFAB = "{58E47FAA721D5EEC}Prefabs/Supplies/Cocaine_Brick.et";
	const string HEROIN_PREFAB = "{D0EAC6344C6CCAC8}Prefabs/Supplies/Heroin_Brick.et";
	const string FENTANYL_PREFAB = "{51F5F5E5E6A0C0EB}Prefabs/Supplies/Fentanyl_Bottle.et";
	const string WEED_SEED_PREFAB = "{6A7E0BA984422860}Prefabs/Items/Drugs/Weed/Weed_Seed_Bag.et";
	const string MAC10_RECIPE_PREFAB = "{0D50CFAA2E8A9938}Prefabs/Items/Core/Crafting/Recipes/RL_Mac10Recipe.et";
	const string SPECTRE_DRUM_MAG_RECIPE_PREFAB = "{0B2C1CE0FEB8B007}Prefabs/Items/Core/Crafting/Recipes/RL_SpectreDrumMagRecipe.et";
	const string DEDAL_OPTIC_PREFAB = "{DFE2140D9656F8D6}Prefabs/Items/Core/Crafting/Recipes/RL_Dedal17Recipe.et";
	const string PRESS_RECIPE_PREFAB = "{F11F88E45E13428B}Prefabs/Core/Building/RL_PBPenjyminTechPress.et";
	const string SCAR_RECIPE_PREFAB = "{D7306606DC4B247A}Prefabs/Items/Core/Crafting/Recipes/RL_ScarRecipe.et";

	// -----  METH
	const string METH_TABLE_PREFAB = "{33124AE0BA0EE545}Prefabs/Props/Civilian/MethTable.et";
	const string ACID_PREFAB = "{3BEE3F91FF3685A0}Prefabs/Items/Drugs/Meth/AcidBottle.et";
	const string ACETONE_PREFAB = "{959CD60AF8CE6A6B}Prefabs/Items/Drugs/Meth/AcetoneBottle.et";
	void EventCartelShipment()
	{
		StartCartelEvent("cartelShipment", SHIPMENT_PREFAB, "cartel shipment");
	}
	
	void EventCartelHeliCrash()
	{
		StartCartelEvent("cartelHeli", HELI_CRASH_PREFAB, "cartel heli crash");
	}
	
	protected void StartCartelEvent(string spawnPointType, string prefabPath, string eventName)
	{
		if (!Replication.IsServer())
			return;
		
		array<RL_RandomEventSpawnPoint> spawnPoints = GetAvailableSpawnPoints(spawnPointType);
		
		if (!spawnPoints || spawnPoints.Count() == 0)
		{
			PrintFormat("[RL_EventCartelShipment] No available %1 spawn points found", spawnPointType);
			return;
		}
		
		RL_RandomEventSpawnPoint spawnPoint = spawnPoints.GetRandomElement();
		if (!spawnPoint)
			return;

		string messageTitle = "CARTEL ACTIVITY";
		string message = "A cartel shipment is rolling in";
		if(spawnPointType == "cartelHeli")
		{
			message = "There are reports of a cartel heli crash landing";
		}
		string markerText = "Cartel Shipment";
		if (spawnPointType == "cartelHeli")
			markerText = "Cartel Heli Crash";

		RL_Utils.NotifyAllCivs(message, messageTitle);
		RL_MapUtils.CreateMarkerServer(spawnPoint.GetWorldPosition(), markerText, "COCAINE", Color.Red, (MINUTES_MARKER_TOTAL * 60000), RL_MARKER_TYPE.CivOnly);
		GetGame().GetCallqueue().CallLater(SpawnCartelEvent, (MINUTES_AFTER_ALERT * 60000), false, spawnPoint, spawnPointType, prefabPath, eventName);
	}
	protected void SpawnCartelEvent(RL_RandomEventSpawnPoint spawnPoint, string spawnPointType, string prefabPath, string eventName)
	{
			
		IEntity spawnedEntity = spawnPoint.SpawnEntity(prefabPath, 30);
		if (spawnedEntity)
		{
			PrintFormat("[RL_EventCartelShipment] Spawned %1 at spawn point %2", eventName, spawnPoint.GetSpawnId());
			FillCartelShipmentCrate(spawnedEntity);
			
			RollPoliceDetection(spawnPointType, spawnPoint.GetWorldPosition());
			
			string messageTitle = "CARTEL ACTIVITY";
			string message = "A cartel shipment has arrived";
			if(spawnPointType == "cartelHeli")
			{
				message = "A cartel trafficking helicopter has crashed.";
			}
			RL_Utils.NotifyAllCivs(message, messageTitle);
		}
		else
		{
			PrintFormat("[RL_EventCartelShipment] Failed to spawn %1", eventName);
		}
	}
	
	protected void FillCartelShipmentCrate(IEntity crateEntity)
	{
		if (!crateEntity)
			return;
		
		SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(crateEntity);
		if (!storageComp)
			return;
		
		ScriptedInventoryStorageManagerComponent invMgr = RL_Comp<ScriptedInventoryStorageManagerComponent>.Find(crateEntity);
		if (!invMgr)
			return;
		Print("[RL_EventCartelShipment] FillCartelShipmentCrate");
		// The crate prefab spawns locked and CanStoreItem refuses inserts into a locked storage, so open it for the fill.
		storageComp.SetStorageLock(false);
		TrySpawnItems(invMgr, storageComp, COCAINE_PREFAB, 30, 40);
		TrySpawnItems(invMgr, storageComp, FENTANYL_PREFAB, 3, 8);

		TrySpawnItems(invMgr, storageComp, DEDAL_OPTIC_PREFAB, 1, 1, 10);
		TrySpawnItems(invMgr, storageComp, MAC10_RECIPE_PREFAB, 1, 1, 20);
		TrySpawnItems(invMgr, storageComp, SPECTRE_DRUM_MAG_RECIPE_PREFAB, 1, 1, 30);
		TrySpawnItems(invMgr, storageComp, PRESS_RECIPE_PREFAB, 1, 1, 8);
		TrySpawnItems(invMgr, storageComp, WEED_SEED_PREFAB, 1, 1, 8);
		TrySpawnItems(invMgr, storageComp, SCAR_RECIPE_PREFAB, 1, 1, 100);
		TrySpawnItems(invMgr, storageComp, ACID_PREFAB, 1, 5, 50);
		TrySpawnItems(invMgr, storageComp, ACETONE_PREFAB, 1, 4, 75);
		TrySpawnItems(invMgr, storageComp, METH_TABLE_PREFAB, 1, 1, 100);
		storageComp.SetStorageLock(true);
	}
	
	protected void TrySpawnItems(
		InventoryStorageManagerComponent inventoryManager, 
		SCR_UniversalInventoryStorageComponent storageComponent,
		string prefabPath, int minCount, int maxCount, int chanceToSpawn = 1
	)
	{
		if (chanceToSpawn != 1 && Math.RandomInt(1, chanceToSpawn) != 1)
			return;
		
		if (!inventoryManager || !storageComponent)
			return;
		
		int itemCount = minCount;
		if(maxCount > minCount)
			itemCount = Math.RandomInt(minCount, maxCount);
		
		Resource itemResource = Resource.Load(prefabPath);
		if (!itemResource)
			return;
		
		for (int i = 0; i < itemCount; i++)
		{
			IEntity item = RL_Utils.SpawnEntityPrefab(itemResource);
			if (!item) continue;
			EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(item);
			if(pComp) pComp.SetSpawnSource("event_cartel", 0);
			if(prefabPath == WEED_SEED_PREFAB)
			{
				SetCartelWeedProps(item);
			}
			if (!inventoryManager.TryInsertItemInStorage(item, storageComponent))
			{
				Print("[DeleteDebug] EventCartelShipment_1");SCR_EntityHelper.DeleteEntityAndChildren(item);
				continue;
			}
		}
	}
	
	protected void SetCartelWeedProps(IEntity weedSeedItem)
	{

		RL_WeedSeedComponent weedSeedComp = RL_Comp<RL_WeedSeedComponent>.Find(weedSeedItem);
		if (!weedSeedComp) return;
	
		weedSeedComp.SetIndoorOnly(true);
		weedSeedComp.SetYield(3);
		weedSeedComp.SetQuality(0.5);
		weedSeedComp.SetGrowSpeedInterval(400);
		weedSeedComp.ChangeStrainName("WiFi 41");
	}
	
	protected void RollPoliceDetection(string spawnPointType, vector position)
	{
		int randomChance = Math.RandomInt(1, 5);
		if (randomChance == 1)
		{
			string message = "An informant has reported a cartel narco shipment.";
			string markerMessage = "Cartel Shipment Report";
			string title = "Cartel Shipment";
			if(spawnPointType == "cartelHeli")
			{
				markerMessage = "Cartel Heli Crash Report";
				message = "Reports of a cartel trafficking helicopter crash.";
				title = "Cartel Heli Crash";
			}
			IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", markerMessage, 1800000);
			int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
			RL_Utils.NotifyAllPolice(message, title, "Informant Report", position, -1, "", 1800, markerRplId);
		}
	}
	
}