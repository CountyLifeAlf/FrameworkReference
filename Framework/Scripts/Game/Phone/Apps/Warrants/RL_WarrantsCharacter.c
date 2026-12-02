// Warrant RPCs for RL_WarrantsMenu. The server checks charging permission (police / Justices) on every request
// and validates what a client sends; REST results come back through RL_WarrantsService and are relayed here.
modded class SCR_ChimeraCharacter
{
	static const int WARRANT_REASON_MAX = 200;
	static const int WARRANT_NOTES_MAX = 1000;
	protected static const int WARRANT_COOLDOWN_MS = 3000;
	protected static const int WARRANT_DELETE_COOLDOWN_MS = 2000;
	protected int m_iLastWarrantDeleteTick;   // server

	protected RL_WarrantsMenu m_WarrantsMenu; // client, owner only
	protected int m_iLastWarrantTick;          // server

	//------------------------------------------------------------------------------------------------
	// List
	//------------------------------------------------------------------------------------------------
	void RequestWarrants(RL_WarrantsMenu menu)
	{
		m_WarrantsMenu = menu;
		Rpc(RpcAsk_GetAllWarrants, RL_ListCache.KnownHash("warrants"));
	}

	//! knownHash: hash of the warrant list this client already holds (0 = none); see RL_ListCache.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GetAllWarrants(int knownHash)
	{
		RL_Utils.LogRpcAsk("RpcAsk_GetAllWarrants", this);
		if (IsDeleted()) return;

		if (!RL_ChargeRules.CanCharge(this)) {
			Print("RpcAsk_GetAllWarrants refused, not authorised " + GetCharacterId());
			return;
		}
		RL_ListCache.ServerSetKnown(this, "warrants", knownHash);
		if (!RL_ListThrottle.Allow(this, RL_EListKind.WARRANTS))
			return;

		RL_WarrantsService.GetInstance().List(this);
	}

	//! The full active list (warrants are not capped), or "unchanged" when the client already holds exactly it.
	void ServerSendWarrants(bool success, string results)
	{
		if (!Replication.IsServer()) return;
		if (!success)
		{
			RL_ListCache.ServerSetKnown(this, "warrants", 0);
			Rpc(RpcDo_Warrants, false, string.Empty);
			return;
		}
		if (RL_ListCache.ServerUnchanged(this, "warrants", results))
		{
			Rpc(RpcDo_WarrantsUnchanged);
			return;
		}
		Rpc(RpcDo_Warrants, true, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Warrants(bool success, string results)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (success)
			RL_ListCache.Store("warrants", results);
		else
			RL_ListCache.Forget("warrants");
		ShowWarrants(success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WarrantsUnchanged()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		ShowWarrants(true, RL_ListCache.Get("warrants"));
	}

	protected void ShowWarrants(bool success, string results)
	{
		if (IsDeleted() || !m_WarrantsMenu) return;

		array<ref RL_WarrantData> warrants = {};
		if (success)
		{
			JsonLoadContext loadContext = new JsonLoadContext();
			if (loadContext.LoadFromString(results))
				loadContext.ReadValue("data", warrants);
		}
		m_WarrantsMenu.FillWarrants(success, warrants);
	}

	//------------------------------------------------------------------------------------------------
	// Issue
	//------------------------------------------------------------------------------------------------
	void IssueWarrant(RL_WarrantsMenu menu, int suspectPlayerId, int crimeId, string reason, string notes)
	{
		m_WarrantsMenu = menu;
		Rpc(RpcAsk_IssueWarrant, suspectPlayerId, crimeId, reason, notes);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_IssueWarrant(int suspectPlayerId, int crimeId, string reason, string notes)
	{
		RL_Utils.LogRpcAsk("RpcAsk_IssueWarrant", this);
		if (IsDeleted()) return;

		if (!RL_ChargeRules.CanCharge(this)) {
			Print("RpcAsk_IssueWarrant refused, not authorised " + GetCharacterId());
			return;
		}

		SCR_ChimeraCharacter suspectCharacter = SCR_ChimeraCharacter.Cast(SCR_PossessingManagerComponent.GetPlayerMainEntity(suspectPlayerId));
		string problem;
		RL_CrimeData crime = RL_CrimeLaws.GetById(crimeId);
		string cleanReason = reason.Trim();

		if (!suspectCharacter || suspectCharacter.IsDeleted())
			problem = "That person is no longer available.";
		else if (suspectCharacter == this)
			problem = "You cannot issue a warrant for yourself.";
		else if (!crime || !crime.IsStatute())
			problem = "Select a charge from the Code of Laws.";
		else if (cleanReason.IsEmpty())
			problem = "Enter a reason for the warrant.";
		else if (cleanReason.Length() > WARRANT_REASON_MAX || notes.Length() > WARRANT_NOTES_MAX)
			problem = "The warrant text is too long.";
		else if (m_iLastWarrantTick != 0 && System.GetTickCount() - m_iLastWarrantTick < WARRANT_COOLDOWN_MS)
			problem = "Wait a moment before issuing another warrant.";

		if (!problem.IsEmpty()) {
			Print(string.Format("RpcAsk_IssueWarrant refused cop=%1 crime=%2: %3", GetCharacterId(), crimeId, problem));
			ServerSendWarrantResult(false, "", problem);
			return;
		}

		m_iLastWarrantTick = System.GetTickCount();
		RL_WarrantsService.GetInstance().Issue(this, suspectCharacter, crimeId, RL_WarrantData.ComposeDetails(cleanReason, notes));
	}

	//------------------------------------------------------------------------------------------------
	// Delete
	//------------------------------------------------------------------------------------------------
	void DeleteWarrant(RL_WarrantsMenu menu, int warrantId)
	{
		m_WarrantsMenu = menu;
		Rpc(RpcAsk_DeleteWarrant, warrantId);
	}

	// The deleting officer is always the caller; the old client-supplied player id is gone.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_DeleteWarrant(int warrantId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_DeleteWarrant", this);
		if (IsDeleted()) return;

		if (!RL_ChargeRules.CanCharge(this)) {
			Print("RpcAsk_DeleteWarrant refused, not authorised " + GetCharacterId());
			return;
		}
		if (warrantId < 1) return;
		int now = System.GetTickCount();
		if (m_iLastWarrantDeleteTick != 0 && now - m_iLastWarrantDeleteTick >= 0 && now - m_iLastWarrantDeleteTick < WARRANT_DELETE_COOLDOWN_MS) {
			Notify("Wait a moment before deleting another warrant.", "WARRANTS", 5, RL_NotificationType.ERROR);
			return;
		}
		m_iLastWarrantDeleteTick = now;

		RL_WarrantsService.GetInstance().Delete(this, warrantId);
	}

	//------------------------------------------------------------------------------------------------
	void ServerSendWarrantResult(bool success, string successText, string failureText)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_WarrantResult, success, successText, failureText);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WarrantResult(bool success, string successText, string failureText)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;

		if (success)
			RL_Utils.Notify(successText, "WARRANTS", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify(failureText, "WARRANTS", 5, RL_NotificationType.ERROR);

		if (m_WarrantsMenu)
			m_WarrantsMenu.OnWarrantResult(success);
	}
}
