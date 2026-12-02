//! On characters (Character_Base, Duration 5 = the scan): an on-duty officer fingerprints a handcuffed
//! suspect at a fingerprint terminal and sees the suspect's real identity, whatever ID they carry.
//! Officer and suspect must both be within RL_FingerprintTerminalComponent.RANGE of one terminal.
class RL_FingerprintAction : ScriptedUserAction
{
	protected static const int TERMINAL_CHECK_INTERVAL_MS = 1000;

	protected SCR_ChimeraCharacter m_Suspect;
	protected int m_iNextTerminalCheck;
	protected bool m_bTerminalNearby;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Fingerprint", pUserEntity);

		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!suspect || !officer || suspect == officer) return;
		if (!officer.IsPolice() || !suspect.IsHandcuffed() || !RL_MedicalUtils.IsAlive(suspect)) return;
		if (!RL_FingerprintTerminalComponent.IsNearTerminal(officer.GetOrigin(), suspect.GetOrigin()))
		{
			officer.Notify("Both of you must be next to a fingerprint terminal.", "FINGERPRINT", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_IdCardUtils.ShowTrueIdentity(suspect, officer);
		officer.ServerSendFingerprintMatch(suspect.GetCharacterId(), suspect.GetCharacterName());	// arrest / ticket form name

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("officerId", officer.GetCharacterId());
		json.WriteValue("officerName", officer.GetCharacterName());
		json.WriteValue("suspectId", suspect.GetCharacterId());
		json.WriteValue("suspectName", suspect.GetCharacterName());
		RL_CharacterDbHelper.GetInstance().PlayerLog(officer.GetCharacterId(), "Fingerprint Scan", json.SaveToString());
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Fingerprint";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		// Cheap checks first; no terminal in the world (the usual case) ends it immediately.
		if (!RL_FingerprintTerminalComponent.AnyLive()) return false;
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(user);
		if (!officer || !m_Suspect || officer == m_Suspect || m_Suspect.IsDeleted()) return false;
		if (!officer.IsPolice() || !m_Suspect.IsHandcuffed() || !RL_MedicalUtils.IsAlive(m_Suspect)) return false;

		// Loop the terminal registry at most once a second; PerformAction checks again on the server.
		int now = System.GetTickCount();
		if (now >= m_iNextTerminalCheck)
		{
			m_iNextTerminalCheck = now + TERMINAL_CHECK_INTERVAL_MS;
			m_bTerminalNearby = RL_FingerprintTerminalComponent.IsNearTerminal(officer.GetOrigin(), m_Suspect.GetOrigin());
		}
		return m_bTerminalNearby;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
