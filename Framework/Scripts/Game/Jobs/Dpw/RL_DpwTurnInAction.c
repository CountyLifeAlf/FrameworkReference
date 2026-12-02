// "Empty truck & get paid" on a DPW turn-in NPC. The prompt only reads the DPW flag; the truck search runs on the server.
class RL_DpwTurnInAction : ScriptedUserAction
{
	protected RL_DpwTurnInComponent m_TurnIn;
	protected string m_sName = "Unload truck & get paid";

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_TurnIn = RL_DpwTurnInComponent.Cast(pOwnerEntity.FindComponent(RL_DpwTurnInComponent));
		if (m_TurnIn) m_sName = string.Format("Unload %1 & get paid", m_TurnIn.GetItemLabel());
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("DPW Turn In", pUserEntity);
		if (!Replication.IsServer() || !m_TurnIn) return;
		m_TurnIn.TurnIn(SCR_ChimeraCharacter.Cast(pUserEntity));
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = m_sName;
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_TurnIn && RL_JobUtils.IsDpw(SCR_ChimeraCharacter.Cast(user));
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return false; }
}
