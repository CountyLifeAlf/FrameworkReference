class RL_HousingDbHelper : RL_DbHelper
{
    protected static ref RL_HousingDbHelper m_selfRef;
	static ref RL_HousingDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_HousingDbHelper();
		return m_selfRef;
	}

	void SyncHousesToDatabase(array<ref RL_HouseData> houses, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/sync");

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 1", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("houses", houses);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}
	
	void BuyHouse(int cid, string uniqueId, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/buy/" + cid + "/" + uniqueId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 2", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}
	
	void SellHouse(int cid, string uniqueId, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/sell/" + cid + "/" + uniqueId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 3", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}
	
	void BuyHouseUpgrade(int cid, string uniqueId, RL_HouseUpgradeRequestData upgradeData, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/upgrade/" + cid + "/" + uniqueId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 4", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("upgradeType", upgradeData.upgradeType);
		jsonCtx.WriteValue("upgradeName", upgradeData.upgradeName);
		jsonCtx.WriteValue("upgradePrice", upgradeData.upgradePrice);
		jsonCtx.WriteValue("resourceNamePrefab", upgradeData.resourceNamePrefab);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}
	
	void CheckHouseOwnership(int cid, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/check-ownership/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 5", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}
	
	void AddDynamicUpgrade(string buildingType, int cid, string upgradeUid, ResourceName prefabPath, vector position, vector angles, Managed callbackThis, string callbackFunction)
	{
		if(buildingType != "housing" && buildingType != "apartments") return;

		RL_CallbackAddDynamicUpgrade newCallback = new RL_CallbackAddDynamicUpgrade();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/dynamic-upgrade/add/"+cid+"/"+buildingType);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 6", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("buildingType", buildingType);
		jsonCtx.WriteValue("upgradeUid", upgradeUid);
		string fullPrefabPath = prefabPath;
		jsonCtx.WriteValue("prefabPath", fullPrefabPath);
		
		array<float> posArray = {position[0], position[1], position[2]};
		array<float> rotArray = {angles[0], angles[1], angles[2]};
		jsonCtx.WriteValue("position", posArray);
		jsonCtx.WriteValue("rotation", rotArray);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}
	
	void RemoveDynamicUpgrade(int cid, string upgradeUid, Managed callbackThis, string callbackFunction)
	{
		RL_CallbackRemoveDynamicUpgrade newCallback = new RL_CallbackRemoveDynamicUpgrade();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/dynamic-upgrade/remove/" + cid + "/" + upgradeUid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 7", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		string emptyJson = jsonCtx.SaveToString();
		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), emptyJson);
	}
	
	void GetUpgrades(string houseId, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("housing/get-upgrades/" + houseId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_HousingDbHelper: Rest context not initialized 8", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_HousingDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
