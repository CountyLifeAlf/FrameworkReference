class RL_CollectablesDbHelper : RL_DbHelper
{
    protected static ref RL_CollectablesDbHelper m_selfRef;
	static ref RL_CollectablesDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_CollectablesDbHelper();
		return m_selfRef;
	}

    void AddCollectable(string uid, int cid, string collectableId, string collectableName, int collectableValue, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("addcollectable");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CollectablesDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("uid", uid);
        jsonCtx.WriteValue("cid", cid);
        jsonCtx.WriteValue("collectable_id", collectableId);
        jsonCtx.WriteValue("collectable_name", collectableName);
        jsonCtx.WriteValue("collectable_value", collectableValue);
        
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }
    
    void CheckCollectableOwnership(int cid, string collectableId, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("checkcollectable/%1/%2", cid, collectableId));

        AddToCallbackCache(newCallback);
        
        if (!m_restContext)
        {
            Print("RL_CollectablesDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_CollectablesDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
