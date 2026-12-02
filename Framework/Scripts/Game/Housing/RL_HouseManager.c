class RL_HouseManager
{
	protected static ref RL_HouseManager s_Instance;
	protected ref array<ref RL_HouseData> m_aHouses;
	protected ref map<string, int> m_mUniqueIdToRplId;
	protected static const bool m_bDebugEnabled = true;
	
	protected bool m_bSynced = false;
	protected int m_iSyncFailCount = 0;
	protected ref set<string> m_sLoadedUpgradeHouseIds = new set<string>();
	
	static RL_HouseManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_HouseManager();
		return s_Instance;
	}
	
	void RL_HouseManager()
	{
		m_aHouses = new array<ref RL_HouseData>();
		m_mUniqueIdToRplId = new map<string, int>();
	}
	
	void Initialize()
	{
		if (!Replication.IsServer() || !m_aHouses)
			return;
		
		Print(string.Format("[HOUSES MY DUDE] Registered houses count: %1", m_aHouses.Count()));
		
		if (m_aHouses.Count() > 0)
		{
			Print("[HOUSES MY DUDE] Syncing houses to database");
			RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
			housingHelper.SyncHousesToDatabase(m_aHouses, this, "OnHousesSynced");
		}
		else
		{
			Print("[HOUSES MY DUDE] No houses to sync LOL YOUR SHIT IS BROKEN");
		}
	}
	
	void RegisterHouse(IEntity houseEntity, RL_HouseComponent houseComponent)
	{
		if (!houseEntity || !houseComponent)
			return;
		
		
		string uniqueId = houseComponent.GetHouseId();
		if (uniqueId.IsEmpty())
			return;
		
		if (m_mUniqueIdToRplId.Contains(uniqueId))
			return;

		RplId rplId = EPF_NetworkUtils.GetRplId(houseEntity);
		if (!rplId.IsValid())
		{
			Print("[HOUSES MY DUDE] Invalid RplId "+houseEntity);
			return;
		}
			
		int buyPrice = houseComponent.GetBuyPrice();
		int sellPrice = houseComponent.GetSellPrice();
		string prefab = EPF_Utils.GetPrefabName(houseEntity);
		
		RL_HouseData houseData = new RL_HouseData();
		houseData.SetUniqueId(uniqueId);
		houseData.SetPrefab(prefab);
		houseData.SetBuyPrice(buyPrice);
		houseData.SetSellPrice(sellPrice);
		if(!m_aHouses)
		{
			Print("[HOUSES MY DUDE] m_aHouses null");
			m_aHouses = new array<ref RL_HouseData>();
		}
		m_aHouses.Insert(houseData);
		m_mUniqueIdToRplId.Set(uniqueId, rplId);
	}
	
	array<string> GetRegisteredUniqueIds()
	{
		array<string> uniqueIds = new array<string>();
		foreach (string uniqueId, int rplId : m_mUniqueIdToRplId)
		{
			uniqueIds.Insert(uniqueId);
		}
		return uniqueIds;
	}
	
	RL_HouseComponent GetHouseCompByUniqueId(string uniqueId)
	{
		if(!m_mUniqueIdToRplId) return null;
		int rplId = m_mUniqueIdToRplId.Get(uniqueId);
		if (rplId <= 0)
		{
			Print("----------- GetHouseCompByUniqueId: Invalid RPL ID for uniqueId " + uniqueId);
			return null;
		}
		
		IEntity houseEntity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (!houseEntity)
		{
			Print("----------- GetHouseCompByUniqueId: House entity not found for rplId " + rplId);
			return null;
		}
		RL_HouseComponent houseComp = RL_Comp<RL_HouseComponent>.Find(houseEntity);
		if(!houseComp)
		{
			Print("----------- GetHouseCompByUniqueId: House comp not found for rplId " + rplId);
			return null;
		}
		return houseComp;
	}
	
	bool GetHouseBoundsByUniqueId(string uniqueId, out vector boundsMin, out vector boundsMax)
	{
		int rplId = m_mUniqueIdToRplId.Get(uniqueId);
		if (rplId <= 0)
			return false;
		
		IEntity houseEntity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (!houseEntity)
			return false;
		
		RL_HouseComponent comp = RL_Comp<RL_HouseComponent>.Find(houseEntity);
		if (comp)
			return comp.GetHouseBounds(boundsMin, boundsMax);

		return false;
	}
	
	void OnHousesSynced(bool success, string results)
	{
		Print("-------- [RL_HouseManager] OnHousesSynced Result --- "+success);
		if (!success)
		{
			m_iSyncFailCount++;
			PrintFormat("-------- [RL_HouseManager] OnHousesSynced Fail Count %1, trying again", m_iSyncFailCount);
			GetGame().GetCallqueue().CallLater(Initialize, 5000, false);
			return;
		}
		
		RL_HouseSyncResponse response = new RL_HouseSyncResponse();
		response.ExpandFromRAW(results);
		
		if (!response || !response.GetSuccess())
			return;
		
		array<ref RL_OwnedHouseData> ownedHouses = response.GetOwnedHouses();
		if (!ownedHouses)
			return;

		if(m_bSynced)
			return;

		m_bSynced=true;
		m_aHouses = null;
		PrintFormat("-------- [RL_HouseManager] OnHousesSynced starting for loop, Count %1", ownedHouses.Count());
		foreach (RL_OwnedHouseData ownedHouse : ownedHouses)
		{
			if (!ownedHouse)
				continue;
			
			string uniqueId = ownedHouse.GetUniqueId();
			int ownerCid = ownedHouse.GetOwnerCid();
			
			if (uniqueId.IsEmpty() || ownerCid <= 0)
				continue;
				
			RL_HouseComponent houseComponent = GetHouseCompByUniqueId(uniqueId);
			if (houseComponent)
			{
				//Print("[RL_HouseManager] OnHousesSynced foreach loop, owner "+ownerCid);
				houseComponent.SetOwnerCid(ownerCid);
			}
		}
		
		// Set unowned houses to -1
		array<string> ownedHouseIds = new array<string>();
		foreach (RL_OwnedHouseData ownedHouse : ownedHouses)
		{
			if (ownedHouse)
				ownedHouseIds.Insert(ownedHouse.GetUniqueId());
		}
		
		foreach (string uniqueId, int rplId : m_mUniqueIdToRplId)
		{
			if (!ownedHouseIds.Contains(uniqueId))
			{
				RL_HouseComponent houseComponent = GetHouseCompByUniqueId(uniqueId);
				if (houseComponent)
				{
					Print("Set house owner CID to -1, house "+uniqueId);
					houseComponent.SetOwnerCid(-1);
				}
			}
		}
	}
	
	void GetAndSpawnUpgrades(string houseId)
	{
		if (m_sLoadedUpgradeHouseIds.Contains(houseId))
			return;
		
		m_sLoadedUpgradeHouseIds.Insert(houseId);
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		housingHelper.GetUpgrades(houseId, this, "OnUpgradesLoaded");
	}
	
	void ClearLoadedUpgradeHouseId(string houseId)
	{
		m_sLoadedUpgradeHouseIds.RemoveItem(houseId);
	}
	
	void OnUpgradesLoaded(bool success, string results)
	{
		//Print("[RL_HouseManager] OnUpgradesLoaded Result --- "+success);
		if (!success)
		{
			Print("[RL_HouseManager] OnUpgradesLoaded failed, returning early");
			return;
		}
		
		RL_HouseUpgradesResponse response = new RL_HouseUpgradesResponse();
		response.ExpandFromRAW(results);
		
		if (!response || !response.GetSuccess())
		{
			Print("[RL_HouseManager] OnUpgradesLoaded response success is false");
			return;
		}
		
		string uniqueId = response.GetUniqueId();
		int ownerCid = response.GetOwnerCid();
		
		//PrintFormat("[RL_HouseManager] OnUpgradesLoaded uniqueId=%1, ownerCid=%2", uniqueId, ownerCid);
		
		if (uniqueId.IsEmpty() || ownerCid <= 0)
		{
			Print("[RL_HouseManager] OnUpgradesLoaded uniqueId is empty or ownerCid is invalid");
			return;
		}
		
		RL_HouseComponent houseComponent = GetHouseCompByUniqueId(uniqueId);
		if (!houseComponent)
		{
			Print("[RL_HouseManager] OnUpgradesLoaded house component not found for uniqueId: " + uniqueId);
			return;
		}
		
		//Print("[RL_HouseManager] OnUpgradesLoaded processing upgrades");
		array<ref RL_BaseUpgradeJsonData> upgradesJson = response.GetUpgrades();
		if (upgradesJson && upgradesJson.Count() > 0)
		{
			//PrintFormat("[RL_HouseManager] OnUpgradesLoaded found %1 upgrades", upgradesJson.Count());
			array<ref RL_BaseUpgradeData> upgrades = new array<ref RL_BaseUpgradeData>();
			
			foreach (RL_BaseUpgradeJsonData upgradeJson : upgradesJson)
			{
				if (!upgradeJson)
				{
					Print("[RL_HouseManager] OnUpgradesLoaded skipping null upgrade");
					continue;
				}
				
				RL_BaseUpgradeData upgrade = new RL_BaseUpgradeData();
				upgrade.SetData(
					upgradeJson.GetUpgradeType(),
					upgradeJson.GetUpgradeName(),
					upgradeJson.GetResourceNamePrefab(),
					upgradeJson.GetPurchasedAt()
				);
				
				upgrades.Insert(upgrade);
			}
			
			//Print("[RL_HouseManager] OnUpgradesLoaded setting upgrades on house component");
			houseComponent.SetUpgrades(upgrades);
			//Print("[RL_HouseManager] OnUpgradesLoaded spawning upgrades");
			houseComponent.SpawnUpgrades();
		}
		else
		{
			Print("[RL_HouseManager] OnUpgradesLoaded no upgrades found");
		}
		
		//Print("[RL_HouseManager] OnUpgradesLoaded processing dynamic upgrades");
		array<ref RL_DynamicUpgradeJsonData> dynamicUpgradesJson = response.GetDynamicUpgrades();
		if(dynamicUpgradesJson)
		{
			//PrintFormat("[RL_HouseManager] OnUpgradesLoaded found %1 dynamic upgrades", dynamicUpgradesJson.Count());
			houseComponent.SetDynamicUpgrades(dynamicUpgradesJson);
			//Print("[RL_HouseManager] OnUpgradesLoaded spawning dynamic upgrades");
			houseComponent.SpawnDynamicUpgrades();
		}
		else
		{
			Print("[RL_HouseManager] OnUpgradesLoaded no dynamic upgrades found");
		}
		
		Print("[RL_HouseManager] OnUpgradesLoaded completed successfully ownerCid=" + ownerCid);
	}

}