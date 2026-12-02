class RL_WarrantsDbHelper : RL_DbHelper
{
    protected static ref RL_WarrantsDbHelper m_selfRef;
	static ref RL_WarrantsDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_WarrantsDbHelper();
		return m_selfRef;
	}

    // A context routes the result through RL_RestCallbackAndContext: callback(bool success, string data, Managed context).
    protected RL_RestCallback MakeCallback(Managed callbackThis, string callbackFunction, Managed context)
    {
		if (context && callbackThis && callbackFunction) {
			RL_RestCallbackAndContext contextCallback = new RL_RestCallbackAndContext();
			contextCallback.SetCallback(callbackThis, callbackFunction, context);
			return contextCallback;
		}

		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}
		return newCallback;
    }

    void GetAllWarrants(Managed callbackThis, string callbackFunction, Managed context = null)
    {
		RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath("getallwarrants");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_WarrantsDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void IssueWarrant(string cid, int crimeId, string issuerId, string details, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
		RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath(string.Format("issuewarrant/%1/%2/%3", cid, crimeId, issuerId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_WarrantsDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("details", details);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
        RL_FlopDetectionManager.RequestRefresh();	// Flop cameras read the new list
    }

    void DeleteWarrant(string cid, int warrantId, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
		RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath(string.Format("deletewarrant/%1/%2", cid, warrantId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_WarrantsDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
        RL_FlopDetectionManager.RequestRefresh();	// Flop cameras read the new list
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_WarrantsDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
