modded class SCR_ChimeraCharacter { 
	protected ref RL_TextWidget m_textWidget;

	// START GET LAST TEXTS 
	void GetLastTexts(RL_TextWidget textWidget) {
		m_textWidget = textWidget;
		Rpc(RpcAsk_GetLastTexts);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GetLastTexts() {
		RL_Utils.LogRpcAsk("RpcAsk_GetLastTexts", this);
		if (IsDeleted()) return;
		RL_TextsDbHelper textHelper = RL_TextsDbHelper.GetInstance();
		textHelper.GetLastTexts(GetCharacterId(), this, "GetLastTextsCallback");
	}

	void GetLastTextsCallback(bool success, string results) {
		Print("GetLastTextsCallback");
		if (IsDeleted()) return;
		Rpc(RpcDo_GetLastTextsCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetLastTextsCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		array<ref RL_TextData> castedResults;
		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
		loadContext.ReadValue("data", castedResults);

		Print("RpcDo_GetLastTextsCallback");
		Print(castedResults);
		if (m_textWidget) m_textWidget.FillLastTexts(success, castedResults);
	}

	// START SINGLE CONVERSATION
	void GetConversation(RL_TextWidget textWidget, string partyId) {
		m_textWidget = textWidget;
		Rpc(RpcAsk_GetConversation, partyId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GetConversation(string partyId) {
		RL_Utils.LogRpcAsk("RpcAsk_GetConversation", this);
		if (IsDeleted()) return;
		RL_TextsDbHelper textHelper = RL_TextsDbHelper.GetInstance();
		textHelper.GetConversation(GetCharacterId(), partyId, this, "GetConversationCallback");
	}

	void GetConversationCallback(bool success, string results) {
		Print("GetConversationCallback");
		if (IsDeleted()) return;
		Rpc(RpcDo_GetConversationCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetConversationCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		array<ref RL_TextData> castedResults;
		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
		if (!loadContext) return;
		loadContext.ReadValue("data", castedResults);
		if (!castedResults) return;

		if(m_textWidget) m_textWidget.FillConversation(success, castedResults);
	}

	// START SEND TEXT
	void SendText(RL_TextWidget textWidget, string receiver, string content) {
		m_textWidget = textWidget;
		Rpc(RpcAsk_SendText, receiver, content);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SendText(string receiver, string content) {
		RL_Utils.LogRpcAsk("RpcAsk_SendText", this);
		if (IsDeleted()) return;
		if (content.Length() > 256) {
			Print("RpcAsk_SendText content limit cid=" + GetCharacterId());
			return;
		}

		RL_TextsDbHelper textHelper = RL_TextsDbHelper.GetInstance();
		if (textHelper) textHelper.SendText(GetCharacterId(), receiver, content, this, "SendTextCallback");

		SCR_ChimeraCharacter receiverCharacter = RL_Utils.FindCharacterById(receiver);
		// The receiver shows the sender by their contact name or number, never the real name
		if (receiverCharacter) receiverCharacter.NotifyText(string.Empty, content, GetCharacterId());
	}

	void SendTextCallback(bool success, string results) {
		Print("SendTextCallback");
		if (IsDeleted()) return;
		Rpc(RpcDo_SendTextCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SendTextCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (!success) {
			RL_Utils.Notify("Something went wrong, failed to send text.", "PHONE", 5, RL_NotificationType.ERROR);
			return;
		}

		if(m_textWidget) m_textWidget.OnSendCallback();
	}

	void NotifyText(string senderName, string content, string senderCharacterID) {
		Rpc(RpcDo_NotifyText, senderName, content, senderCharacterID);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_NotifyText(string senderName, string content, string senderCharacterID) {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("%1: %2", RL_LocalContacts.GetDisplayName(senderCharacterID), content), "TEXT");
		if (m_textWidget) m_textWidget.RefreshTextIfVisible(senderCharacterID);
	}
}
