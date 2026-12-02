class RL_KillhouseDbHelper : RL_DbHelper
{
	protected static ref RL_KillhouseDbHelper m_selfRef;
	static ref RL_KillhouseDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_KillhouseDbHelper();
		return m_selfRef;
	}

	void LogKillhouseRun(string cid, string killhouseName, float completionTimeSeconds, int targetsHit, int totalTargets, int hostagesKilled, int totalHostages, int headshots)
	{
		if (!m_restContext)
			return;

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("logkillhouse/" + cid);

		AddToCallbackCache(newCallback);

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("killhouseName", killhouseName);
		jsonCtx.WriteValue("completionTimeSeconds", completionTimeSeconds);
		jsonCtx.WriteValue("targetsHit", targetsHit);
		jsonCtx.WriteValue("totalTargets", totalTargets);
		jsonCtx.WriteValue("hostagesKilled", hostagesKilled);
		jsonCtx.WriteValue("totalHostages", totalHostages);
		jsonCtx.WriteValue("headshots", headshots);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_KillhouseDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
