class RL_MarketDbHelper : RL_DbHelper
{
    protected static ref RL_MarketDbHelper m_selfRef;
	static ref RL_MarketDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_MarketDbHelper();
		return m_selfRef;
	}

    void LoadMarketPrices(Managed callbackThis, string callbackFunction)
    {
        RL_CallbackLoadMarketPrices newCallback = new RL_CallbackLoadMarketPrices();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("marketprices");

        AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_MarketDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_MarketDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}

class RL_CallbackLoadMarketPrices : RL_RestCallback
{
    override void OnSuccessOld(string data, int dataSize)
    {
        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

        if(scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && data)
            scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, data);
    }
}
