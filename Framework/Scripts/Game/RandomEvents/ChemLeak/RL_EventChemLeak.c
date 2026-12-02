modded class RL_RandomEventManager {
	void EventChemLeak() {
		if (!Replication.IsServer()) return;
		int emsOnline = RL_Utils.GetEMSOnlineCount();
		if (emsOnline < 3) return;
		RL_ChemLeakComponent randomTank = RL_ChemLeakComponent.GetRandomChemTank();
		if (randomTank) randomTank.StartLeak();
	}
}
