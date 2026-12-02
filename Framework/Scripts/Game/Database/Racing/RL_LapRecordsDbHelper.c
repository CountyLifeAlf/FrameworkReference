class RL_LapRecordsDbHelper : RL_DbHelper
{
    protected static ref RL_LapRecordsDbHelper m_selfRef;
	static ref RL_LapRecordsDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_LapRecordsDbHelper();
		return m_selfRef;
	}

    void SubmitLapTime(string uid, int cid, string trackName, string vehicleName, float lapTime, Managed callbackThis = null, string callbackFunction = "")
    {
        RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("submitlaptime");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_LapRecordsDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("uid", uid);
        jsonCtx.WriteValue("cid", cid);
        jsonCtx.WriteValue("track_name", trackName);
        jsonCtx.WriteValue("vehicle_name", vehicleName);
        jsonCtx.WriteValue("lap_time", lapTime);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_LapRecordsDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}
