class RL_BoloDbHelper : RL_DbHelper
{
    protected static ref RL_BoloDbHelper m_selfRef;
	static ref RL_BoloDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_BoloDbHelper();
		return m_selfRef;
	}

    // With a context the callback is (bool success, string data, Managed context), for persistent ID-only receivers.
    void CreateBolo(string boloType, string vehicleName, string vehicleColor, string licensePlate, string suspectName, string suspectDescription, string lastKnownLocation, string directionOfTravel, string riskLevel, string reason, int issuerCid, string issuerName, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        RL_RestCallback newCallback;
        if (context)
            newCallback = new RL_RestCallbackAndContext();
        else
            newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("bolo");
        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("boloType", boloType);
        jsonCtx.WriteValue("vehicleName", vehicleName);
        jsonCtx.WriteValue("vehicleColor", vehicleColor);
        jsonCtx.WriteValue("licensePlate", licensePlate);
        jsonCtx.WriteValue("suspectName", suspectName);
        jsonCtx.WriteValue("suspectDescription", suspectDescription);
        jsonCtx.WriteValue("lastKnownLocation", lastKnownLocation);
        jsonCtx.WriteValue("directionOfTravel", directionOfTravel);
        jsonCtx.WriteValue("riskLevel", riskLevel);
        jsonCtx.WriteValue("reason", reason);
        jsonCtx.WriteValue("issuerCid", issuerCid);
        jsonCtx.WriteValue("issuerName", issuerName);

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
        RL_FlopDetectionManager.RequestRefresh();	// Flop cameras read the new list
    }

    void GetActiveBolos(Managed callbackThis, string callbackFunction)
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("bolo/active");
        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

    void RemoveBolo(int boloId, int removerCid, string removerName, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("bolo/%1/remove", boloId));
        AddToCallbackCache(newCallback);

        if (!m_restContext)
            return;

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("removerCid", removerCid);
        jsonCtx.WriteValue("removerName", removerName);

        if (RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
        RL_FlopDetectionManager.RequestRefresh();	// Flop cameras read the new list
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_BoloDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}
