class RL_ControlZoneDbHelper : RL_DbHelper
{
    protected static ref RL_ControlZoneDbHelper m_selfRef;
	static ref RL_ControlZoneDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_ControlZoneDbHelper();
		return m_selfRef;
	}

    void GetControlZone(string zoneId, Managed callbackTarget, string callbackMethod)
    {
        if (!m_restContext)
        {
            Print("RL_ControlZoneDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        RL_RestCallback newCallback = new RL_RestCallback();
        if (callbackTarget && callbackMethod) {
            newCallback.SetCallback(callbackTarget, callbackMethod);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        string requestURL = string.Format("controlzone/get/%1", zoneId);
        newCallback.SetRequestPath(requestURL);

        AddToCallbackCache(newCallback);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void ControlZonePayout(array<int> gangIds, array<int> amounts, Managed callbackTarget = null, string callbackMethod = "")
    {
        if (!m_restContext)
        {
            Print("RL_ControlZoneDbHelper: Rest context not initialized (payout)", LogLevel.ERROR);
            return;
        }

        if (!gangIds || !amounts || gangIds.Count() == 0 || gangIds.Count() != amounts.Count())
            return;

        RL_RestCallback newCallback = new RL_RestCallback();
        if (callbackTarget && callbackMethod) {
            newCallback.SetCallback(callbackTarget, callbackMethod);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("controlzone/payout");

        AddToCallbackCache(newCallback);

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("gang_ids", gangIds);
        jsonCtx.WriteValue("amounts", amounts);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void UpsertControlZone(string zoneId, string zoneName, int gangIdControlling, Managed callbackTarget, string callbackMethod)
    {
        if (!m_restContext)
        {
            Print("RL_ControlZoneDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        RL_RestCallback newCallback = new RL_RestCallback();
        if (callbackTarget && callbackMethod) {
            newCallback.SetCallback(callbackTarget, callbackMethod);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        string requestURL = "controlzone/upsert";
        newCallback.SetRequestPath(requestURL);

        AddToCallbackCache(newCallback);

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("zoneId", zoneId);
        jsonCtx.WriteValue("zoneName", zoneName);
        jsonCtx.WriteValue("gangIdControlling", gangIdControlling);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void EmptyHelperCallback(bool success, string data) {
		Print("[RL_ControlZoneDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
