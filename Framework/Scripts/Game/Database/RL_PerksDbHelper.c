class RL_PerksDbHelper : RL_DbHelper
{
	protected static ref RL_PerksDbHelper m_selfRef;
	static ref RL_PerksDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_PerksDbHelper();
		return m_selfRef;
	}

	void GetCharacterPerkPoints(string cid, Managed callbackThis, string callbackFunction, Managed context = null)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

		newCallback.SetRequestPath("getcharacterperkpoints/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_PerksDbHelper: Rest context not initialized in GetCharacterPerkPoints", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void PurchasePerkTier(string cid, string perkId, int tierLevel, int perkPointCost, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

		newCallback.SetRequestPath("purchaseperk/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_PerksDbHelper: Rest context not initialized in PurchasePerkTier", LogLevel.ERROR);
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("perkId", perkId);
		jsonCtx.WriteValue("tierLevel", tierLevel);
		jsonCtx.WriteValue("perkPointCost", perkPointCost);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_PerksDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
