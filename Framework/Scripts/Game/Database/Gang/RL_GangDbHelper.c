class RL_GangDbHelper : RL_DbHelper
{
    protected static ref RL_GangDbHelper m_selfRef;
	static ref RL_GangDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_GangDbHelper();
		return m_selfRef;
	}

    void SetGangIdAndRank(string cid, int gangId, int gangRank, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_CallbackSetGangIdAndRank newCallback = new RL_CallbackSetGangIdAndRank();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("setgangidandrank/%1/%2/%3", cid, gangId, gangRank));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    void CreateGang(string ownerUid, string name, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("creategang");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("owner_uid", ownerUid);
        jsonCtx.WriteValue("name", name);
        
        string jsonData = jsonCtx.SaveToString();
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonData);
    }
    
    void SetGangOwner(string gangId, string ownerUid, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("setgangowner/%1/%2", gangId, ownerUid));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    
    void SetGangName(string gangId, string name, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("setgangname/%1", gangId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 3", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("name", name);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    
    void SetGangFreq(string gangId, int freq, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("setgangfreq/%1/%2", gangId, freq));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 4", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    
    void AddGangExp(string gangId, int addition, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("addgangexp/%1/%2", gangId, addition));

        AddToCallbackCache(newCallback);
        
        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 5", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    
    void GetGang(int gangId, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("getgang/%1", gangId));
        
        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 6", LogLevel.ERROR);
            return;
        }
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void GetGangBalance(int gangId, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("getgangbalance/%1", gangId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 7", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void GangTransaction(string cid, string gangId, int cash, int bank, int gangBankUpdate, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("gangtransaction/%1/%2", cid, gangId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_GangDbHelper: Rest context not initialized 8", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("cash", cash);
        jsonCtx.WriteValue("bank", bank);
        jsonCtx.WriteValue("gang_bank_update", gangBankUpdate);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_GangDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
