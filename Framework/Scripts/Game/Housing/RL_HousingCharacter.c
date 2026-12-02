modded class SCR_ChimeraCharacter {
	protected static const string HOUSE_UPGRADES_CONFIG = "{FC59C9F758E37569}Configs/Housing/HouseUpgradesList.conf";
	protected static const float HOUSE_BOUNDS_RETRY_MS = 2000;
	protected static const float HOUSE_BOUNDS_RETRY_RANGE_SQ = 10000;
	protected string m_pendingHouseId;

	//! Client, per character (dies with the entity): when placement last looked the owned house up again
	protected WorldTimestamp m_HouseBoundsLastRetry;

	void BuyHouse(string uniqueId) {
		m_pendingHouseId = uniqueId;
		CheckHouseOwnership(this, "OnOwnershipCheckForPurchase");
	}

	void OnOwnershipCheckForPurchase(bool success, string results) {
		if (!success) {
			Notify("Unable to verify house ownership. Purchase cancelled.", "HOUSING");
			m_pendingHouseId = "";
			return;
		}

		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(results)) return;

		bool ownsHouse = false;
		loadContext.ReadValue("ownsHouse", ownsHouse);

		if (!RL_Utils.IsDevServer() && ownsHouse) {
			Notify("You already own a house. You can only own one house at a time.", "HOUSING");
			m_pendingHouseId = "";
			return;
		}

		Rpc(RpcAsk_BuyHouse, m_pendingHouseId);
		m_pendingHouseId = "";
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BuyHouse(string uniqueId) {
		RL_Utils.LogRpcAsk("RpcAsk_BuyHouse", this);
		if (IsDeleted()) return;
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = GetCharacterId().ToInt();
		housingHelper.BuyHouse(cid, uniqueId, this, "BuyHouseCallback");
	}

	void BuyHouseCallback(bool success, string results) {
		if (IsDeleted()) return;
		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(results)) return;
		string uniqueId, currentOwnerCid;
		bool jsonSuccess = false;
		loadContext.ReadValue("uniqueId", uniqueId);
		loadContext.ReadValue("currentOwnerCid", currentOwnerCid);
		loadContext.ReadValue("success", jsonSuccess);

		if(success && uniqueId && jsonSuccess) {
			int characterId;

			// Check if house already owned by someone else
			Print("[BuyHouseCallback] SENT CURRENT OWNER CID "+currentOwnerCid);
			if(currentOwnerCid && currentOwnerCid != "") {
				characterId = currentOwnerCid.ToInt();
				success = false;
			} else {
				characterId = GetCharacterId().ToInt();
			}

			Print("[BuyHouseCallback] Setting house owner to "+characterId);
			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if (houseManager) {
				RL_HouseComponent houseComponent = houseManager.GetHouseCompByUniqueId(uniqueId);
				if (houseComponent && houseComponent.GetOwner()) {
					houseComponent.SetOwnerCid(characterId, success);
					
					IEntity houseEntity = houseComponent.GetOwner();
					if (houseEntity && !houseEntity.IsDeleted()) {
						vector boundsMin, boundsMax;
						if (houseComponent.GetHouseBounds(boundsMin, boundsMax)) {
							//ClearHouseBounds();
							//ClearOwnedHouseId();
							SetHouseBounds(boundsMin, boundsMax);
							SetOwnedHouseId(uniqueId);
							if(success) Rpc(RpcDo_CreateSingleHouseMarker, houseEntity.GetOrigin(), uniqueId, boundsMin, boundsMax);
						}
					}
				}
			}
		}

		Rpc(RpcDo_BuyHouseCallback, success && jsonSuccess, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CreateSingleHouseMarker(vector housePosition, string houseId, vector boundsMin, vector boundsMax) {
		if(RL_Utils.IsDedicatedServer()) return;
		CreateHouseMarker(housePosition, houseId, boundsMin, boundsMax);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BuyHouseCallback(bool success, string results) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			int newBank;
			string uniqueId;
			int price;

			loadContext.ReadValue("newBank", newBank);
			loadContext.ReadValue("uniqueId", uniqueId);
			loadContext.ReadValue("price", price);

			string message = string.Format("House purchased for %1!\nNew bank balance: %2", RL_Utils.FormatMoney(price), RL_Utils.FormatMoney(newBank));
			Notify(message, "HOUSING");
			LocalTransactMoney(0, 0, string.Empty);

			GetGame().GetCallqueue().CallLater(SetHouseBoundsLocal, 3000, false, uniqueId);
		} else {
			string errorMsg = "Failed to purchase house";

			if (!results.IsEmpty()) {
				JsonLoadContext errorContext = new JsonLoadContext();
				if (errorContext.LoadFromString(results)) {
					string error;
					if (errorContext.ReadValue("error", error) && !error.IsEmpty()) errorMsg = error;
				}
			}
			Notify(errorMsg, "HOUSING");
		}
	}

	protected IEntity FindHouseEntityByUniqueId(string uniqueId) {
		Print("[RL_HousingCharacter] FindHouseEntityByUniqueId " + uniqueId);
		vector housePosition = ParseHouseIdToPosition(uniqueId);
		m_eHouseEntity = null;
		if (housePosition == vector.Zero) return null;
		GetGame().GetWorld().QueryEntitiesBySphere(housePosition, 3, CheckHouseEntity, FilterHouseEntity);
		return m_eHouseEntity;
	}

	protected bool CheckHouseEntity(IEntity ent) {
		if (!ent || ent.IsDeleted()) return false;
		RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(ent);
		if (houseComponent && houseComponent.GetOwnerCid() == GetCharacterId().ToInt()) {
			Print("[RL_HousingCharacter] CheckHouseEntity found owned house");
			m_eHouseEntity = ent;
			return true;
		}
		return false;
	}

	protected bool FilterHouseEntity(IEntity ent) {
		if (!ent || ent.IsDeleted()) return false;
		RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(ent);
		if (houseComponent) return true;
		return false;
	}

	protected void SetHouseBoundsLocal(string uniqueId) {
		Print("[RL_HousingCharacter] SetHouseBoundsLocal " + uniqueId);
		IEntity houseEntity = FindHouseEntityByUniqueId(uniqueId);
		m_bHasHouseBounds = false;
		if (houseEntity) {
			Print("[RL_HousingCharacter] SetHouseBoundsLocal Found Entity for " + uniqueId);
			RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(houseEntity);
			if (houseComponent && houseComponent.GetOwnerCid() == GetCharacterId().ToInt()) {
				houseEntity.GetWorldBounds(m_vHouseBoundsMin, m_vHouseBoundsMax);
				m_bHasHouseBounds = true;
				Print("[RL_HousingCharacter] SetHouseBoundsLocal Bounds Set for " + uniqueId + " min=" + m_vHouseBoundsMin + " max=" + m_vHouseBoundsMax);
			}
		} else {
			Print("[RL_HousingCharacter] SetHouseBoundsLocal failed for " + uniqueId);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: placement found no house bounds. The lookup 10 s after spawning misses a house that was out of
	//! streaming range then (its owner hadn't replicated to this client yet) and never ran again, so the owner got
	//! "Invalid placement" in their own house until they died. Look the house up again, at most every 2 s and
	//! only within 100 m of it, where it is streamed in.
	void RetryHouseBoundsLocal()
	{
		if (Replication.IsServer() || m_bHasHouseBounds || !HasOwnedHouse())
			return;

		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return;

		WorldTimestamp now = world.GetLocalTimestamp();
		if (m_HouseBoundsLastRetry && now.DiffMilliseconds(m_HouseBoundsLastRetry) < HOUSE_BOUNDS_RETRY_MS)
			return;

		m_HouseBoundsLastRetry = now;

		vector housePosition = ParseHouseIdToPosition(m_sOwnedHouseId);
		if (housePosition == vector.Zero || vector.DistanceSq(GetOrigin(), housePosition) > HOUSE_BOUNDS_RETRY_RANGE_SQ)
			return;

		SetHouseBoundsLocal(m_sOwnedHouseId);
	}

	void SellHouse(string uniqueId) {
		Rpc(RpcAsk_SellHouse, uniqueId);
	}

	void BuyHouseUpgrade(string uniqueId, int upgradeType) {
		Rpc(RpcAsk_BuyHouseUpgrade, uniqueId, upgradeType);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SellHouse(string uniqueId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SellHouse", this);
		if (IsDeleted()) return;
		if (IsHouseSalePending(uniqueId))
		{
			Notify("Your house is in a sale at the title office that hasn't finished.", "HOUSING");
			return;
		}
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = GetCharacterId().ToInt();
		housingHelper.SellHouse(cid, uniqueId, this, "SellHouseCallback");
	}
	
	void SellHouseCallback(bool success, string results)
	{
		if (IsDeleted()) return;
		if (success) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			bool bSuccess = true;
			loadContext.ReadValue("success", bSuccess);
			if (bSuccess) {
				ClearHouseBounds();
				ClearOwnedHouseId();
			}
			success = bSuccess;
		}

		Rpc(RpcDo_SellHouseCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SellHouseCallback(bool success, string results)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success)
		{
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;
			
			int newBank;
			string uniqueId;
			int price;
			
			loadContext.ReadValue("newBank", newBank);
			loadContext.ReadValue("uniqueId", uniqueId);
			loadContext.ReadValue("price", price);

			ClearHouseBounds();
			ClearOwnedHouseId();
			
			string message = string.Format("House sold for %1!\nNew bank balance: %2", RL_Utils.FormatMoney(price), RL_Utils.FormatMoney(newBank));
			Notify(message, "HOUSING");
			LocalTransactMoney(0, 0, string.Empty);
		} else {
			string errorMsg = "Failed to sell house";
			if (!results.IsEmpty()) {
				JsonLoadContext errorContext = new JsonLoadContext();
				if (errorContext.LoadFromString(results)) {
					string error;
					if (errorContext.ReadValue("error", error) && !error.IsEmpty()) errorMsg = error;
				}
			}
			Notify(errorMsg, "HOUSING");
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BuyHouseUpgrade(string uniqueId, int upgradeType)
	{
		RL_Utils.LogRpcAsk("RpcAsk_BuyHouseUpgrade", this);
		if (IsDeleted()) return;
		if (IsHouseSalePending(uniqueId))
		{
			Notify("Your house is in a sale at the title office that hasn't finished.", "HOUSING");
			return;
		}
		// Server-side: resolve upgrade from authoritative config — client cannot control prefab or price
		RL_HouseUpgradesConfig config = SCR_ConfigHelperT<RL_HouseUpgradesConfig>.GetConfigObject(HOUSE_UPGRADES_CONFIG);
		if (!config || !config.Upgrades)
			return;
		
		RL_HouseUpgradeDefinition upgradeDef = config.FindUpgradeByType(upgradeType);
		if (!upgradeDef)
			return;
		
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = GetCharacterId().ToInt();
		
		RL_HouseUpgradeRequestData upgradeData = new RL_HouseUpgradeRequestData();
		upgradeData.upgradeType = upgradeType;
		upgradeData.upgradeName = upgradeDef.GetName();
		upgradeData.upgradePrice = upgradeDef.GetBuyPrice();
		upgradeData.resourceNamePrefab = upgradeDef.GetResourceNamePrefab();
		
		housingHelper.BuyHouseUpgrade(cid, uniqueId, upgradeData, this, "BuyHouseUpgradeCallback");
	}
	
	void BuyHouseUpgradeCallback(bool success, string results)
	{
		if (IsDeleted()) return;
		if (success)
		{
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;
			
			string uniqueId;
			int upgradeType;
			string upgradeName;
			string resourceNamePrefab;
			
			loadContext.ReadValue("uniqueId", uniqueId);
			loadContext.ReadValue("upgradeType", upgradeType);
			loadContext.ReadValue("upgradeName", upgradeName);
			loadContext.ReadValue("resourceNamePrefab", resourceNamePrefab);
			
			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if (houseManager)
			{
				RL_HouseComponent houseComponent = houseManager.GetHouseCompByUniqueId(uniqueId);
				if (houseComponent)
				{
					RL_BaseUpgradeData upgrade = new RL_BaseUpgradeData();
					upgrade.SetData(upgradeType, upgradeName, resourceNamePrefab, "");
					houseComponent.AddUpgrade(upgrade);
				}
			}
		}
		
		Rpc(RpcDo_BuyHouseUpgradeCallback, success, results);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BuyHouseUpgradeCallback(bool success, string results)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success)
		{
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;
			
			int newBank;
			string uniqueId;
			string upgradeName;
			int price;
			int upgradeType;
			string resourceNamePrefab;
			
			loadContext.ReadValue("newBank", newBank);
			loadContext.ReadValue("uniqueId", uniqueId);
			loadContext.ReadValue("upgradeName", upgradeName);
			loadContext.ReadValue("price", price);
			loadContext.ReadValue("upgradeType", upgradeType);
			loadContext.ReadValue("resourceNamePrefab", resourceNamePrefab);
			
			string message = string.Format("Upgrade '%1' purchased for %2!\nNew bank balance: %3", 
				upgradeName, RL_Utils.FormatMoney(price), RL_Utils.FormatMoney(newBank));
			Notify(message, "HOUSING");
		}
		else
		{
			string errorMsg = "Failed to purchase upgrade";
			if (!results.IsEmpty())
			{
				JsonLoadContext errorContext = new JsonLoadContext();
				if (errorContext.LoadFromString(results))
				{
					string error;
					if (errorContext.ReadValue("error", error) && !error.IsEmpty())
						errorMsg = error;
				}
			}
			Notify(errorMsg, "HOUSING");
		}
	}
	
	//! Server: a player-to-player sale of the house is waiting on the buyer or the backend (Property/Sale).
	protected bool IsHouseSalePending(string uniqueId)
	{
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		if (!houseManager) return false;
		RL_HouseComponent houseComponent = houseManager.GetHouseCompByUniqueId(uniqueId);
		return houseComponent && houseComponent.IsSalePending();
	}

	void CheckHouseOwnership(Managed callbackThis, string callbackFunction)
	{
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = GetCharacterId().ToInt();
		housingHelper.CheckHouseOwnership(cid, callbackThis, callbackFunction);
	}
	
	// Server-only: called directly from SpawnBuildingOnServer, not exposed as client RPC
	void AddDynamicUpgrade(string buildingType, string upgradeUid, ResourceName prefabPath, vector position, vector angles)
	{
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = GetCharacterId().ToInt();
		housingHelper.AddDynamicUpgrade(buildingType, cid, upgradeUid, prefabPath, position, angles, this, "AddDynamicUpgradeCallback");
	}
	
	void AddDynamicUpgradeCallback(bool success, string results)
	{
		if (!success)
			return;
		if (IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted())
			return;
		
		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
		  
		string upgradeUid, prefabPath, placedAtString, buildingType;
		vector position, rotation;
		if (loadContext.ReadValue("upgradeUid", upgradeUid) &&
			loadContext.ReadValue("prefabPath", prefabPath) &&
			loadContext.ReadValue("position", position) &&
			loadContext.ReadValue("rotation", rotation) &&
			loadContext.ReadValue("placedAt", placedAtString) &&
			loadContext.ReadValue("buildingType", buildingType))
		{
			Print("AddDynamicUpgradeCallback "+buildingType);
			RL_BaseHousingComponent houseComponent = GetHousingComp(character, buildingType);
			
			Print("AddDynamicUpgradeCallback comp "+houseComponent);
			if(!houseComponent)
				return;
			RL_DynamicUpgradeData dynamicUpgrade = new RL_DynamicUpgradeData();
			dynamicUpgrade.SetData(upgradeUid, prefabPath, position, rotation, placedAtString);
			houseComponent.AddDynamicUpgrade(dynamicUpgrade);
		}
	
	
	}
	
	void RemoveDynamicUpgradeServer(string ownerId, string upgradeUid)
	{
		Print("RpcAsk_RemoveDynamicUpgrade");
		RL_HousingDbHelper housingHelper = RL_HousingDbHelper.GetInstance();
		int cid = ownerId.ToInt();
		housingHelper.RemoveDynamicUpgrade(cid, upgradeUid, this, "RemoveDynamicUpgradeCallback");
	}
	
	void RemoveDynamicUpgradeCallback(bool success, string results)
	{
		if (!success)
			return;
		if (IsDeleted()) return;
		
		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted())
			return;
		
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		if (!houseManager)
			return;
		
		
		string removedUpgradeUid, buildingType, cid, houseId;
		if (
			loadContext.ReadValue("upgradeUid", removedUpgradeUid) &&
			loadContext.ReadValue("buildingType", buildingType) &&
			loadContext.ReadValue("cid", cid) &&
			loadContext.ReadValue("houseId", houseId)
		)
		{
			RL_BaseHousingComponent houseComponent;
			if(buildingType == "apartments")
			{
				// Apartments load with their owner, so only an online owner has one to update
				SCR_ChimeraCharacter ownerCharacter = RL_Utils.FindCharacterById(cid);
				if (!ownerCharacter)
					return;

				IEntity apartment = character.GetCurrentApartment();
				if(apartment)
				{
					houseComponent = RL_Comp<RL_BaseHousingComponent>.Find(apartment);
				}
			} else if(buildingType == "housing")
			{
				// The house keeps its furniture list while the owner is offline, so a seize or pickup then has to
				// free the slot too (it used to stay counted until a restart)
				houseComponent = houseManager.GetHouseCompByUniqueId(houseId);
			}
			if(!houseComponent)
			{
				Print("RemoveDynamicUpgradeCallback found no house comp, data sent was "+results);
				return;
			}

			houseComponent.RemoveDynamicUpgrade(removedUpgradeUid);
		}
	
		
	}
	RL_BaseHousingComponent GetHousingComp(SCR_ChimeraCharacter character, string buildingType)
	{
		RL_BaseHousingComponent houseComponent;
		if(buildingType == "apartments")
		{
			IEntity apartment = character.GetCurrentApartment();
			if(apartment)
			{
				houseComponent = RL_Comp<RL_BaseHousingComponent>.Find(apartment);
			}
		} else {
			string ownedHouseId = character.GetOwnedHouseId();
			if (ownedHouseId.IsEmpty())
				return null;
			
			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if (!houseManager)
				return null;
			
			houseComponent = houseManager.GetHouseCompByUniqueId(ownedHouseId);
		}
		return houseComponent;
	}
}