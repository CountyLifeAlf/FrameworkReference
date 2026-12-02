modded class SCR_ChimeraCharacter {
	protected static const float MAX_BUILDING_PLACEMENT_DISTANCE = 15.0;

	bool RequestBuildingPlacement(vector position, vector angles, ResourceName gadgetPrefab) {
		RplComponent rplComponent = GetRplComponent();
		if (!rplComponent || !rplComponent.IsOwner()) return false;

		Rpc(RpcRequestBuildingPlacement, position, angles, gadgetPrefab);
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcRequestBuildingPlacement(vector position, vector angles, ResourceName gadgetPrefab) {
		RL_Utils.LogRpcAsk("RpcRequestBuildingPlacement", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		RL_PlacementComponentClass placementData = ResolveAndValidateBuildingPlacement(position, gadgetPrefab);
		if (!placementData) return;
		ResourceName resolvedPrefab = placementData.m_sBuildingPrefab;
		string buildingType = DetermineServerBuildingType(placementData.m_bIsDynamicUpgrade, position);

		SpawnBuildingOnServer(buildingType, position, angles, resolvedPrefab, gadgetPrefab);
	}
	
	protected RL_PlacementComponentClass ResolveAndValidateBuildingPlacement(vector position, ResourceName gadgetPrefab) {
		//Print("[RL_BuildingCharacter] ResolveAndValidateBuildingPlacement");
		vector playerPos = GetOrigin();
		float distance = vector.Distance(position, playerPos);
		if (distance > MAX_BUILDING_PLACEMENT_DISTANCE) return null;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted()) return null;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return null;

		array<IEntity> blueprints = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, gadgetPrefab);
		if (!blueprints || blueprints.IsEmpty()) return null;

		RL_PlacementComponent placementComp = RL_Comp<RL_PlacementComponent>.Find(blueprints[0]);
		if (!placementComp) return null;

		RL_PlacementComponentClass placementData = RL_PlacementComponentClass.Cast(placementComp.GetComponentData(blueprints[0]));
		if (!placementData) return null;

		if (!RL_PlacementComponentClass.ValidateResourceName(placementData.m_sBuildingPrefab)) return null;

		if (placementData.m_bRestrictToHouseBounds) {
			if (!IsPositionWithinOwnedBounds(character, position)) {
				Print("[RL_BuildingCharacter] ResolveAndValidateBuildingPlacement not within owned bounds " + character.GetCharacterId());
				return null;
			}
		}

		return placementData;
	}

	protected string DetermineServerBuildingType(bool isDynamicUpgrade, vector position) {
		if (!isDynamicUpgrade) return "";
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted()) return "";

		vector hBoundsMin, hBoundsMax;
		if (character.HasHouseBounds() && character.GetHouseBounds(hBoundsMin, hBoundsMax)) {
			if (IsPositionInAABB(position, hBoundsMin, hBoundsMax)) return "housing";
		}

		IEntity apartment = character.GetCurrentApartment();
		if (apartment) {
			vector boundsMin, boundsMax;
			apartment.GetWorldBounds(boundsMin, boundsMax);
			if (IsPositionInAABB(position, boundsMin, boundsMax)) return "apartments";
		}

		return "";
	}

	protected bool IsPositionWithinOwnedBounds(SCR_ChimeraCharacter character, vector position) {
		vector boundsMin, boundsMax;

		if (character.HasHouseBounds() && character.GetHouseBounds(boundsMin, boundsMax)) {
			if (IsPositionInAABB(position, boundsMin, boundsMax)) return true;
		}

		IEntity apartment = character.GetCurrentApartment();
		if (apartment) {
			apartment.GetWorldBounds(boundsMin, boundsMax);
			if (IsPositionInAABB(position, boundsMin, boundsMax)) return true;
		}

		return false;
	}

	protected bool IsPositionInAABB(vector position, vector boundsMin, vector boundsMax) {
		return (position[0] >= boundsMin[0] && position[0] <= boundsMax[0] &&
				position[1] >= boundsMin[1] && position[1] <= boundsMax[1] &&
				position[2] >= boundsMin[2] && position[2] <= boundsMax[2]);
	}

	protected bool ValidateDynamicUpgradeLimit(RL_BaseHousingComponent housingComp, SCR_ChimeraCharacter character) {
		Print("[RL_BuildingCharacter] ValidateDynamicUpgradeLimit housing comp");
		if (!housingComp) return false;

		int currentCount = housingComp.GetCurrentFurnitureCount();
		int maxCount = housingComp.GetMaxFurniture();
		Print("[RL_BuildingCharacter] ValidateDynamicUpgradeLimit Current furniture count: " + currentCount + "/" + maxCount);

		if (housingComp.IsFurnitureAtLimit()) {
			character.Notify(string.Format("Furniture limit reached! (%1/%2)", currentCount, maxCount), "Building");
			return false;
		}

		return true;
	}

	RL_BaseHousingComponent GetHousingCompp(SCR_ChimeraCharacter character, string buildingType) {
		RL_BaseHousingComponent housingComp;
		if(buildingType == "housing") {
			string ownedHouseId = character.GetOwnedHouseId();
			if (ownedHouseId.IsEmpty()) return null;

			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if (!houseManager) return null;

			housingComp = houseManager.GetHouseCompByUniqueId(ownedHouseId);
		} else if(buildingType == "apartments") {
			IEntity apartment = character.GetCurrentApartment();
			if(!apartment) return null;
			housingComp = RL_Comp<RL_BaseHousingComponent>.Find(apartment);
		}
		return housingComp;
	}

	protected void SpawnBuildingOnServer(string buildingType, vector position, vector angles, ResourceName prefabPath, ResourceName gadgetPrefab) {
		Print("SpawnBuildingOnServer");

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted()) return;

		RL_BaseHousingComponent housingComp = GetHousingCompp(character, buildingType);
		bool isDynamicUpgrade = (buildingType == "apartments" || buildingType == "housing");

		if (isDynamicUpgrade && (!housingComp || !ValidateDynamicUpgradeLimit(housingComp, character))) return;

		// Furniture placed during a player-to-player sale would be lost with the seller's (Property/Sale).
		RL_HouseComponent houseComp = RL_HouseComponent.Cast(housingComp);
		if (houseComp && houseComp.IsSalePending()) {
			character.Notify("Your house is in a sale at the title office that hasn't finished.", "Building");
			return;
		}

		Resource prefabResource = Resource.Load(prefabPath);
		if (!prefabResource) return;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return;

		array<IEntity> blueprints = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, gadgetPrefab);
		if (!blueprints || blueprints.IsEmpty() || blueprints.Count() < 1) {
			character.Notify("No blueprint", "Building", 5, RL_NotificationType.ERROR);
			return;
		}

		EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(blueprints[0]);
		if(!pComp) return;
		string persistenceId = pComp.GetPersistentId();

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		Math3D.AnglesToMatrix(angles, transform);
		transform[3] = position;
		spawnParams.Transform = transform;
		spawnParams.TransformMode = ETransformMode.WORLD;

		IEntity spawnedBuilding = RL_Utils.SpawnEntityPrefab(prefabResource, spawnParams);
		if (!spawnedBuilding) return;

		// Houses only: it used to stay standing after the owner logged out or sold. Apartment furniture is a child
		// of the apartment and goes with it.
		if (buildingType == "housing") housingComp.TrackSpawnedDynamicUpgrade(spawnedBuilding);

		// Delete the blueprint
		pComp.SetDeletionSource("place");
		inventoryManager.TryDeleteItem(blueprints[0]);

		// Inherit persistence id from blueprint
		EPF_PersistenceComponent pCompBuilding = RL_Comp<EPF_PersistenceComponent>.Find(spawnedBuilding);
		if(pCompBuilding) pCompBuilding.SetPersistentId(persistenceId);
		//Print("BUILDING SetPersistentId "+persistenceId);

		// For aparements save local pos, this should probably be the same for houses
		vector posToSave = position;
		if(buildingType == "apartments") {
			if(!housingComp) return;
			IEntity eOwner = housingComp.GetOwner();
			if (!eOwner || eOwner.IsDeleted()) return;

			posToSave = eOwner.CoordToLocal(position);
			eOwner.AddChild(spawnedBuilding, -1, EAddChildFlags.NONE);
		}

		if (spawnedBuilding.GetPhysics()) spawnedBuilding.GetPhysics().SetActive(true);

		RL_PickupComponent pickupComponent = RL_Comp<RL_PickupComponent>.Find(spawnedBuilding);
		if (!pickupComponent) return;

		// Save to housing/aparments database
		string ownerUid = character.GetCharacterId();
		pickupComponent.SetOwnerUid(ownerUid);
		if (isDynamicUpgrade) {
			pickupComponent.SetUpgradeUid(persistenceId);
			character.AddDynamicUpgrade(buildingType, persistenceId, prefabPath, posToSave, angles);
		}
	}
}
