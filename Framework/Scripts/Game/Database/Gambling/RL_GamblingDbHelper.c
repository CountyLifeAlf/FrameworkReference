class RL_GamblingDbHelper : RL_DbHelper
{
    protected static ref RL_GamblingDbHelper m_selfRef;
	static ref RL_GamblingDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_GamblingDbHelper();
		return m_selfRef;
	}

    void UpdateSlotsStats(string cid, int sessionSpent, int sessionNetProfit, int sessionBiggestWin, int sessionTotalSpins, int sessionTotalWins, int sessionTotalLosses, int sessionTimeSpent, int sessionAverageBet, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
    {
        if (!m_restContext) {
            Print("RL_GamblingDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        RL_CallbackUpdateSlotsStats newCallback = new RL_CallbackUpdateSlotsStats();
        if (callbackThis && callbackFunction) {
            newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("updateslotsstats/" + cid);

        AddToCallbackCache(newCallback);

        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("session_spent", sessionSpent);
        jsonCtx.WriteValue("session_net_profit", sessionNetProfit);
        jsonCtx.WriteValue("session_biggest_win", sessionBiggestWin);
        jsonCtx.WriteValue("session_total_spins", sessionTotalSpins);
        jsonCtx.WriteValue("session_total_wins", sessionTotalWins);
        jsonCtx.WriteValue("session_total_losses", sessionTotalLosses);
        jsonCtx.WriteValue("session_time_spent", sessionTimeSpent);
        jsonCtx.WriteValue("session_average_bet", sessionAverageBet);
	
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
    }

    void EmptyHelperCallback(bool success, string data) {
		Print("[RL_GamblingDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}

class RL_CallbackUpdateSlotsStats : RL_RestCallback
{
    override void OnSuccessOld(string data, int dataSize)
    {
        Print("RL_GamblingDbHelper: Slots stats updated successfully");
        
        if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty)
        {
            ScriptModule scriptModule = GetGame().GetScriptModule();
            if (m_callbackContext)
                scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, m_callbackContext);
            else
                scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, null);
        }
    }

    override void OnErrorOld(int errorCode)
    {
        Print(string.Format("RL_GamblingDbHelper: Failed to update slots stats. Error code: %1", errorCode), LogLevel.ERROR);
        
        if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty)
        {
            ScriptModule scriptModule = GetGame().GetScriptModule();
            if (m_callbackContext)
                scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, m_callbackContext);
            else
                scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, null);
        }
    }
}