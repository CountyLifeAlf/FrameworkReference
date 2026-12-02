class RL_DeliveryJobDbHelper : RL_DbHelper
{
    protected static ref RL_DeliveryJobDbHelper m_selfRef;
	static ref RL_DeliveryJobDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_DeliveryJobDbHelper();
		return m_selfRef;
	}

    void InsertDelivery(string uid, int cid, string startingPoint, string endPoint, int timeTaken, float distance, int cashEarned, Managed callbackTarget, string callbackMethod)
    {
        if (!m_restContext)
        {
            Print("RL_DeliveryJobDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        RL_RestCallback newCallback = new RL_RestCallback();
        if (callbackTarget && callbackMethod) {
            newCallback.SetCallback(callbackTarget, callbackMethod);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("delivery/complete");

        AddToCallbackCache(newCallback);

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("uid", uid);
        jsonCtx.WriteValue("cid", cid);
        jsonCtx.WriteValue("starting_point", startingPoint);
        jsonCtx.WriteValue("end_point", endPoint);
        jsonCtx.WriteValue("time_taken", timeTaken);
        jsonCtx.WriteValue("distance", distance);
        jsonCtx.WriteValue("cash_earned", cashEarned);

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void EmptyHelperCallback(bool success, string data) {
		Print("[RL_DeliveryJobDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}
