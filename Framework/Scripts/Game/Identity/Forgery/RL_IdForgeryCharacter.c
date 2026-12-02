modded class SCR_ChimeraCharacter
{
	protected Widget m_wIdForgeryProgress;
	//! Server-only identity of the current forging job; 0 when none. Not persisted.
	protected int m_iIdForgeryLifetime;
	//! Owner client: a forging job is running (set by the server's progress RPC). UX only; the server enforces one job.
	protected bool m_bIdForgingLocal;

	void SetIdForgeryLifetime(int lifetime) { m_iIdForgeryLifetime = lifetime; }
	bool MatchesIdForgeryLifetime(int lifetime) { return lifetime > 0 && m_iIdForgeryLifetime == lifetime; }
	bool IsForgingIdLocal() { return m_bIdForgingLocal; }

	//! Called from the controller's OnDelete while the character is still valid
	void CleanupIdForgery()
	{
		if (m_iIdForgeryLifetime > 0)
		{
			RL_IdForgeryManager.GetInstance().Forget(GetCharacterId(), m_iIdForgeryLifetime);
			m_iIdForgeryLifetime = 0;
		}
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud && m_wIdForgeryProgress) hud.OnProgressBarComplete(m_wIdForgeryProgress);
		m_wIdForgeryProgress = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: submit the forge dialog. Strings are bounded here and validated again on the server.
	void RequestForgeId(IEntity kit, string firstName, string lastName, string cardNumber, string licenses)
	{
		if (!kit || RL_Utils.GetLocalCharacter() != this) return;
		RplId kitId = EPF_NetworkUtils.GetRplId(kit);
		if (Replication.IsServer()) RpcAsk_ForgeId(kitId, firstName, lastName, cardNumber, licenses);
		else Rpc(RpcAsk_ForgeId, kitId, firstName, lastName, cardNumber, licenses);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ForgeId(RplId kitId, string firstName, string lastName, string cardNumber, string licenses)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ForgeId", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		// Bound everything before any parsing; longer input cannot be valid anyway
		if (firstName.Length() > RL_IdForgeryRules.NAME_MAX || lastName.Length() > RL_IdForgeryRules.NAME_MAX) return;
		if (cardNumber.Length() > RL_IdForgeryRules.CARD_NUMBER_MAX + 2 || licenses.Length() > 64) return;
		RL_IdForgeryManager.GetInstance().Start(this, kitId, firstName, lastName, cardNumber, licenses);
	}

	//------------------------------------------------------------------------------------------------
	void IdForgeryNotify(string message, int type)
	{
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_IdForgeryNotify(message, type);
		else Rpc(RpcDo_IdForgeryNotify, message, type);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_IdForgeryNotify(string message, int type)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		RL_Utils.Notify(message, "FORGERY", 5, type);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: show (milliseconds > 0) or clear (0) the owner's forging progress bar
	void IdForgeryProgress(int milliseconds)
	{
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_IdForgeryProgress(milliseconds);
		else Rpc(RpcDo_IdForgeryProgress, milliseconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_IdForgeryProgress(int milliseconds)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		m_bIdForgingLocal = milliseconds > 0;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud && m_wIdForgeryProgress) hud.OnProgressBarComplete(m_wIdForgeryProgress);
		m_wIdForgeryProgress = null;
		if (milliseconds > 0 && hud) m_wIdForgeryProgress = hud.CreateActionProgressBar("Forging ID", milliseconds);
	}
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character) character.CleanupIdForgery();
		super.OnDelete(owner);
	}
}
