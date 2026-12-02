//! Fingerprint results an officer has seen (RL_FingerprintAction), kept on that officer's own client so the arrest /
//! ticket form (RL_PoliceChargeUI) can file a fingerprinted suspect under their real name for FINGERPRINT_NAME_MS.
//! Without a recent scan the form takes the name as free text. Plain members on the officer: at most
//! FINGERPRINT_MEMORY suspects (oldest dropped), gone on relog or respawn. Presentation only: the charge itself is
//! always filed against the suspect's real character on the server.
modded class SCR_ChimeraCharacter
{
	static const int FINGERPRINT_NAME_MS = 1800000;   // 30 minutes after the scan
	protected static const int FINGERPRINT_MEMORY = 10;

	// Client (officer, owner only). Parallel arrays, oldest first.
	protected ref array<string> m_aFingerprintCids = {};
	protected ref array<string> m_aFingerprintNames = {};
	protected ref array<int> m_aFingerprintTicks = {};

	//! Server, after this officer's fingerprint scan matched suspectCid.
	void ServerSendFingerprintMatch(string suspectCid, string suspectName)
	{
		if (!Replication.IsServer()) return;
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_FingerprintMatch(suspectCid, suspectName);
		else Rpc(RpcDo_FingerprintMatch, suspectCid, suspectName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_FingerprintMatch(string suspectCid, string suspectName)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (suspectCid.IsEmpty() || suspectCid == "-1" || suspectName.IsEmpty()) return;

		int index = m_aFingerprintCids.Find(suspectCid);
		if (index >= 0)
		{
			m_aFingerprintCids.RemoveOrdered(index);
			m_aFingerprintNames.RemoveOrdered(index);
			m_aFingerprintTicks.RemoveOrdered(index);
		}
		if (m_aFingerprintCids.Count() >= FINGERPRINT_MEMORY)
		{
			m_aFingerprintCids.RemoveOrdered(0);
			m_aFingerprintNames.RemoveOrdered(0);
			m_aFingerprintTicks.RemoveOrdered(0);
		}
		m_aFingerprintCids.Insert(suspectCid);
		m_aFingerprintNames.Insert(suspectName);
		m_aFingerprintTicks.Insert(System.GetTickCount());
	}

	//! Client (officer): the real name of a suspect this officer fingerprinted within FINGERPRINT_NAME_MS, "" otherwise.
	string GetFingerprintedName(string suspectCid)
	{
		int index = m_aFingerprintCids.Find(suspectCid);
		if (index < 0) return "";
		int age = System.GetTickCount() - m_aFingerprintTicks[index];
		if (age < 0 || age >= FINGERPRINT_NAME_MS) return "";
		return m_aFingerprintNames[index];
	}
}
