class RL_BaseShopDbHelper : RL_DbHelper
{
    protected static ref RL_BaseShopDbHelper m_selfRef;
	static ref RL_BaseShopDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_BaseShopDbHelper();
		return m_selfRef;
	}

    private string FactionJson(string sCFaction, int iCFactionRank, int iCFactionDept, int iCFactionType)
    {
        JsonSaveContext jsonData = new JsonSaveContext();
        jsonData.WriteValue("faction", sCFaction);
        jsonData.WriteValue("faction_rank", iCFactionRank.ToString());
        jsonData.WriteValue("faction_dept", iCFactionDept.ToString());
        jsonData.WriteValue("faction_type", iCFactionType.ToString());
        string jsonBody = jsonData.SaveToString();

        return jsonBody;
    }

    void LoadVehicleShop(Managed callbackThis, string callbackFunction, int shopId, string sCFaction, int iCFactionRank, int iCFactionDept, int iCFactionType, int iDonatorLevel, int iAdminLevel)
    {
		RL_CallbackLoadBaseShop newCallback = new RL_CallbackLoadBaseShop();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetShopId(shopId);
        newCallback.SetRequestPath("vehicleshop/" + shopId + "/" + iDonatorLevel + "/" + iAdminLevel + RL_ShopAccessUtils.INCLUDE_DONATOR_LOCKED_QUERY);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        string jsonBody = FactionJson(sCFaction, iCFactionRank, iCFactionDept, iCFactionType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void LoadClothingShop(Managed callbackThis, string callbackFunction, int shopId, string sCFaction, int iCFactionRank, int iCFactionDept, int iCFactionType, int iDonatorLevel, int iAdminLevel)
    {
		RL_CallbackLoadBaseShop newCallback = new RL_CallbackLoadBaseShop();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("clothingshop/" + shopId + "/" + iDonatorLevel + "/" + iAdminLevel + RL_ShopAccessUtils.INCLUDE_DONATOR_LOCKED_QUERY);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

        string jsonBody = FactionJson(sCFaction, iCFactionRank, iCFactionDept, iCFactionType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void LoadItemShop(Managed callbackThis, string callbackFunction, int shopId, string sCFaction, int iCFactionRank, int iCFactionDept, int iCFactionType, int iDonatorLevel, int iAdminLevel)
    {
		RL_CallbackLoadBaseShop newCallback = new RL_CallbackLoadBaseShop();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("itemshop/" + shopId + "/" + iDonatorLevel + "/" + iAdminLevel + RL_ShopAccessUtils.INCLUDE_DONATOR_LOCKED_QUERY);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        string jsonBody = FactionJson(sCFaction, iCFactionRank, iCFactionDept, iCFactionType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void GetVehiclePrice(Managed callbackThis, string callbackFunction, string prefab)
    {
        RL_CallbackVehiclePrice newCallback = new RL_CallbackVehiclePrice();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("vehicleprice");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 3", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonData = new JsonSaveContext();
        jsonData.WriteValue("prefab", prefab);
        string jsonBody = jsonData.SaveToString();

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void GetVehicleRetrievalPrice(Managed callbackThis, string callbackFunction, string prefab)
    {
        RL_CallbackVehicleRetrievalPrice newCallback = new RL_CallbackVehicleRetrievalPrice();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("vehicleprice");

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 4", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonData = new JsonSaveContext();
        jsonData.WriteValue("prefab", prefab);
        string jsonBody = jsonData.SaveToString();

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void LoadFurnitureShop(Managed callbackThis, string callbackFunction, int shopId, string sCFaction, int iCFactionRank, int iCFactionDept, int iCFactionType, int iDonatorLevel, int iAdminLevel)
    {
		RL_CallbackLoadBaseShop newCallback = new RL_CallbackLoadBaseShop();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetShopId(shopId);
        newCallback.SetRequestPath("furnitureshop/" + shopId + "/" + iDonatorLevel + "/" + iAdminLevel);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 5", LogLevel.ERROR);
            return;
        }

        string jsonBody = FactionJson(sCFaction, iCFactionRank, iCFactionDept, iCFactionType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

    void GetFurniturePrice(Managed callbackThis, string callbackFunction, string prefab)
    {
        RL_CallbackFurniturePrice newCallback = new RL_CallbackFurniturePrice();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("furnitureprice");

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_BaseShopDbHelper: Rest context not initialized 6", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonData = new JsonSaveContext();
        jsonData.WriteValue("prefab", prefab);
        string jsonBody = jsonData.SaveToString();

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonBody);
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_BaseShopDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
