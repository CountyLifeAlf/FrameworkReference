// Contact requests. No RPC here carries a contact name: the requester's label stays on their own
// client (RL_ContactRequestsClient) and only character IDs and request IDs cross the network.
modded class SCR_ChimeraCharacter
{
	protected static const int DIAL_COOLDOWN_MS = 1250;
	protected int m_iLastDialTick = -1;
	//! Console contact store reports accepted for this character entity
	protected int m_iContactStorageReports;

	// ---- Requester (local client) ----

	//! Asks targetCharacterId to share their number. The label is saved locally only if they accept.
	void RequestContact(string targetCharacterId, string label, RL_EContactSource type)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted())
			return;

		int token = RL_ContactRequestsClient.Get().AddOutgoing(targetCharacterId, label, type);
		if (token < 1)
		{
			RL_Utils.Notify("Wait for your other requests to be answered", "CONTACTS", 5, RL_NotificationType.ERROR);
			return;
		}

		Rpc(RpcAsk_RequestContact, targetCharacterId, type, token);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestContact(string targetCharacterId, int type, int clientToken)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RequestContact", this);
		if (IsDeleted() || !IsValidCharacter())
			return;

		RL_ContactRequestManager manager = RL_ContactRequestManager.GetInstance();
		if (!manager)
			return;

		string reason;
		int requestId = manager.TryCreate(this, targetCharacterId, type, reason);
		if (requestId < 1)
		{
			Rpc(RpcDo_ContactRequestFailed, clientToken, reason);
			return;
		}

		SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(targetCharacterId);
		if (target)
			target.SendContactRequestReceived(requestId, GetCharacterId(), type, RL_ContactRequestManager.GetExpirySeconds(type));

		Rpc(RpcDo_ContactRequestSent, clientToken, requestId, targetCharacterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestFailed(int clientToken, string reason)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().OnRequestFailed(clientToken, reason);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestSent(int clientToken, int requestId, string targetCharacterId)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().OnRequestSent(clientToken, requestId, targetCharacterId);
	}

	void SendContactRequestResult(int requestId, string targetCharacterId, bool accepted)
	{
		if (!Replication.IsServer())
			return;
		Rpc(RpcDo_ContactRequestResult, requestId, targetCharacterId, accepted);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestResult(int requestId, string targetCharacterId, bool accepted)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().OnRequestResult(requestId, targetCharacterId, accepted);
	}

	void SendContactRequestExpired(int requestId)
	{
		if (!Replication.IsServer())
			return;
		Rpc(RpcDo_ContactRequestExpired, requestId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestExpired(int requestId)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().OnRequestExpired(requestId);
	}

	// ---- Target (local client) ----

	void SendContactRequestReceived(int requestId, string requesterCharacterId, int type, int expiresInSeconds)
	{
		if (!Replication.IsServer())
			return;
		Rpc(RpcDo_ContactRequestReceived, requestId, requesterCharacterId, type, expiresInSeconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestReceived(int requestId, string requesterCharacterId, int type, int expiresInSeconds)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().AddIncoming(requestId, requesterCharacterId, type, expiresInSeconds);
	}

	void SendContactRequestWithdrawn(int requestId)
	{
		if (!Replication.IsServer())
			return;
		Rpc(RpcDo_ContactRequestWithdrawn, requestId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ContactRequestWithdrawn(int requestId)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_ContactRequestsClient.Get().RemoveIncoming(requestId);
	}

	void RespondContactRequest(int requestId, bool accept)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted())
			return;

		RL_ContactRequestsClient.Get().RemoveIncoming(requestId);
		Rpc(RpcAsk_RespondContactRequest, requestId, accept);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RespondContactRequest(int requestId, bool accept)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RespondContactRequest", this);
		if (IsDeleted() || !IsValidCharacter())
			return;

		RL_ContactRequestManager manager = RL_ContactRequestManager.GetInstance();
		if (!manager)
			return;

		string requesterId, targetId, reason;
		bool ok = manager.TryRespond(this, requestId, accept, requesterId, targetId, reason);

		SCR_ChimeraCharacter requester;
		if (!requesterId.IsEmpty())
			requester = RL_Utils.FindCharacterById(requesterId);

		if (!ok)
		{
			if (!reason.IsEmpty())
				Notify(reason, "CONTACTS", 5, RL_NotificationType.ERROR);
			if (requester)
				requester.SendContactRequestExpired(requestId);
			return;
		}

		if (requester)
			requester.SendContactRequestResult(requestId, targetId, accept);

		if (accept)
			Notify("Number shared", "CONTACTS", 5, RL_NotificationType.SUCCESS);
	}

	// ---- Console contact store trial ----

	//! Tells the server how many contacts the console store loaded (RL_LocalContacts) and, once per session, which file
	//! locations the console keeps (RL_ConsoleStorageProbe), so the trial can be read from the server log and the
	//! player logs. Counts and result bits only: no contact name or number is sent.
	void ReportContactStorage(int ownCount, int storedCount, int probe)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted())
			return;

		Rpc(RpcAsk_ReportContactStorage, ownCount, storedCount, probe);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ReportContactStorage(int ownCount, int storedCount, int probe)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ReportContactStorage", this);
		if (IsDeleted() || !IsValidCharacter())
			return;

		// Diagnostics only and nothing is granted, so past a few reports per character entity it is dropped quietly
		if (m_iContactStorageReports >= 5)
			return;
		m_iContactStorageReports++;

		ownCount = Math.ClampInt(ownCount, 0, 1000);
		storedCount = Math.ClampInt(storedCount, 0, 1000);
		// -1 = the probe already ran this session; 20 bits = 5 places x 4 checks
		if (probe < -1 || probe > 1048575)
			probe = -1;
		string probeText = RL_ConsoleStorageProbe.Describe(probe);

		PlatformKind platform = PlatformKind.NONE;
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (playerManager)
			platform = playerManager.GetPlatformKind(playerManager.GetPlayerIdFromControlledEntity(this));
		string platformName = typename.EnumToString(PlatformKind, platform);
		string characterId = GetCharacterId();

		Print("[RL_ContactStorage] cid=" + characterId + " platform=" + platformName + " store=tips own=" + ownCount.ToString() + " stored=" + storedCount.ToString() + " files: " + probeText);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (!characterHelper)
			return;

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("store", "tips");
		json.WriteValue("platform", platformName);
		json.WriteValue("own", ownCount);
		json.WriteValue("stored", storedCount);
		json.WriteValue("files", probeText);
		characterHelper.PlayerLog(characterId, "Contacts Storage", json.SaveToString());
	}

	// ---- Dial by number ----

	//! Calls a character by their number (character ID)
	void DialCharacter(string characterId)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted())
			return;

		if (!RL_ContactNameUtils.IsValidCharacterId(characterId) || characterId == GetCharacterId())
		{
			RL_Utils.Notify("Invalid number", "PHONE", 5, RL_NotificationType.ERROR);
			return;
		}

		Rpc(RpcAsk_ResolveDial, characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ResolveDial(string characterId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ResolveDial", this);
		if (IsDeleted() || !IsValidCharacter())
			return;

		int now = System.GetTickCount();
		if (m_iLastDialTick != -1 && now - m_iLastDialTick < DIAL_COOLDOWN_MS)
			return;
		m_iLastDialTick = now;

		if (!RL_ContactNameUtils.IsValidCharacterId(characterId) || characterId == GetCharacterId())
			return;

		int playerId;
		SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(characterId);
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (target && playerManager)
			playerId = playerManager.GetPlayerIdFromControlledEntity(target);

		Rpc(RpcDo_DialResolved, characterId, playerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DialResolved(string characterId, int playerId)
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		if (playerId < 1)
		{
			RL_Utils.Notify("Your call could not be completed as dialed.", "PHONE", 5, RL_NotificationType.ERROR);
			return;
		}

		BaseRadioComponent radioComp = RL_RadioUtils.GetRadioComponent(this);
		if (!radioComp)
		{
			RL_Utils.Notify("You need a radio to call", "PHONE", 5, RL_NotificationType.ERROR);
			return;
		}

		// Same as calling from the contact list: the phone reopens on the call screen
		PlaceCall(playerId, characterId);
		GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.RL_PhoneMenu);
	}
}
