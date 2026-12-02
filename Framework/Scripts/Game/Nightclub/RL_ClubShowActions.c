modded class SCR_ChimeraCharacter
{
	void RequestClubShow(IEntity controller, int command)
	{
		if (!controller || controller.IsDeleted() || IsDeleted())
			return;
		RplId id = EPF_NetworkUtils.GetRplId(controller);
		if (id.IsValid())
			Rpc(RpcAsk_ClubShow, id, command);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ClubShow(RplId targetId, int command)
	{
		if (!Replication.IsServer() || IsDeleted() || !RL_Utils.CanPerformAction(this))
			return;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players || players.GetPlayerIdFromControlledEntity(this) <= 0)
			return;
		IEntity target = EPF_NetworkUtils.FindEntityByRplId(targetId);
		if (!target || target.IsDeleted())
			return;
		RL_ClubShowControllerComponent show = RL_ClubShowControllerComponent.Cast(target.FindComponent(RL_ClubShowControllerComponent));
		if (show)
			show.HandleRequest_S(this, command);
	}
}

[BaseContainerProps()]
class RL_ClubShowAction : ScriptedUserAction
{
	[Attribute("0", desc: "0 = power, 1 = next song", params: "0 1 1")]
	protected int m_iCommand;
	protected RL_ClubShowControllerComponent m_Show;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Show = RL_ClubShowControllerComponent.Cast(pOwnerEntity.FindComponent(RL_ClubShowControllerComponent));
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (actor && m_Show)
			actor.RequestClubShow(pOwnerEntity, m_iCommand);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Show)
			return false;
		string reason;
		bool allowed = m_Show.CanRequest(SCR_ChimeraCharacter.Cast(user), m_iCommand, reason);
		if (!allowed && !reason.IsEmpty())
			SetCannotPerformReason(reason);
		return allowed;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_iCommand >= 0 && m_iCommand <= 1 && m_Show && (m_iCommand == 0 || m_Show.IsRunning());
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }

	override bool GetActionNameScript(out string outName)
	{
		if (m_iCommand == 1)
			outName = "Skip song";
		else if (m_Show && m_Show.IsRunning())
			outName = "Turn nightclub off";
		else
			outName = "Start nightclub show";
		return true;
	}
}
