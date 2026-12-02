[EntityEditorProps(category: "GameScripted/Housing", description: "Housing component for buyable properties")]
class RL_BaseHousingComponentClass : ScriptComponentClass {
	[Attribute(category: "Price", "50000", "Buy price")]
	int m_iBuyPrice;

	[Attribute(category: "Price", "35000", "Sell price")]
	int m_iSellPrice;

	[Attribute(category: "Furniture", "6", "Maximum number of furniture items that can be placed")]
	int m_iMaxFurniture;

	[Attribute(category: "Upgrade Spawn Points", desc: "Upgrade spawn point locations")]
	ref array<ref RL_HouseUpgradeSpawnPoint> m_UpgradeSpawnPoints;
}

class RL_BaseHousingComponent : ScriptComponent {
	[RplProp(onRplName: "OnOwnerCidChanged")]
	protected int m_iOwnerCid = -1;

	[RplProp()]
	protected ref array<int> m_aOwnedUpgradeTypes;

	protected ref array<int> m_aSpawnedUpgradeRplIds = {};
	protected ref array<ref RL_DynamicUpgradeData> m_aDynamicUpgrades;
	protected ref array<ref RL_BaseUpgradeData> m_aUpgrades;

	protected vector m_vHouseBoundsMin;
	protected vector m_vHouseBoundsMax;

	protected ref array<int> m_aSpawnedDynamicUpgradeRplIds = {};

	void SetOwnerCid(int ownerCid, bool lockHouse = true) {
		m_iOwnerCid = ownerCid;
		Replication.BumpMe();
	}

	int GetOwnerCid() { return m_iOwnerCid; }

	bool IsOwned() { return m_iOwnerCid != -1; }

	int GetMaxFurniture() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return 2;
		RL_BaseHousingComponentClass componentData = RL_BaseHousingComponentClass.Cast(GetComponentData(eOwner));
		if (componentData) return componentData.m_iMaxFurniture;
		return 2;
	}

	array<ref RL_HouseUpgradeSpawnPoint> GetUpgradeSpawnPoints() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_BaseHousingComponentClass componentData = RL_BaseHousingComponentClass.Cast(GetComponentData(eOwner));
		if (componentData) return componentData.m_UpgradeSpawnPoints;
		return null;
	}

	void SetDynamicUpgrades(array<ref RL_DynamicUpgradeJsonData> dynamicUpgradesJson) {
		int upgradeCount = 0;
		if (dynamicUpgradesJson) upgradeCount = dynamicUpgradesJson.Count();

		if (dynamicUpgradesJson && dynamicUpgradesJson.Count() > 0) {
			array<ref RL_DynamicUpgradeData> dynamicUpgrades = new array<ref RL_DynamicUpgradeData>();

			foreach (RL_DynamicUpgradeJsonData dynamicUpgradeJson : dynamicUpgradesJson) {
				//Print("[RL_HouseManager] OnHousesSynced foreach loop 3");
				if (!dynamicUpgradeJson) continue;

				RL_DynamicUpgradeData dynamicUpgrade = new RL_DynamicUpgradeData();
				dynamicUpgrade.SetData(dynamicUpgradeJson.GetUpgradeUid(), dynamicUpgradeJson.GetPrefabPath(), dynamicUpgradeJson.GetPosition(), dynamicUpgradeJson.GetRotation(), dynamicUpgradeJson.GetPlacedAt());
				dynamicUpgrades.Insert(dynamicUpgrade);
			}
			m_aDynamicUpgrades = dynamicUpgrades;
		}
	}
	
	array<ref RL_DynamicUpgradeData> GetDynamicUpgrades() { return m_aDynamicUpgrades; }

	void AddDynamicUpgrade(RL_DynamicUpgradeData dynamicUpgrade) {
		if (!dynamicUpgrade) return;

		if (!m_aDynamicUpgrades) m_aDynamicUpgrades = new array<ref RL_DynamicUpgradeData>();

		m_aDynamicUpgrades.Insert(dynamicUpgrade);
	}

	bool RemoveDynamicUpgrade(string upgradeUid) {
		if (!m_aDynamicUpgrades || upgradeUid.IsEmpty()) return false;

		for (int i = m_aDynamicUpgrades.Count() - 1; i >= 0; i--) {
			//Print("[RL_BaseHousingComponent] RemoveDynamicUpgrade for");
			RL_DynamicUpgradeData upgrade = m_aDynamicUpgrades[i];
			if (upgrade && upgrade.GetUpgradeUid() == upgradeUid && m_aDynamicUpgrades.IsIndexValid(i)) {
				m_aDynamicUpgrades.Remove(i);
				return true;
			}
		}

		return false;
	}

	int GetCurrentFurnitureCount() {
		if (!m_aDynamicUpgrades) return 0;
		return m_aDynamicUpgrades.Count();
	}

	bool IsFurnitureAtLimit() { return GetCurrentFurnitureCount() >= GetMaxFurniture(); }

	void SpawnUpgrades() {
		ClearUpgrades();
		array<ref RL_HouseUpgradeSpawnPoint> spawnPoints = GetUpgradeSpawnPoints();
		array<IEntity> tempSpawnedUpgrades = {};
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_BaseUpgradeHelper.SpawnUpgrades(eOwner, m_aUpgrades, spawnPoints, tempSpawnedUpgrades);

		// Convert spawned entities to RPL IDs
		m_aSpawnedUpgradeRplIds.Clear();
		foreach (IEntity entity : tempSpawnedUpgrades) {
			if (entity) {
				RplId rplId = EPF_NetworkUtils.GetRplId(entity);
				if (rplId.IsValid()) m_aSpawnedUpgradeRplIds.Insert(rplId);
			}
		}
	}

	bool HasUpgradeType(HouseUpgrades upgradeType) { return RL_BaseUpgradeHelper.HasUpgradeType(m_aOwnedUpgradeTypes, upgradeType); }

	array<int> GetOwnedUpgradeTypes() { return m_aOwnedUpgradeTypes; }

	array<ref RL_BaseUpgradeData> GetUpgrades() { return m_aUpgrades; }

	bool IsWithinBounds(IEntity entity) {
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		vector entityPos = owner.GetOrigin();

		return (entityPos[0] >= m_vHouseBoundsMin[0] && entityPos[0] <= m_vHouseBoundsMax[0] &&
				entityPos[1] >= m_vHouseBoundsMin[1] && entityPos[1] <= m_vHouseBoundsMax[1] &&
				entityPos[2] >= m_vHouseBoundsMin[2] && entityPos[2] <= m_vHouseBoundsMax[2]);
	}

	void AddUpgrade(RL_BaseUpgradeData upgrade) {
		if (!upgrade) {
			Print("AddUpgrade called with null upgrade!", LogLevel.ERROR);
			return;
		}

		if (!m_aUpgrades) m_aUpgrades = new array<ref RL_BaseUpgradeData>();

		m_aUpgrades.Insert(upgrade);
		RL_BaseUpgradeHelper.UpdateOwnedUpgradeTypes(m_aUpgrades, m_aOwnedUpgradeTypes);

		if (Replication.IsServer()) SpawnSingleUpgrade(upgrade);
		Replication.BumpMe();
	}

	void SpawnSingleUpgrade(RL_BaseUpgradeData upgrade) {
		if (!upgrade) return;

		array<ref RL_HouseUpgradeSpawnPoint> spawnPoints = GetUpgradeSpawnPoints();
		if (!spawnPoints) return;

		RL_HouseUpgradeSpawnPoint spawnPoint = RL_BaseUpgradeHelper.FindSpawnPointByUpgradeType(spawnPoints, upgrade.m_iUpgradeType);
		if (!spawnPoint) return;

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		array<IEntity> tempSpawned = {};
		if (upgrade.m_iUpgradeType == HouseUpgrades.STORAGE_APARTMENT) {
			RL_BaseUpgradeHelper.SpawnStorageUpgradeStorage(eOwner, upgrade, spawnPoint, tempSpawned, "apartment");
		} else if (upgrade.m_iUpgradeType == HouseUpgrades.STORAGE) {
			RL_BaseUpgradeHelper.SpawnStorageUpgradeStorage(eOwner, upgrade, spawnPoint, tempSpawned, "house");
		} else {
			RL_BaseUpgradeHelper.SpawnUpgradeAtPoint(eOwner, upgrade, spawnPoint, tempSpawned);
			foreach (IEntity entity : tempSpawned) {
				if (entity) {
					RplId rplId = EPF_NetworkUtils.GetRplId(entity);
					if (rplId.IsValid()) m_aSpawnedUpgradeRplIds.Insert(rplId);
				}
			}
		}
	}

	void ClearUpgrades() {
		if(!m_aSpawnedUpgradeRplIds) m_aSpawnedUpgradeRplIds = {};

		foreach (int rplId : m_aSpawnedUpgradeRplIds) {
			IEntity spawnedUpgrade = EPF_NetworkUtils.FindEntityByRplId(rplId);
			if (spawnedUpgrade) SCR_EntityHelper.DeleteEntityAndChildren(spawnedUpgrade);
		}
		m_aSpawnedUpgradeRplIds.Clear();
	}

	void ClearDynamicUpgrades() {
		if(!m_aSpawnedDynamicUpgradeRplIds) m_aSpawnedDynamicUpgradeRplIds = {};

		foreach (int rplId : m_aSpawnedDynamicUpgradeRplIds) {
			IEntity spawnedUpgrade = EPF_NetworkUtils.FindEntityByRplId(rplId);
			if (spawnedUpgrade) SCR_EntityHelper.DeleteEntityAndChildren(spawnedUpgrade);
		}
		m_aSpawnedDynamicUpgradeRplIds.Clear();
	}

	//! Server: furniture placed during the owner's session goes on the despawn list with the furniture loaded at
	//! login, so ClearDynamicUpgrades removes it too when the owner logs out or the house is sold. The list is
	//! emptied there; the owner's next login spawns it again from the database.
	void TrackSpawnedDynamicUpgrade(IEntity entity) {
		if (!Replication.IsServer() || !entity) return;
		RplId rplId = EPF_NetworkUtils.GetRplId(entity);
		if (!rplId.IsValid()) return;
		if (!m_aSpawnedDynamicUpgradeRplIds) m_aSpawnedDynamicUpgradeRplIds = {};
		m_aSpawnedDynamicUpgradeRplIds.Insert(rplId);
	}

	void SpawnDynamicUpgrades(bool spawnAsChild = false) {
		if (!Replication.IsServer()) return;
		if(!m_aDynamicUpgrades) return;
		Print("SpawnDynamicUpgrades count=" + m_aDynamicUpgrades.Count());
		ClearDynamicUpgrades();

		IEntity houseEntity = GetOwner();
		if (!houseEntity || houseEntity.IsDeleted()) return;
		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();

		foreach (RL_DynamicUpgradeData dynamicUpgrade : m_aDynamicUpgrades) {
			if (!houseEntity || houseEntity.IsDeleted()) return;
			if (!dynamicUpgrade) continue;

			string prefabPath = dynamicUpgrade.GetPrefabPath();
			vector position = dynamicUpgrade.GetPosition();
			vector rotation = dynamicUpgrade.GetRotation();
			string upgradeUid = dynamicUpgrade.GetUpgradeUid();

			IEntity spawnedUpgrade;
			if (persistenceManager && upgradeUid && upgradeUid.Length() == 36) {
				spawnedUpgrade = persistenceManager.FindEntityByPersistentId(upgradeUid);
				if (spawnedUpgrade) Print("[SpawnDynamicUpgrades] Reusing persisted entity for upgrade " + upgradeUid);
			}

			if(spawnAsChild) position = houseEntity.CoordToParent(position);

			vector transform[4];
			Math3D.MatrixIdentity4(transform);
			Math3D.AnglesToMatrix(rotation, transform);
			transform[3] = position;

			if (!spawnedUpgrade) {
				Resource prefabResource = Resource.Load(prefabPath);
				if (!prefabResource) continue;

				EntitySpawnParams spawnParams = new EntitySpawnParams();
				spawnParams.Transform = transform;
				spawnParams.TransformMode = ETransformMode.WORLD;

				spawnedUpgrade = RL_Utils.SpawnEntityPrefab(prefabResource, spawnParams);
				if (!spawnedUpgrade) {
					Print("[RL_HouseManager] SpawnDynamicUpgrades failed spawn on prefab " + dynamicUpgrade.GetPrefabPath());
					continue;
				}

				EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(spawnedUpgrade);
				if(pComp && upgradeUid && upgradeUid.Length() == 36) pComp.SetPersistentId(upgradeUid);
			} else {
				spawnedUpgrade.SetTransform(transform);
			}

			RplId rplId = EPF_NetworkUtils.GetRplId(spawnedUpgrade);
			if (rplId.IsValid()) m_aSpawnedDynamicUpgradeRplIds.Insert(rplId);

			if(spawnAsChild) houseEntity.AddChild(spawnedUpgrade, -1, EAddChildFlags.NONE);
			if (spawnedUpgrade.GetPhysics()) spawnedUpgrade.GetPhysics().SetActive(true);
			RL_PickupComponent pickupComponent = RL_Comp<RL_PickupComponent>.Find(spawnedUpgrade);
			if (pickupComponent) {
				pickupComponent.SetUpgradeUid(upgradeUid);
				pickupComponent.SetOwnerUid(GetOwnerCid().ToString());
			}
		}
	}

	protected void OnOwnerCidChanged() { }
}
