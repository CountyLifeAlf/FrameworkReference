modded class RL_RandomEventManager
{
	// Dev server only: roll the DPW jobs shortly after boot so testing doesn't wait for the first timed roll.
	override protected void InitializeTimers()
	{
		super.InitializeTimers();
		if (!Replication.IsServer() || !RL_Utils.IsDevServer()) return;
		GetGame().GetCallqueue().CallLater(DevKickoffDpwJobs, RL_JobTuning.DEV_KICKOFF_MS, false);
	}

	protected void DevKickoffDpwJobs()
	{
		Print("[RL_Jobs] Dev kickoff: rolling DPW garbage and fallen tree");
		RL_DpwGarbageManager.GetInstance().TryStart();
		RL_DpwTreeManager.GetInstance().TryStart();
	}
}
