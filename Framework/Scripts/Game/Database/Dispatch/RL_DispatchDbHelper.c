class RL_DispatchDbHelper : RL_DbHelper
{
    protected static ref RL_DispatchDbHelper m_selfRef;
	static ref RL_DispatchDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_DispatchDbHelper();
		return m_selfRef;
	}

    void CreateEmergency(string emergencyType, string category, int callerCid, string callerName, string message, string title, vector location, int markerId = 0, int autoResolveAfter = -1, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("emergencylog");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("type", emergencyType);
        jsonCtx.WriteValue("category", category);
        jsonCtx.WriteValue("callerCid", callerCid);
        jsonCtx.WriteValue("callerName", callerName);
        jsonCtx.WriteValue("message", message);
        jsonCtx.WriteValue("title", title);
        
        string locationJson = string.Format("{\"x\": %1, \"y\": %2, \"z\": %3}", location[0], location[1], location[2]);
        jsonCtx.WriteValue("location", locationJson);
        jsonCtx.WriteValue("markerId", markerId);
        jsonCtx.WriteValue("autoResolveAfter", autoResolveAfter);

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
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

    void GetActiveEmergencies(Managed callbackThis, string callbackFunction, Managed context = null)
    {
        RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath("emergencylog/active");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void RespondToEmergency(int emergencyId, int responderCid, string responderName, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath(string.Format("emergencylog/%1/respond", emergencyId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("responderCid", responderCid);
        jsonCtx.WriteValue("responderName", responderName);

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void UnrespondToEmergency(int emergencyId, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath(string.Format("emergencylog/%1/unrespond", emergencyId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void ResolveEmergency(int emergencyId, int responderCid, string responderName, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        RL_RestCallback newCallback = MakeCallback(callbackThis, callbackFunction, context);

        newCallback.SetRequestPath(string.Format("emergencylog/%1/resolve", emergencyId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("responderCid", responderCid);
        jsonCtx.WriteValue("responderName", responderName);

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void ResolveEmergencyByMarker(int markerId, Managed callbackThis = null, string callbackFunction = "")
    {
        if (markerId == 0) return;

        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("emergencylog/marker/%1/resolve", markerId));

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), "{}");
    }

    void ResolveAllEmergencies(Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("emergencylog/resolveall");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), "{}");
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_DispatchDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}
