// Dispatch RPCs for RL_DispatchMenu. Only police, EMS, DPW and Government may use them, and the responder is always the
// caller (the old client-supplied player id is gone). REST results come back through RL_DispatchService.
modded class SCR_ChimeraCharacter
{
	protected static const int DISPATCH_COOLDOWN_MS = 1000;

	protected RL_DispatchMenu m_DispatchMenu; // client, owner only
	protected int m_iLastDispatchTick;        // server

	//------------------------------------------------------------------------------------------------
	void RequestDispatches(RL_DispatchMenu menu)
	{
		m_DispatchMenu = menu;
		Rpc(RpcAsk_GetActiveEmergencies, RL_ListCache.KnownHash("dispatch"));
	}

	//! knownHash: hash of the list this client already holds (0 = none); see RL_ListCache.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GetActiveEmergencies(int knownHash)
	{
		RL_Utils.LogRpcAsk("RpcAsk_GetActiveEmergencies", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_DispatchService.CanUseDispatch(this)) {
			Print("RpcAsk_GetActiveEmergencies refused, no dispatch job " + GetCharacterId());
			return;
		}
		RL_ListCache.ServerSetKnown(this, "dispatch", knownHash);
		if (!RL_ListThrottle.Allow(this, RL_EListKind.DISPATCH))
			return;
		RL_DispatchService.GetInstance().List(this);
	}

	//! Sends this player's job's calls only, or "unchanged" when they already hold exactly that list.
	void ServerSendDispatches(bool success, string results)
	{
		if (!Replication.IsServer()) return;
		if (!success)
		{
			RL_ListCache.ServerSetKnown(this, "dispatch", 0);
			Rpc(RpcDo_Dispatches, false, string.Empty);
			return;
		}
		string payload = RL_DispatchService.TrimForJob(results, RL_DispatchService.GetDispatchType(this));
		if (RL_ListCache.ServerUnchanged(this, "dispatch", payload))
		{
			Rpc(RpcDo_DispatchesUnchanged);
			return;
		}
		Rpc(RpcDo_Dispatches, true, payload);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Dispatches(bool success, string results)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (success)
			RL_ListCache.Store("dispatch", results);
		else
			RL_ListCache.Forget("dispatch");
		ShowDispatches(success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DispatchesUnchanged()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		ShowDispatches(true, RL_ListCache.Get("dispatch"));
	}

	protected void ShowDispatches(bool success, string results)
	{
		if (IsDeleted() || !m_DispatchMenu) return;

		array<ref RL_DispatchData> calls = {};
		if (success)
		{
			JsonLoadContext loadContext = new JsonLoadContext();
			if (loadContext.LoadFromString(results))
				loadContext.ReadValue("data", calls);
		}
		m_DispatchMenu.FillCalls(success, calls);
	}

	//------------------------------------------------------------------------------------------------
	void RespondToEmergency(RL_DispatchMenu menu, int emergencyId)
	{
		m_DispatchMenu = menu;
		Rpc(RpcAsk_RespondToEmergency, emergencyId);
	}

	void UnrespondToEmergency(RL_DispatchMenu menu, int emergencyId)
	{
		m_DispatchMenu = menu;
		Rpc(RpcAsk_UnrespondToEmergency, emergencyId);
	}

	void ResolveEmergency(RL_DispatchMenu menu, int emergencyId)
	{
		m_DispatchMenu = menu;
		Rpc(RpcAsk_ResolveEmergency, emergencyId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RespondToEmergency(int emergencyId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RespondToEmergency", this);
		if (!ServerCanActOnDispatch("RpcAsk_RespondToEmergency", emergencyId))
			return;
		RL_DispatchService.GetInstance().Respond(this, emergencyId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_UnrespondToEmergency(int emergencyId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_UnrespondToEmergency", this);
		if (!ServerCanActOnDispatch("RpcAsk_UnrespondToEmergency", emergencyId))
			return;
		RL_DispatchService.GetInstance().Unrespond(this, emergencyId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ResolveEmergency(int emergencyId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ResolveEmergency", this);
		if (!ServerCanActOnDispatch("RpcAsk_ResolveEmergency", emergencyId))
			return;
		RL_DispatchService.GetInstance().Resolve(this, emergencyId);
	}

	protected bool ServerCanActOnDispatch(string rpcName, int emergencyId)
	{
		if (!Replication.IsServer() || IsDeleted())
			return false;
		if (!RL_DispatchService.CanUseDispatch(this)) {
			Print(rpcName + " refused, no dispatch job " + GetCharacterId());
			return false;
		}
		if (emergencyId < 1)
			return false;

		int now = System.GetTickCount();
		if (m_iLastDispatchTick != 0 && now - m_iLastDispatchTick < DISPATCH_COOLDOWN_MS)
			return false;
		m_iLastDispatchTick = now;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void ServerSendDispatchResult(bool success, RL_EDispatchAction action, bool tow)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_DispatchResult, success, action, tow);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DispatchResult(bool success, RL_EDispatchAction action, bool tow)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;

		string what = "Emergency";
		if (tow)
			what = "Tow Order";

		switch (action)
		{
			case RL_EDispatchAction.RESPOND:
			{
				if (success)
					RL_Utils.Notify("Marked as responding", "DISPATCH", 5, RL_NotificationType.SUCCESS);
				else
					RL_Utils.Notify("Failed to respond, someone else may already be responding", "DISPATCH", 5, RL_NotificationType.ERROR);
				break;
			}
			case RL_EDispatchAction.UNRESPOND:
			{
				if (success)
					RL_Utils.Notify("Response cancelled", "DISPATCH", 5, RL_NotificationType.SUCCESS);
				else
					RL_Utils.Notify("Failed to cancel response", "DISPATCH", 5, RL_NotificationType.ERROR);
				break;
			}
			case RL_EDispatchAction.RESOLVE:
			{
				if (success)
					RL_Utils.Notify(what + " resolved", "DISPATCH", 5, RL_NotificationType.SUCCESS);
				else
					RL_Utils.Notify("Failed to resolve " + what, "DISPATCH", 5, RL_NotificationType.ERROR);
				break;
			}
		}

		if (m_DispatchMenu)
			m_DispatchMenu.OnDispatchResult(success, action);
	}
}
