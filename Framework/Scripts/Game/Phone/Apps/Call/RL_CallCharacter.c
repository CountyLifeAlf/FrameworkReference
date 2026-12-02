modded class SCR_ChimeraCharacter {
	[RplProp()]
	protected bool m_bCallActive = false;

	protected bool m_bCallAccepted = false;
	protected bool m_bCallStarter = false;
	protected int m_iCallStartTime;
	protected int m_iCallAcceptedTime;
	protected int m_iCallParty;
	protected int m_iCallFreq;
	// Character ID of the other party; shown through the local contact book
	protected string m_sCallPartyName;
	protected SCR_AudioSource m_callSound;
	protected static const string m_outgoingSound = "SOUND_PHONEOUTGOINGCALL";
	protected static const string m_incomingSound = "SOUND_PHONERINGTONE";
	protected static const string m_endSound = "SOUND_PHONEENDCALL";

	bool GetPhoneStatus() { return m_bCallActive; }
	bool IsCallAccepted() { return m_bCallAccepted; }
	bool IsCallStarter() { return m_bCallStarter; }
	int GetCallAcceptedTime() { return m_iCallAcceptedTime; }
	int GetCallParty() { return m_iCallParty; }
	string GetCallPartyName() { return RL_LocalContacts.GetDisplayName(m_sCallPartyName); }

	void PlaceCall(int recipient, string recipientCharacterId) {
		m_bCallStarter = true;
		m_bCallAccepted = false;
		m_iCallParty = recipient;
		m_sCallPartyName = recipientCharacterId;
		m_iCallStartTime = System.GetUnixTime();
		Replication.BumpMe();
		Rpc(RpcAsk_PlaceCall, RL_Utils.GetPlayerId(), recipient);
		PlayCallSound(m_outgoingSound);
		GetGame().GetCallqueue().CallLater(MonitorCall, 1000, true);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PlaceCall(int sender, int recipient) {
		RL_Utils.LogRpcAsk("RpcAsk_PlaceCall", this);
		if (IsDeleted()) return;

		IEntity recipientEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(recipient);
		IEntity senderEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(sender);

		if (!recipientEntity || !senderEntity) {
			Rpc(RpcDo_CallFailed);
			return;
		}
		SCR_ChimeraCharacter recipientCharacter = SCR_ChimeraCharacter.Cast(recipientEntity);
		SCR_ChimeraCharacter senderCharacter = SCR_ChimeraCharacter.Cast(senderEntity);

		BaseRadioComponent radioComp = RL_RadioUtils.GetRadioComponent(recipientCharacter);
		if (!radioComp || !senderCharacter || !recipientCharacter || recipientCharacter.GetPhoneStatus()) {
			Rpc(RpcDo_CallFailed);
			return;
		}
		m_bCallActive = true;
		Replication.BumpMe();
		recipientCharacter.ReceiveCall(sender, senderCharacter.GetCharacterId());

		JsonSaveContext jsonData = new JsonSaveContext();
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		jsonData.WriteValue("callerId", senderCharacter.GetCharacterId());
		jsonData.WriteValue("recipientId", recipientCharacter.GetCharacterId());
		characterHelper.PlayerLog(senderCharacter.GetCharacterId(), "Phone Call", jsonData.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CallFailed() {
		if (RL_Utils.IsDedicatedServer()) return;
		ResetCallVars();
		StopCallSound();
		RL_Utils.Notify( "Your call could not be completed as dialed.", "PHONE", 5, RL_NotificationType.ERROR);
	}

	protected void ReceiveCall(int sender, string senderCharacterId) {
		m_bCallActive = true;
		Replication.BumpMe();
		Rpc(RpcDo_ReceiveCall, sender, senderCharacterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ReceiveCall(int sender, string senderCharacterId) {
		if (RL_Utils.IsDedicatedServer()) return;
		m_bCallAccepted = false;
		m_iCallParty = sender;
		m_sCallPartyName = senderCharacterId;
		m_iCallStartTime = System.GetUnixTime();

		RL_Utils.Notify(string.Format("%1 is calling you.", RL_LocalContacts.GetDisplayName(senderCharacterId)), "PHONE", 5, RL_NotificationType.PRIMARY);

		//MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_PhoneMenu);
		PlayCallSound(m_incomingSound);

		GetGame().GetCallqueue().CallLater(MonitorCall, 1000, true);
	}

	void AcceptCall() {
		if (m_iCallParty == 0) return;
		Print("AcceptCall" + m_iCallParty);
		m_bCallAccepted = true;
		m_iCallAcceptedTime = System.GetUnixTime();

		m_iCallFreq = 1000000 + (m_iCallParty * 1000);
		Print("AcceptCall SetPhoneFrequency " + m_iCallFreq);
		RL_RadioUtils.SetChannelActive(1);
		Rpc(RpcAsk_AcceptCall, m_iCallParty, RL_Utils.GetPlayerId());
		StopCallSound();
		RL_RadioUtils.SetPhoneTransceiverMute(this, false);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AcceptCall(int sender, int recipient) {
		RL_Utils.LogRpcAsk("RpcAsk_AcceptCall", this);
		if (IsDeleted()) return;
		string recipientCharacterId = RL_Utils.GetCharacterIdByPlayerId(recipient);
		int callFreq = 1000000 + (sender * 1000);
		RL_RadioUtils.SetPhoneFrequency(sender, callFreq);
		RL_RadioUtils.SetPhoneFrequency(recipient, callFreq);

		IEntity senderEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(sender);
		if (!senderEntity) return;
		SCR_ChimeraCharacter senderCharacter = SCR_ChimeraCharacter.Cast(senderEntity);
		if (!senderCharacter) return;

		senderCharacter.CallAccepted(recipient, recipientCharacterId);
	}

	protected void CallAccepted(int recipient, string recipientCharacterId) {
		Rpc(RpcDo_CallAccepted, recipient, recipientCharacterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CallAccepted(int recipient, string recipientCharacterId) {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify( string.Format("%1 accepted your call", RL_LocalContacts.GetDisplayName(recipientCharacterId)), "PHONE", 5, RL_NotificationType.SUCCESS);

		m_iCallParty = recipient;
		m_sCallPartyName = recipientCharacterId;
		m_bCallAccepted = true;
		m_iCallAcceptedTime = System.GetUnixTime();

		m_iCallFreq = 1000000 + (RL_Utils.GetPlayerId() * 1000);
		Print("RpcDo_CallAccepted SetPhoneFrequency " + m_iCallFreq);
		//RL_RadioUtils.SetPhoneFrequency(m_iCallFreq);
		RL_RadioUtils.SetChannelActive(1);
		StopCallSound();
		RL_RadioUtils.SetPhoneTransceiverMute(this, false);
	}

	void DenyCall() {
		Print("DenyCall");
		if (m_iCallParty == 0) return;
		Rpc(RpcAsk_DenyCall, m_iCallParty, RL_Utils.GetPlayerId());
		StopCallSound();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_DenyCall(int sender, int recipient) {
		RL_Utils.LogRpcAsk("RpcAsk_DenyCall", this);
		if (IsDeleted()) return;
		string recipientCharacterId = RL_Utils.GetCharacterIdByPlayerId(recipient);
		IEntity senderEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(sender);
		if (!senderEntity) return;
		SCR_ChimeraCharacter senderCharacter = SCR_ChimeraCharacter.Cast(senderEntity);
		if (!senderCharacter) return;
		senderCharacter.CallDenied(recipient, recipientCharacterId);
	}

	protected void CallDenied(int recipient, string recipientCharacterId) {
		Rpc(RpcDo_CallDenied, recipient, recipientCharacterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CallDenied(int recipient, string recipientCharacterId) {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("%1 denied your call", RL_LocalContacts.GetDisplayName(recipientCharacterId)), "PHONE", 5, RL_NotificationType.ERROR);
		ResetCallVars();
		PlayCallSound(m_endSound);
	}

	protected void ResetCallVars() {
		m_bCallStarter = false;
		m_bCallAccepted = false;
		m_iCallParty = 0;
		m_sCallPartyName = "";
		m_iCallStartTime = 0;
		m_iCallAcceptedTime = 0;
		RL_RadioUtils.SetPhoneTransceiverMute(this, true);
		if (m_iCallFreq != 0) RL_RadioUtils.SetChannelActive(0);
		m_iCallFreq = 0;
		Print("[CloseMenuDebug] RL_CallCharacter CloseMenuByPreset");
		GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.RL_PhoneMenu);
	}

	void EndCall() {
		if (m_iCallParty != 0) {
			Rpc(RpcAsk_EndCall, m_iCallParty);
			PlayCallSound(m_endSound);
		}
		ResetCallVars();
	}

	protected void ResetPhoneTransceiver() {
		RL_RadioUtils.SetPhoneTransceiverMute(this, true);
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager) return;
		int playerId = playerManager.GetPlayerIdFromControlledEntity(this);

		int callFreq = 1000000 + (playerId * 1000);
		RL_RadioUtils.SetFrequency(this, RL_RadioUtils.m_iPhoneChannel, callFreq);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_EndCall(int callParty) {
		RL_Utils.LogRpcAsk("RpcAsk_EndCall", this);
		if (IsDeleted()) return;
		m_bCallActive = false;
		Replication.BumpMe();
		IEntity partyEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(callParty);
		SCR_ChimeraCharacter partyCharacter = SCR_ChimeraCharacter.Cast(partyEntity);
		if (!partyEntity || !partyCharacter) return;
		partyCharacter.CallEnded();
		ResetPhoneTransceiver();
	}

	protected void CallEnded() {
		m_bCallActive = false;
		Replication.BumpMe();
		Rpc(RpcDo_CallEnded);
		ResetPhoneTransceiver();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CallEnded() {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify("Call ended", "PHONE", 5, RL_NotificationType.WARNING);
		ResetCallVars();
		PlayCallSound(m_endSound);
	}

	protected void PlayCallSound(string soundName) {
		StopCallSound();
		m_callSound = this.PlayCommonSoundLocally(soundName);
	}

	protected void StopCallSound() {
		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		soundManagerEntity.TerminateAudioSource(m_callSound);
	}

	protected void MonitorCall() {
		int maxCallingTime = 10;
		int currentUnixTime = System.GetUnixTime();

		bool alive = RL_MedicalUtils.IsAlive(this);
		if (m_iCallStartTime == 0 || (!IsCallAccepted() && ((currentUnixTime - m_iCallStartTime) > maxCallingTime)) || !alive ) {
			GetGame().GetCallqueue().Remove(MonitorCall);
			EndCall();
		}
	}
}
