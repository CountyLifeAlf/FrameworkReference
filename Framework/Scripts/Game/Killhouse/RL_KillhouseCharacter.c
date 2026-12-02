modded class SCR_ChimeraCharacter
{

	void LogKillhouseRun(string killhouseName, float completionTimeSeconds, int targetsHit, int totalTargets, int hostagesKilled, int totalHostages, int headshots)
	{
		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("killhouseName", killhouseName);
		jsonCtx.WriteValue("completionTimeSeconds", completionTimeSeconds);
		jsonCtx.WriteValue("targetsHit", targetsHit);
		jsonCtx.WriteValue("totalTargets", totalTargets);
		jsonCtx.WriteValue("hostagesKilled", hostagesKilled);
		jsonCtx.WriteValue("totalHostages", totalHostages);
		jsonCtx.WriteValue("headshots", headshots);

		Rpc(RpcAsk_LogKillhouseRun, GetCharacterId(), jsonCtx.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LogKillhouseRun(string characterId, string runStatsJson)
	{
		RL_Utils.LogRpcAsk("RpcAsk_LogKillhouseRun", this);
		if (IsDeleted()) return;
		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(runStatsJson)) return;
		
		string killhouseName; float completionTimeSeconds; int targetsHit; int totalTargets; int hostagesKilled; int totalHostages; int headshots;
		jsonCtx.ReadValue("killhouseName", killhouseName);
		jsonCtx.ReadValue("completionTimeSeconds", completionTimeSeconds);
		jsonCtx.ReadValue("targetsHit", targetsHit);
		jsonCtx.ReadValue("totalTargets", totalTargets);
		jsonCtx.ReadValue("hostagesKilled", hostagesKilled);
		jsonCtx.ReadValue("totalHostages", totalHostages);
		jsonCtx.ReadValue("headshots", headshots);
		RL_KillhouseDbHelper killhouseHelper = RL_KillhouseDbHelper.GetInstance();
		killhouseHelper.LogKillhouseRun(
			characterId,
			killhouseName,
			completionTimeSeconds,
			targetsHit,
			totalTargets,
			hostagesKilled,
			totalHostages,
			headshots
		);
		
	}
}


