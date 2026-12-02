enum RL_EPlateBendingOperation
{
	PRESS,
	QUOTE,
	EXCHANGE
}

modded class SCR_ChimeraCharacter
{
	protected Widget m_wPlateBendingProgress;
	//! Server-only identity of the current plate-bending session; 0 when none. Not persisted.
	protected int m_iPlateBendingLifetime;

	void SetPlateBendingLifetime(int lifetime) { m_iPlateBendingLifetime = lifetime; }
	bool MatchesPlateBendingLifetime(int lifetime) { return lifetime > 0 && m_iPlateBendingLifetime == lifetime; }

	//! Called from the controller's OnDelete while the character is still valid.
	void CleanupPlateBending()
	{
		if (m_iPlateBendingLifetime > 0)
		{
			RL_PrisonPlateBendingManager.GetInstance().Forget(GetCharacterId(), m_iPlateBendingLifetime);
			m_iPlateBendingLifetime = 0;
		}
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud && m_wPlateBendingProgress) hud.OnProgressBarComplete(m_wPlateBendingProgress);
		m_wPlateBendingProgress = null;
	}

	void AskPlateBending(IEntity target, RL_EPlateBendingOperation operation, int value = 0)
	{
		if (!RL_PrisonPlateBendingManager.Enabled() || !target || RL_Utils.GetLocalCharacter() != this) return;
		RplId id = EPF_NetworkUtils.GetRplId(target);
		if (Replication.IsServer()) RpcAsk_PlateBending(id, operation, value);
		else Rpc(RpcAsk_PlateBending, id, operation, value);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PlateBending(RplId targetId, int operation, int value)
	{
		if (!Replication.IsServer() || !RL_PrisonPlateBendingManager.Enabled() || IsDeleted()) return;
		IEntity target = EPF_NetworkUtils.FindEntityByRplId(targetId);
		if (!target) return;
		RL_PrisonPlateBendingManager manager = RL_PrisonPlateBendingManager.GetInstance();
		switch (operation)
		{
			case RL_EPlateBendingOperation.PRESS: manager.TogglePress(this, target); break;
			case RL_EPlateBendingOperation.QUOTE: manager.Quote(this, target); break;
			case RL_EPlateBendingOperation.EXCHANGE: manager.Exchange(this, target, value); break;
		}
	}

	void PlateBendingNotify(string message)
	{
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_PlateBendingNotify(message);
		else Rpc(RpcDo_PlateBendingNotify, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PlateBendingNotify(string message)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		if (RL_Hud.GetCurrentInstance()) RL_Utils.Notify(message, "PRISON WORK", 6, RL_NotificationType.PRIMARY);
		else SCR_HintManagerComponent.ShowCustomHint(message, "Prison work", 6);
	}

	void PlateBendingProgress(int milliseconds)
	{
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_PlateBendingProgress(milliseconds);
		else Rpc(RpcDo_PlateBendingProgress, milliseconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PlateBendingProgress(int milliseconds)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud && m_wPlateBendingProgress) hud.OnProgressBarComplete(m_wPlateBendingProgress);
		m_wPlateBendingProgress = null;
		if (milliseconds > 0 && hud) m_wPlateBendingProgress = hud.CreateActionProgressBar("Pressing blank plate", milliseconds);
		if (milliseconds > 0 && !hud) SCR_HintManagerComponent.ShowCustomHint(string.Format("Pressing one blank plate (%1). Interact again to stop.", RL_PrisonPlateBendingManager.CycleText()), "Plate press", 10);
	}

	//! Server only. nearby: world sound heard around the character; otherwise only the owner hears it.
	void PlateBendingSound(string soundName, bool nearby)
	{
		if (!Replication.IsServer()) return;
		// A hosting player does not receive its own owner/broadcast RPCs.
		bool local = RL_Utils.GetLocalCharacter() == this;
		if (nearby) PlayCommonSoundWorld(soundName);
		else if (!local) PlayCommonSoundOwner(soundName);
		if (local) PlayCommonSoundLocally(soundName);
	}

	void PlateBendingQuote(RplId shop, int quote, int blanks, int silver, int golden, int wardens, int minutes)
	{
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_PlateBendingQuote(shop, quote, blanks, silver, golden, wardens, minutes);
		else Rpc(RpcDo_PlateBendingQuote, shop, quote, blanks, silver, golden, wardens, minutes);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PlateBendingQuote(RplId shop, int quote, int blanks, int silver, int golden, int wardens, int minutes)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (!IsValidCharacter() || GetJailTime() <= 0 || RL_Utils.GetLocalCharacter() != this) return;
		RL_PlateExchangeMenu menu = RL_PlateExchangeMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_PlateExchangeMenu));
		if (menu) menu.Configure(shop, quote, blanks, silver, golden, wardens, minutes);
	}
}

class RL_PrisonPlateBendingAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, "What this interaction does", enums: ParamEnumArray.FromEnum(RL_EPlateBendingOperation))]
	protected RL_EPlateBendingOperation m_iOperation;

	override bool CanBeShownScript(IEntity user)
	{
		return RL_PrisonPlateBendingManager.Enabled() && SCR_ChimeraCharacter.Cast(user) != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!RL_PrisonPlateBendingManager.Enabled()) return false;
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(user);
		if (!actor) return false;
		if (actor.GetJailTime() <= 0)
		{
			SetCannotPerformReason("You must be serving a prison sentence.");
			return false;
		}
		return RL_PrisonPlateBendingManager.Available(actor, GetOwner());
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (actor && CanBePerformedScript(pUserEntity)) actor.AskPlateBending(pOwnerEntity, m_iOperation);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_iOperation == RL_EPlateBendingOperation.PRESS) outName = "Start / stop pressing blank plates";
		else outName = "Open plate exchange";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character) character.CleanupPlateBending();
		super.OnDelete(owner);
	}
}
