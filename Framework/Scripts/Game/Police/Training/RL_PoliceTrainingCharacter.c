modded class SCR_ChimeraCharacter
{
	//! Signed into Police and on training status; still IsPolice() but excluded from the police online count
	bool IsPoliceTraining()
	{
		return m_bPoliceTraining && IsPolice();
	}

	bool SetPoliceTraining(bool training)
	{
		if (!Replication.IsServer()) return false;
		if (!IsPolice()) return false;

		m_bPoliceTraining = training;
		Replication.BumpMe();

		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if (eventManager) eventManager.RequestFactionRecount();

		return true;
	}
}
