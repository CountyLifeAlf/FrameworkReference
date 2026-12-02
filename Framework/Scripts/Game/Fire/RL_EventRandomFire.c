modded class RL_RandomEventManager {
	void EventRandomFire() {
		if (!Replication.IsServer()) return;
		int emsOnline = RL_Utils.GetEMSOnlineCount();
		if (emsOnline < 2) return;
		RL_RandomFireComponent randomFireComp = RL_RandomFireComponent.GetRandomFireComp();
		if (randomFireComp) randomFireComp.StartFire();
	}
}
