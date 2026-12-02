class RL_GarageDbHelper : RL_DbHelper
{
    protected static ref RL_GarageDbHelper m_selfRef;
	static ref RL_GarageDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_GarageDbHelper();
		return m_selfRef;
	}

    //! With a context the callback is (bool success, string data, Managed context), as RL_RestCallbackAndContext calls it.
    void LoadGarage(Managed callbackThis, string callbackFunction, string uid, Managed context = null)
    {
        RL_RestCallback newCallback;
		if (context && callbackThis && callbackFunction) {
			newCallback = new RL_RestCallbackAndContext();
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else if (callbackThis && callbackFunction) {
			newCallback = new RL_RestCallback();
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback = new RL_RestCallback();
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("fetchgarage/" + uid);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void AddToGarage(Managed callbackThis, string callbackFunction, Managed context, RL_GarageItem garageItem)
    {
        if(!garageItem) return;

        RL_CallbackAddGarage newCallback = new RL_CallbackAddGarage();
        if (callbackThis && callbackFunction) {
            newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("insertGarage");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

        string licensePlate = garageItem.GetLicensePlate();
        RL_VehiclePurchaseContext purchaseContext = RL_VehiclePurchaseContext.Cast(context);
        if (!purchaseContext) return;
        int price = purchaseContext.price;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("cid", garageItem.GetCharacterId().ToInt());
        jsonCtx.WriteValue("prefab", garageItem.GetPrefab());
        jsonCtx.WriteValue("price", price);
        jsonCtx.WriteValue("licensePlate", licensePlate);
        jsonCtx.WriteValue("plateType", (int)garageItem.GetPlateType());

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void UpdateGarageState(int garageId, int state, float fuel = -1, string hitZonesJson = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("updategaragestate/" + garageId + "/" + state.ToString());

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        string body = "";
        if (state == 0 && fuel >= 0)
        {
            JsonSaveContext jsonCtx = new JsonSaveContext();
            jsonCtx.WriteValue("fuel", fuel);
            if (hitZonesJson && !hitZonesJson.IsEmpty())
                jsonCtx.WriteValue("hitZones", hitZonesJson);
            body = jsonCtx.SaveToString();
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), body);
    }

    void UpdateVehicleColors(int garageId, string colorsJson, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("updatevehiclecolors/" + garageId);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 3", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), colorsJson);
    }

    void UpdateLicensePlate(int garageId, string plateText, RL_ELicensePlateType plateType = RL_ELicensePlateType.CIV, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("updatelicenseplate/" + garageId);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 4", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("licensePlate", plateText);
        jsonCtx.WriteValue("plateType", (int)plateType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void GenerateUniquePlate(Managed callbackThis, string callbackFunction, Managed context = null)
    {
        RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
        if (callbackThis && callbackFunction) {
            newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("generateplate");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 5", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void ValidatePlate(string plateText, Managed callbackThis, string callbackFunction, Managed context = null)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
        if (callbackThis && callbackFunction) {
            newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("validateplate/" + plateText);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized 6", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void UnregisterPlate(int garageId, int cid, Managed callbackThis, string callbackFunction, Managed context = null)
    {
        RL_RestCallback newCallback;
		if (context && callbackThis && callbackFunction) {
			newCallback = new RL_RestCallbackAndContext();
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else if (callbackThis && callbackFunction) {
			newCallback = new RL_RestCallback();
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback = new RL_RestCallback();
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("unregisterplate/" + garageId + "/" + cid);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
    }

    void RegisterNewPlate(int garageId, int cid, string plateText, RL_ELicensePlateType plateType = RL_ELicensePlateType.CIV, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
        if (callbackThis && callbackFunction) {
            newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("registerplate/" + garageId + "/" + cid);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GarageDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        if (!plateText.IsEmpty())
            jsonCtx.WriteValue("plateText", plateText);
        
        jsonCtx.WriteValue("plateType", (int)plateType);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_GarageDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
