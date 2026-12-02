modded class RL_RandomEventManager
{
	// Named in RL_RandomEvents.conf (DpwGarbageEvent). The DPW-online gate lives in TryStart.
	void EventDpwGarbage()
	{
		if (!Replication.IsServer()) return;
		RL_DpwGarbageManager.GetInstance().TryStart();
	}
}
