// MDT RPCs for RL_MdtMenu. Police only. A refresh returns the board plus the dispatch list in one owner RPC; a board
// action returns the board alone. RL_MdtService checks every rule and holds the state.
modded class SCR_ChimeraCharacter
{
	protected static const int MDT_ACTION_COOLDOWN_MS = 400;   // refresh: RL_ListThrottle (3 s, deferred)
	protected static const int MDT_TEXT_MAX = 256;

	protected RL_MdtMenu m_MdtMenu;       // client, owner only
	protected int m_iLastMdtActionTick;   // server

	//------------------------------------------------------------------------------------------------
	void RequestMdtRefresh(RL_MdtMenu menu)
	{
		m_MdtMenu = menu;
		Rpc(RpcAsk_MdtRefresh, RL_ListCache.KnownMdtHash());
	}

	void RequestMdtAction(RL_MdtMenu menu, RL_EMdtAction action, int param, string title = "", string details = "")
	{
		m_MdtMenu = menu;
		Rpc(RpcAsk_MdtAction, action, param, title, details);
	}

	//! knownHash: hash of the board + calls this client already holds (0 = none); see RL_ListCache.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtRefresh(int knownHash)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtRefresh", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this)) {
			Print("RpcAsk_MdtRefresh refused, not police " + GetCharacterId());
			return;
		}

		RL_ListCache.ServerSetKnown(this, "mdt", knownHash);
		if (!RL_ListThrottle.Allow(this, RL_EListKind.MDT))
			return;
		RL_MdtService.GetInstance().Refresh(this);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtAction(RL_EMdtAction action, int param, string title, string details)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtAction", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this)) {
			Print("RpcAsk_MdtAction refused, not police " + GetCharacterId());
			return;
		}
		if (action < RL_EMdtAction.ASSUME_LVSO || action > RL_EMdtAction.INCIDENT_NOTE)
			return;
		if (title.Length() > MDT_TEXT_MAX || details.Length() > MDT_TEXT_MAX)
			return;

		int now = System.GetTickCount();
		if (m_iLastMdtActionTick != 0 && now - m_iLastMdtActionTick < MDT_ACTION_COOLDOWN_MS)
			return;
		m_iLastMdtActionTick = now;

		RL_MdtService.GetInstance().HandleAction(this, action, param, title, details);
	}

	//------------------------------------------------------------------------------------------------
	//! A refresh (board + calls) is skipped with "unchanged" when the client already holds exactly that snapshot.
	//! A board-only push after a board action always goes out.
	void ServerSendMdtSnapshot(string board, bool hasDispatch, bool dispatchOk, string dispatch)
	{
		if (!Replication.IsServer())
			return;
		if (hasDispatch && RL_ListCache.ServerUnchanged(this, "mdt", RL_ListCache.MdtPayload(board, dispatchOk, dispatch)))
		{
			Rpc(RpcDo_MdtUnchanged);
			return;
		}
		if (!hasDispatch)
			RL_ListCache.ServerSetKnown(this, "mdt", 0);	// the client's board + calls pair is now mixed; resend in full next time
		Rpc(RpcDo_MdtSnapshot, board, hasDispatch, dispatchOk, dispatch);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MdtSnapshot(string board, bool hasDispatch, bool dispatchOk, string dispatch)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (hasDispatch)
			RL_ListCache.StoreMdt(board, dispatchOk, dispatch);
		else
			RL_ListCache.Forget("mdt.board");
		if (IsDeleted() || !m_MdtMenu)
			return;
		m_MdtMenu.ApplySnapshot(board, hasDispatch, dispatchOk, dispatch);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MdtUnchanged()
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (IsDeleted() || !m_MdtMenu)
			return;
		m_MdtMenu.ApplySnapshot(RL_ListCache.Get("mdt.board"), true, RL_ListCache.Get("mdt.ok") == "1", RL_ListCache.Get("mdt.dispatch"));
	}
}
