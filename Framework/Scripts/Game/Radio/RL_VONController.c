modded class SCR_VONController {
	/*
	override int GetVONEntries(inout array<ref SCR_VONEntry> entries) {
		int count = m_aEntries.Count();
		for (int i = 0; i < count; i++) {
			if (i == GetPhoneEntryIndex()) continue;
			entries.Insert(m_aEntries[i]);
		}

		return count;
	}
	*/
	// Phone channel will always be the last one
	SCR_VONEntryRadio GetPhoneEntry() {
		int phoneIndex = GetPhoneEntryIndex();
		Print(phoneIndex);
		return SCR_VONEntryRadio.Cast(m_aEntries[GetPhoneEntryIndex()]);
	}

	int GetPhoneEntryIndex() {
		int count = m_aEntries.Count();
		return (count-1);
	}

	void SetChannelActive(int channel) {
		if (!m_aEntries || channel >= m_aEntries.Count()) {
			Print("SetChannelActive Out of bounds!spoajfoesinfiojunsdf");
			return;
		}
		SetActiveTransmit(m_aEntries[channel]);
	}

	sealed override protected bool ActivateVON(notnull SCR_VONEntry entry, EVONTransmitType transmitType = EVONTransmitType.NONE) {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
		if ((damageMgr && damageMgr.IsWaitingForCpr()) || (transmitType != 1 && (IsSpamming() || (character && character.IsRestrained())))) return false;
		return super.ActivateVON(entry, transmitType);
	}

	protected static const int m_iTimeBetweenActions = 850;
	protected static int m_iLastActionTime = -1;

	sealed protected static bool IsSpamming() {
		if (Replication.IsServer()) return false;
		int diff, currentTime = System.GetTickCount();

		if (m_iLastActionTime == -1)
			diff = m_iTimeBetweenActions + 1;
		else
			diff = currentTime - m_iLastActionTime;

		if (diff < m_iTimeBetweenActions) {
			RL_Utils.Notify("Canceled, slow down", "RADIO", 1, RL_NotificationType.ERROR);
			return true;
		}

		m_iLastActionTime = currentTime;
		return false;
	}
}

modded class SCR_RadioCoverageSystem {
	override void OnStarted() { }
	override protected void UpdateCoverage(string encryptionKey) { }

	override protected bool UpdateRadios(bool forceUpdateCoverage = false) {
		Print("[SCR_RadioCoverageSystem] UpdateRadios");
		return false;
	}

	override protected void HandleRanges(notnull SCR_CoverageRadioComponent component, float range = -1) {
		Print("[SCR_RadioCoverageSystem] HandleRanges");
		foreach (SCR_CoverageRadioComponent radio : m_aRadioComponents) {
			if (radio == component || !radio.IsPowered()) continue;

			component.AddRadioInRange(radio);
			radio.AddRadioInRangeOf(component);

			radio.AddRadioInRange(component);
			component.AddRadioInRangeOf(radio);
		}
	}
}
