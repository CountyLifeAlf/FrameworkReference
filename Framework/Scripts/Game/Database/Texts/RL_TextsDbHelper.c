class RL_TextsDbHelper : RL_DbHelper
{
    protected static ref RL_TextsDbHelper m_selfRef;
	static ref RL_TextsDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_TextsDbHelper();
		return m_selfRef;
	}

    void GetConversation(string cid, string partyId, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("getconversation/" + cid + "/" + partyId);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_TextsDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void GetLastTexts(string cid, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("getlasttexts/" + cid);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_TextsDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void SendText(string cid, string recipient, string content, Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("sendtext/" + cid + "/" + recipient);

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_TextsDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("content", content);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_TextsDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
