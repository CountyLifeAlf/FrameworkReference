//! Government Services request RPC. The client sends dropdown indexes and an optional note; the server checks them,
//! rebuilds the message, notifies every on-duty Government employee and logs a "gov" dispatch call (no map marker)
//! that they answer from their Dispatch app.
modded class SCR_ChimeraCharacter
{
	// Server: last accepted request. Dies with the character.
	protected int m_iGovRequestTick;

	// Owner client: the Government Services app showing (notices go to it instead of the notification feed).
	protected ref ScriptInvoker m_OnGovServicesNotice;
	protected bool m_bGovServicesAppOpen;

	//------------------------------------------------------------------------------------------------
	//! Owner client: (bool ok, string message) after a request.
	ScriptInvoker GetOnGovServicesNotice()
	{
		if (!m_OnGovServicesNotice) m_OnGovServicesNotice = new ScriptInvoker();
		return m_OnGovServicesNotice;
	}

	//------------------------------------------------------------------------------------------------
	void SetGovServicesAppOpen(bool open)
	{
		m_bGovServicesAppOpen = open;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: indexes into the RL_GovServicesRules tables.
	void RequestGovService(int type, int about, int when, int where, int people, string note)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_GovServiceRequest, type, about, when, where, people, note);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GovServiceRequest(int type, int about, int when, int where, int people, string note)
	{
		RL_Utils.LogRpcAsk("RpcAsk_GovServiceRequest", this);
		if (IsDeleted() || !IsValidCharacter()) return;

		int now = System.GetTickCount();
		if (m_iGovRequestTick != 0 && now - m_iGovRequestTick < RL_GovServicesRules.REQUEST_COOLDOWN_MS)
		{
			int seconds = (RL_GovServicesRules.REQUEST_COOLDOWN_MS - (now - m_iGovRequestTick)) / 1000 + 1;
			SendGovServicesNotice(false, "You just sent a request. Try again in " + seconds + " s.");
			return;
		}

		// The app only sends indexes from its own dropdowns; a long or filtered note is a legit refusal.
		note = RL_MarketplaceRules.Clean(note, 100000);
		string problem = RL_GovServicesRules.GetProblem(type, about, when, where, people, note);
		if (!problem.IsEmpty())
		{
			SendGovServicesNotice(false, problem);
			return;
		}
		m_iGovRequestTick = now;

		string callerName = GetCharacterName();
		string message = RL_GovServicesRules.BuildMessage(type, about, when, where, people, note, callerName, GetCharacterId());
		string title = RL_GovServicesRules.Title(type);

		int notified;
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters)
		{
			if (!character || character.IsDeleted() || !character.IsGovernment()) continue;
			character.PlayCommonSoundOwner("SOUND_DISPATCHPTT");
			character.Notify(message, title, 10, RL_NotificationType.PRIMARY);
			notified++;
		}

		RL_DispatchDbHelper.GetInstance().CreateEmergency(RL_GovServicesRules.DISPATCH_TYPE, RL_GovServicesRules.Category(type), GetCharacterId().ToInt(), callerName, message, title, GetOrigin(), 0, RL_GovServicesRules.AUTO_RESOLVE_S);
		Print("[RL_GovServicesCharacter] Request cid=" + GetCharacterId() + " type=" + type + " notified=" + notified);

		if (notified == 0)
			SendGovServicesNotice(true, "Request sent. No government employees are on duty right now; it stays open for 30 minutes.");
		else if (notified == 1)
			SendGovServicesNotice(true, "Request sent to 1 government employee. You'll be told when someone responds.");
		else
			SendGovServicesNotice(true, "Request sent to " + notified + " government employees. You'll be told when someone responds.");
	}

	//------------------------------------------------------------------------------------------------
	protected void SendGovServicesNotice(bool ok, string message)
	{
		Rpc(RpcDo_GovServicesNotice, ok, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GovServicesNotice(bool ok, string message)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_bGovServicesAppOpen && m_OnGovServicesNotice)
		{
			m_OnGovServicesNotice.Invoke(ok, message);
			return;
		}

		int type = RL_NotificationType.ERROR;
		if (ok) type = RL_NotificationType.SUCCESS;
		RL_Utils.Notify(message, RL_GovServicesRules.NOTIFY_TITLE, 6, type);
	}
}
