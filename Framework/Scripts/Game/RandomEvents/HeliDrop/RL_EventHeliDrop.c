modded class RL_RandomEventManager
{
	const int HELI_DROP_MARKER_MINUTES = 35;
	const int HELI_DROP_BOX_CLEANUP_MINUTES = 35;
	const float HELI_DROP_ALTITUDE = 100.0;

	const string HELI_DROP_BOX_PREFAB = "{503D784174C20DCC}Prefabs/RandomEvents/HeliDrop/HeliDropCrate.et";

	const string HELI_DROP_RECIPES_PATH = "{8E0737055689D2D4}Configs/Crafting/Recipes/RL_CraftingRecipes.conf";
	protected static ref RL_CraftingRecipeList m_craftingRecipeListResult;

	//-----------------------------------------------------------------------------------------------
	void EventHeliDrop()
	{
		if (!Replication.IsServer())
			return;

		array<RL_RandomEventSpawnPoint> spawnPoints = GetAvailableSpawnPoints("heliDrop");
		if (!spawnPoints || spawnPoints.Count() == 0)
			return;

		RL_RandomEventSpawnPoint spawnPoint = spawnPoints.GetRandomElement();
		if (!spawnPoint)
			return;

		vector groundPos = spawnPoint.GetWorldPosition();
		vector dropPos = groundPos;
		dropPos[1] = dropPos[1] + HELI_DROP_ALTITUDE;

		IEntity box = spawnPoint.SpawnEntity(HELI_DROP_BOX_PREFAB, HELI_DROP_BOX_CLEANUP_MINUTES);
		if (!box) return;
		RL_HeliDropDescentComponent descentComp = RL_Comp<RL_HeliDropDescentComponent>.Find(box);
		if (!descentComp)
		{
			spawnPoint.ForceCleanup();
			return;
		}

		// Parachute is the in the Parachute slot on the prefab.
		// Smoke is handled inside the descent component and is in the PreFab (hidden during fall, shown on landing).
		IEntity parachute = GetHeliDropSlotEntity(box, "Parachute");
		FillHeliDropCrate(box);
		descentComp.StartDescent(dropPos, groundPos[1], parachute);

		// Alert players the moment the drop spawns in.
		SendHeliDropAlerts(groundPos);
	}

	//-----------------------------------------------------------------------------------------------
	protected void SendHeliDropAlerts(vector groundPos)
	{
		RL_Utils.NotifyAllCivs("A supply heli drop is inbound", "HELI DROP");
		RL_MapUtils.CreateMarkerServer(groundPos, "Heli Drop", "HELICOPTER_SHOP", Color.Green, HELI_DROP_MARKER_MINUTES * 60000, RL_MARKER_TYPE.CivOnly);
		RL_MapUtils.CreateMarkerFromPrefabServer(groundPos, "{21105AB84E1BB532}Prefabs/World/Locations/Common/RL_MapMarkerRedZone.et", "Heli Drop", HELI_DROP_MARKER_MINUTES * 60000);

		RollPoliceDetectionHeliDrop(groundPos);
	}

	//-----------------------------------------------------------------------------------------------
	protected IEntity GetHeliDropSlotEntity(IEntity box, string slotName)
	{
		SlotManagerComponent slotManager = RL_Comp<SlotManagerComponent>.Find(box);
		if (!slotManager)
			return null;

		EntitySlotInfo slot = slotManager.GetSlotByName(slotName);
		if (!slot)
			return null;

		return slot.GetAttachedEntity();
	}

	//-----------------------------------------------------------------------------------------------
	protected void FillHeliDropCrate(IEntity crateEntity)
	{
		if (!crateEntity)
			return;

		SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(crateEntity);
		if (!storageComp)
			return;

		ScriptedInventoryStorageManagerComponent invMgr = RL_Comp<ScriptedInventoryStorageManagerComponent>.Find(crateEntity);
		if (!invMgr)
			return;

		// The crate prefab spawns locked and CanStoreItem refuses inserts into a locked storage, so open it for the fill.
		storageComp.SetStorageLock(false);

		// chanceToSpawn: 1 = always, 2 = 50%, 3 = 33%, 4 = 25%
		TrySpawnRandomRecipeItems(invMgr, storageComp, "Rifles",       2, 4, 2);
		TrySpawnRandomRecipeItems(invMgr, storageComp, "Handguns",     1, 2, 3);
		TrySpawnRandomRecipeItems(invMgr, storageComp, "Magazines",    6, 12, 1);
		//TrySpawnRandomRecipeItems(invMgr, storageComp, "Weapon Parts", 1, 2, 2);
		TrySpawnRandomRecipeItems(invMgr, storageComp, "Vests",        1, 2, 3);
		TrySpawnRandomRecipeItems(invMgr, storageComp, "Backpacks",    1, 2, 4);
		//TrySpawnRandomRecipeItems(invMgr, storageComp, "Materials",    1, 3, 2);

		storageComp.SetStorageLock(true);
	}

	//-----------------------------------------------------------------------------------------------
	//! chanceToSpawn: 1 = always, 2 = 50%, 3 = 33%, 4 = 25%, etc.
	protected void TrySpawnRandomRecipeItems(
		InventoryStorageManagerComponent inventoryManager,
		SCR_UniversalInventoryStorageComponent storageComponent,
		string category, int minCount, int maxCount, int chanceToSpawn = 1)
	{
		if (chanceToSpawn > 1 && Math.RandomInt(0, chanceToSpawn) != 0)
			return;

		int itemCount = minCount;
		if (maxCount > minCount)
			itemCount = Math.RandomInt(minCount, maxCount);

		itemCount = Math.Max(1, (int)Math.Ceil(itemCount * RL_Utils.GetEventMultiplier()));

		for (int i = 0; i < itemCount; i++)
		{
			ResourceName prefabPath = GetRandomCraftingRecipeOutput(category);
			if (prefabPath.IsEmpty())
				return;

			TrySpawnItems(inventoryManager, storageComponent, prefabPath, 1, 1);
		}
	}

	//-----------------------------------------------------------------------------------------------
	//! Returns a random `outputItem` ResourceName from the crafting recipe config, filtered by category.
	//! Pass empty category to draw from all recipes. Returns empty string if no match.
	protected ResourceName GetRandomCraftingRecipeOutput(string category)
	{
		if (!m_craftingRecipeListResult) m_craftingRecipeListResult = SCR_ConfigHelperT<RL_CraftingRecipeList>.GetConfigObject(HELI_DROP_RECIPES_PATH);
		if (!m_craftingRecipeListResult || !m_craftingRecipeListResult.Recipes || m_craftingRecipeListResult.Recipes.Count() == 0) return string.Empty;

		array<ResourceName> matches = {};
		foreach (RL_CraftingRecipe recipe : m_craftingRecipeListResult.Recipes) {
			if (!recipe) continue;
			if (recipe.outputItem.IsEmpty()) continue;
			if (category != string.Empty && recipe.category != category) continue;
			if (recipe.requiredDonatorLevel > 0) continue;

			matches.Insert(recipe.outputItem);
		}

		if (matches.Count() == 0) return string.Empty;

		return matches.GetRandomElement();
	}

	//-----------------------------------------------------------------------------------------------
	protected void RollPoliceDetectionHeliDrop(vector position)
	{
		int randomChance = Math.RandomInt(1, 3);
		if (randomChance != 1)
			return;

		string message = "An informant has reported an inbound supply heli drop";
		string markerMessage = "Heli Drop Report";
		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", markerMessage, 1800000);
		int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
		RL_Utils.NotifyAllPolice(message, "Heli Drop", "Informant Report", position, -1, string.Empty, 1800, markerRplId);
	}
}
