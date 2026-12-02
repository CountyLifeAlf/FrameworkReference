modded class SCR_VONEntryRadio {
/*
	override bool ToggleMuteEntry() {
		if (!m_RadioTransceiver) return false;
		//Print("[SCR_VONEntryRadio] ToggleMuteEntry " + m_iTransceiverNumber);
		IEntity eOwner = RL_Utils.GetLocalCharacterEntity();
		if (RL_RadioUtils.IsPhoneTransceiver(eOwner, m_RadioTransceiver)) return true;
		bool state = !m_RadioTransceiver.IsMuted();
		m_RadioTransceiver.SetMuteState(state);
		SetMuted(state);

		return state;
	}
*/
	override void AdjustEntryModif(int modifier) {
		//Print("[SCR_VONEntryRadio] AdjustEntryModif " + m_iTransceiverNumber + " " + modifier);
		IEntity eOwner = RL_Utils.GetLocalCharacterEntity();
		if (RL_RadioUtils.IsPhoneTransceiver(eOwner, m_RadioTransceiver)) return;
		super.AdjustEntryModif(modifier);
	}

	override void AdjustEntry(int modifier) {
		//Print("[SCR_VONEntryRadio] AdjustEntry " + m_iTransceiverNumber + " " + modifier);
		IEntity eOwner = RL_Utils.GetLocalCharacterEntity();
		if (RL_RadioUtils.IsPhoneTransceiver(eOwner, m_RadioTransceiver)) return;
		super.AdjustEntry(modifier);
	}
/*
	override bool IsUsable() {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		SCR_VONController vonController = SCR_VONController.Cast(GetGame().GetPlayerController().FindComponent(SCR_VONController));
		if (character && vonController && vonController.GetPhoneEntry() == this && !character.GetPhoneStatus()) return false;

		return true;
	}
*/
}
