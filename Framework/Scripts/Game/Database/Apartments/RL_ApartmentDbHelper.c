class RL_ApartmentDbHelper : RL_DbHelper
{
	protected static ref RL_ApartmentDbHelper m_selfRef;
	static ref RL_ApartmentDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_ApartmentDbHelper();
		return m_selfRef;
	}

	void GetApartmentByOwner(int cid, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("apartments/get/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_ApartmentDbHelper: Rest context not initialized", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}
	
	void BuyApartment(int cid, string apartment, int price, Managed callbackThis, string callbackFunction, Managed context = null)
	{
		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("apartments/buy/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_ApartmentDbHelper: Rest context not initialized 2", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("apartment", apartment);
		jsonCtx.WriteValue("price", price);
		
		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}
	
	void SellApartment(int cid, Managed callbackThis, string callbackFunction)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("apartments/sell/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_ApartmentDbHelper: Rest context not initialized 3", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}
	
	void BuyApartmentUpgrade(int cid, RL_ApartmentUpgradeRequestData upgradeData, Managed callbackThis, string callbackFunction, Managed context = null)
	{
		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("apartments/upgrade/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_ApartmentDbHelper: Rest context not initialized 4", LogLevel.ERROR);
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
	
	void CheckApartmentOwnership(int cid, Managed callbackThis, string callbackFunction, Managed context = null)
	{
		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("apartments/check-ownership/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_ApartmentDbHelper: Rest context not initialized 5", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_ApartmentDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
