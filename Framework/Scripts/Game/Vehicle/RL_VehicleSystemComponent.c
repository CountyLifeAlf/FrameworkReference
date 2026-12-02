class RL_VehicleSystemComponentClass : ScriptComponentClass {
	[Attribute(category: "Spawn Settings", defvalue: "0", desc: "If true, disables collision checking when spawning vehicles")]
	bool m_bDisableCollisionCheck;

	[Attribute(category: "Spawn Settings", defvalue: "0", desc: "If true, spawns vehicle at nearest road instead of spawn positions")]
	bool m_bSpawnAtNearestRoad;

	[Attribute(category: "Spawn Settings", defvalue: "0", desc: "If true, uses house specific spawning logic")]
	bool m_bIsHouse;

	[Attribute(category: "Access", defvalue: "0", desc: "Police only garage")]
	bool m_bPoliceOnly;

	[Attribute(category: "Access", defvalue: "0", desc: "EMS only garage")]
	bool m_bEMSOnly;

	[Attribute(category: "Access", defvalue: "", desc: "Only specific faction garage")]
	string m_sRequiredFaction;
}

class RL_VehicleSystemComponent: ScriptComponent {
	[Attribute(category: "Spawn Positions")]
	protected ref PointInfo m_SpawnPosition;

	[Attribute(category: "Spawn Positions", desc: "PointInfo Locations")]
	protected ref array<ref PointInfo> m_AdditionalSpawnPositions;

	[Attribute(category: "Blocked Prefabs", desc: "List of prefab names that cannot be spawned at this location")]
	protected ref array<string> m_BlockedPrefabs;

	// Read from each vehicle prefab's RL_VehicleManagerComponent (RL_VehicleClassification). Both empty = everything.
	[Attribute(category: "Allowed Vehicles", desc: "Vehicle types this garage brings out (car, helicopter, boat, plane). Empty = every type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_EVehicleType))]
	protected ref array<RL_EVehicleType> m_aAcceptedVehicleTypes;

	[Attribute(category: "Allowed Vehicles", desc: "Vehicle categories this garage brings out (car, truck, commercial, oversize, admin). Empty = every category", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_EVehicleCategory))]
	protected ref array<RL_EVehicleCategory> m_aAcceptedVehicleCategories;

	protected PointInfo m_SpawnPosFound;
	protected RL_GarageUI m_garageMenu;


	bool GetDisableCollisionCheck()
	{
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (componentData)
			return componentData.m_bDisableCollisionCheck;
		return false;
	}

	bool GetSpawnAtNearestRoad()
	{
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (componentData)
			return componentData.m_bSpawnAtNearestRoad;
		return false;
	}

	bool GetIsHouse()
	{
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (componentData)
			return componentData.m_bIsHouse;
		return false;
	}

	bool GetPoliceOnly()
	{
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (componentData)
			return componentData.m_bPoliceOnly;
		return false;
	}

	bool GetEMSOnly()
	{
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (componentData)
			return componentData.m_bEMSOnly;
		return false;
	}

	bool CheckFactionOnly(SCR_ChimeraCharacter character) {
		if (!GetOwner()) return false;
		RL_VehicleSystemComponentClass componentData = RL_VehicleSystemComponentClass.Cast(GetComponentData(GetOwner()));
		if (!componentData) return false;
		return componentData.m_sRequiredFaction == "" || componentData.m_sRequiredFaction == character.GetCurrentFaction();
	}

	EntitySpawnParams GetVehicleSpawnTransform(PointInfo m_SpawnPos)
	{
		EntitySpawnParams params = EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		IEntity owner = GetOwner();
		if (!m_SpawnPos || !owner || owner.IsDeleted()) return params;
		m_SpawnPos.Init(owner);
		m_SpawnPos.GetModelTransform(params.Transform);
		params.Transform[0] = owner.VectorToParent(params.Transform[0]);
		params.Transform[1] = owner.VectorToParent(params.Transform[1]);
		params.Transform[2] = owner.VectorToParent(params.Transform[2]);
		params.Transform[3] = owner.CoordToParent(params.Transform[3]);

		return params;
	}

	EntitySpawnParams GetRoadSpawnTransform(vector position, float yawAngle)
	{
		EntitySpawnParams params = EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector angles = Vector(0, yawAngle, 0);
		Math3D.AnglesToMatrix(angles, params.Transform);


		params.Transform[3] = position;
		params.Transform[3][1] = GetGame().GetWorld().GetSurfaceY(position[0], position[2]);
		
		return params;
	}

	EntitySpawnParams GetHouseSpawnTransform(float forwardOffset)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return null;

		IEntity parent = owner.GetParent();
		if (!parent)
			return null;
		
		// Find vehicle spawn point from house upgrades
		RL_HouseUpgradeSpawnPoint spawnPoint = RL_BaseUpgradeHelper.FindSpawnPointByType(parent, HouseUpgrades.VEHICLE_SPAWN);
		if (!spawnPoint)
			return null;
		
		PointInfo pointInfo = spawnPoint.GetSpawnPoint();
		if (!pointInfo)
			return null;
		
		pointInfo.Init(parent);
		
		// Get spawn point local transform
		vector localMat[4];
		pointInfo.GetModelTransform(localMat);
		
		// Get house world transform
		vector houseMat[4];
		parent.GetTransform(houseMat);
		
		// Combine transforms: apply house rotation to spawn point
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixMultiply4(houseMat, localMat, spawnParams.Transform);
		
		// Get forward direction from final transform
		vector angles = Math3D.MatrixToAngles(spawnParams.Transform);
		vector forwardVec = angles.AnglesToVector();
		
		// Apply forward offset
		spawnParams.Transform[3] = spawnParams.Transform[3] + forwardVec * forwardOffset;

		return spawnParams;
	}

	bool FindNearestRoadSpawn(string prefabName, out EntitySpawnParams spawnParams)
	{
		ChimeraAIWorld aiWorld = ChimeraAIWorld.Cast(GetGame().GetAIWorld());
		if (!aiWorld)
		{
			Print("[RL_VehicleSystemComponent] No AI World found for road network");
			return false;
		}

		RoadNetworkManager roadNetworkManager = aiWorld.GetRoadNetworkManager();
		if (!roadNetworkManager)
		{
			Print("[RL_VehicleSystemComponent] No Road Network Manager found");
			return false;
		}

		IEntity eOwner = GetOwner();

		if (!eOwner || eOwner.IsDeleted()) return false;

		vector ownerPosition = eOwner.GetOrigin();
		BaseRoad foundRoad;
		float distance;
		
		int result = roadNetworkManager.GetClosestRoad(ownerPosition, foundRoad, distance);
		if (result == 0 || !foundRoad)
		{
			Print("[RL_VehicleSystemComponent] No road found near position");
			return false;
		}

		vector roadPosition;
		if (!roadNetworkManager.GetReachableWaypointInRoad(ownerPosition, ownerPosition, 100.0, roadPosition))
		{
			Print("[RL_VehicleSystemComponent] No reachable waypoint found on road");
			return false;
		}

		array<float> rotations = {0, 45, 90, 135, 180, 225, 270, 315};
		
		foreach (float rotation : rotations)
		{
			//Print("[RL_VehicleSystemComponent] FindNearestRoadSpawn foreach");
			EntitySpawnParams params = GetRoadSpawnTransform(roadPosition, rotation);
			
			if (RL_ShopUtils.ValidateSpawnLocation(prefabName, params))
			{
				spawnParams = params;
				return true;
			}
		}

		Print("[RL_VehicleSystemComponent] No clear spawn position found on road after trying all rotations");
		return false;
	}

	bool FindHouseSpawn(string prefabName, out EntitySpawnParams spawnParams)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			return FindNearestRoadSpawn(prefabName, spawnParams);
		}
		array<float> forwardOffsets = {0, 3.0, 6.0, 9.0, 12.0, 16.0, 20.0};

		foreach (float offset : forwardOffsets)
		{
			//Print("[RL_VehicleSystemComponent] FindHouseSpawn foreach");
			EntitySpawnParams params = GetHouseSpawnTransform(offset);
			
			if (!params)
			{
				Print("[RL_VehicleSystemComponent] No house spawn point found");
				break;
			}
			
			if (RL_ShopUtils.ValidateSpawnLocation(prefabName, params))
			{
				spawnParams = params;
				return true;
			}
		}
		
		Print("[RL_VehicleSystemComponent] No clear house spawn position found, trying nearest road");
		
		return FindNearestRoadSpawn(prefabName, spawnParams);
	}
	
	protected int m_iCurrentSpawnIndex = 0;
	
	//! Gets a free spawn location with valid spawn parameters, or null if none available
	EntitySpawnParams GetFreeSpawn(string prefabName)
	{
		EntitySpawnParams spawnParams;
		
		// No collision check mode - use first spawn position
		if (GetDisableCollisionCheck())
		{
			return GetVehicleSpawnTransform(m_SpawnPosition);
		}
		
		// Road spawn mode - only works server-side due to RoadNetworkManager
		if (GetSpawnAtNearestRoad())
		{
			if (!Replication.IsServer())
				return null; // Signal client to let server handle it
				
			Print("FindNearestRoadSpawn");
			if (FindNearestRoadSpawn(prefabName, spawnParams))
				return spawnParams;
			return null;
		}
		
		// House spawn mode
		if (GetIsHouse())
		{
			Print("FindHouseSpawn");
			if (FindHouseSpawn(prefabName, spawnParams))
				return spawnParams;
			return null;
		}
		
		// Normal spawn mode - check all spawn positions with round-robin
		if (!m_AdditionalSpawnPositions.Contains(m_SpawnPosition))
			m_AdditionalSpawnPositions.InsertAt(m_SpawnPosition, 0);
		
		int spawnCount = m_AdditionalSpawnPositions.Count();
		
		// Try all positions starting from current index
		for (int i = 0; i < spawnCount; i++)
		{
			int index = (m_iCurrentSpawnIndex + i) % spawnCount;
			spawnParams = GetVehicleSpawnTransform(m_AdditionalSpawnPositions[index]);
			if (RL_ShopUtils.ValidateSpawnLocation(prefabName, spawnParams))
			{
				m_iCurrentSpawnIndex = (index + 1) % spawnCount;
				return spawnParams;
			}
		}
		
		// No valid spawn found
		return null;
	}
	bool IsPrefabSpawnBlocked(string prefabName)
	{
		if(!prefabName || prefabName.IsEmpty())
			return true;

		if (m_BlockedPrefabs && m_BlockedPrefabs.Contains(prefabName))
			return true;

		if (!AcceptsVehicleType(prefabName) || !AcceptsVehicleCategory(prefabName))
			return true;

		return false;
	}

	//! True when this garage brings out the prefab's vehicle type (read from the prefab, nothing spawned).
	bool AcceptsVehicleType(string prefabName)
	{
		if (!m_aAcceptedVehicleTypes || m_aAcceptedVehicleTypes.IsEmpty())
			return true;
		return m_aAcceptedVehicleTypes.Contains(RL_VehicleClassification.GetType(prefabName));
	}

	//! True when this garage brings out the prefab's vehicle category (read from the prefab, nothing spawned).
	bool AcceptsVehicleCategory(string prefabName)
	{
		if (!m_aAcceptedVehicleCategories || m_aAcceptedVehicleCategories.IsEmpty())
			return true;
		return m_aAcceptedVehicleCategories.Contains(RL_VehicleClassification.GetCategory(prefabName));
	}
	IEntity Spawn(string prefabName, int garageId, string characterId, string characterName, int vehiclePrice = 0, vector spawnTransform[4] = {}, string licensePlate = "", RL_ELicensePlateType plateType = RL_ELicensePlateType.CIV)
	{
		if (!Replication.IsServer()) return null;

		Print("[VehicleSystemComponent] Spawn prefabName=" + prefabName + " characterId=" + characterId + " plateType=" + plateType);
		
		EntitySpawnParams params = EntitySpawnParams();
		if (!spawnTransform || spawnTransform[3] == vector.Zero)
		{
			params = GetFreeSpawn(prefabName);
			if (!params)
			{
				Print("GetFreeSpawn Failed, returning null.");
				return null;
			}
		} else {
			params.TransformMode = ETransformMode.WORLD;
			params.Transform = spawnTransform;
		}
		
		if (IsPrefabSpawnBlocked(prefabName))
		{ 
			SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
			if (character)
				character.Notify("You cannot spawn that vehicle here.", "GARAGE", 5, RL_NotificationType.ERROR);
			return null;
		}
		
		Print("[RL_VEH_DEBUG] PRE Resource.Load prefab=" + prefabName + " charId=" + characterId + " garageId=" + garageId);
		Resource spawnPrefab = Resource.Load(prefabName);
		if(!spawnPrefab || !spawnPrefab.IsValid())
		{
			Print("[RL_VehicleSystemComponent] Failed to Spawn A " + prefabName);
			return null;
		}

		Print("[RL_VEH_DEBUG] PRE SpawnEntityPrefab prefab=" + prefabName + " charId=" + characterId);
		IEntity entity = RL_Utils.SpawnEntityPrefab(spawnPrefab, params);
		if(!entity)
		{
			Print("[RL_VehicleSystemComponent] Failed to Spawn B " + prefabName);
			return null;
		}
		Print("[RL_VEH_DEBUG] POST SpawnEntityPrefab prefab=" + prefabName);
		
		RplId vehicleRplId = EPF_NetworkUtils.GetRplId(entity);
		if (!vehicleRplId.IsValid())
		{
			Print("[RL_VehicleSystemComponent] Spawned entity has no RplComponent, deleting: prefab=" + prefabName + " characterId=" + characterId);
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			return null;
		}
		
		RL_VehicleManagerComponent vehicleManagerComponent = RL_VehicleManagerComponent.Cast(entity.FindComponent(RL_VehicleManagerComponent));
		if (!vehicleManagerComponent)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			return null;
		}
		
		if (characterId)
		{
			vehicleManagerComponent.SetProps(garageId, characterId, characterName, vehiclePrice);
		}

		// Reforger 1.9.0.37 spawns vehicles with their physics asleep, so they hang at the spawn point's
		// height (garage points sit ~1 m up). Wake the body and nudge it down, as SCR_CatalogEntitySpawnerComponent does.
		Physics physics = entity.GetPhysics();
		if (physics)
		{
			physics.SetActive(ActiveState.ACTIVE);
			physics.SetVelocity("0 -0.1 0");
		}
		// The registered (DMV) plate goes on the vehicle's plate slots; vehicles without one get nothing.
		RL_LicensePlateUtils.ApplySpawnPlates_S(entity, licensePlate, garageId, characterId, characterName, prefabName, plateType);

		SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(entity);
		if (garbageSystem && garbageSystem.GetLifetime(entity) == -1) garbageSystem.Insert(entity, 3600, true);
		Print("[RL_VEH_DEBUG] Spawn complete prefab=" + prefabName + " garageId=" + garageId);

		return entity;
	}
}
