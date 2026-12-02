modded class RL_RandomEventManager
{
	// Named in RL_RandomEvents.conf (DpwTreeEvent). The DPW-online gate lives in TryStart.
	void EventDpwTree()
	{
		if (!Replication.IsServer()) return;
		RL_DpwTreeManager.GetInstance().TryStart();
	}
}
