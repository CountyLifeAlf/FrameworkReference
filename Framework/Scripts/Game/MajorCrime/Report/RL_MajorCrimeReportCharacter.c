modded class SCR_ChimeraCharacter
{
	//! Server: asks the owning client to fill in the major crime report form
	void OpenMajorCrimeReport(int requestId, string crimeName)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_OpenMajorCrimeReport, requestId, crimeName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_OpenMajorCrimeReport(int requestId, string crimeName)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_MajorCrimeReportMenu.Open(requestId, crimeName);
	}

	//! Client: Send (refused = false) or Refuse (refused = true); the server bounds every value
	void SubmitMajorCrimeReport(int requestId, bool refused, int suspects, int externals, bool negotiations, int hostages)
	{
		Rpc(RpcAsk_SubmitMajorCrimeReport, requestId, refused, suspects, externals, negotiations, hostages);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SubmitMajorCrimeReport(int requestId, bool refused, int suspects, int externals, bool negotiations, int hostages)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SubmitMajorCrimeReport", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		RL_MajorCrimeReportHelper.GetInstance().Submit(this, requestId, refused, suspects, externals, negotiations, hostages);
	}
}
