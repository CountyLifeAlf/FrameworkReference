// Starts a server-timed chainsaw cut. The server checks DPW, distance and the running saw every second until the
// cut completes, so nothing about the timing is trusted from the client.
class RL_CutFallenTreeAction : ScriptedUserAction
{
	protected RL_DpwFallenTreeComponent m_Tree;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Tree = RL_DpwFallenTreeComponent.Cast(pOwnerEntity.FindComponent(RL_DpwFallenTreeComponent));
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Cut Fallen Tree", pUserEntity);
		if (!Replication.IsServer()) return;
		RL_DpwTreeManager.GetInstance().StartCut(SCR_ChimeraCharacter.Cast(pUserEntity), pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Cut with chainsaw";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Tree || !m_Tree.NeedsCutting()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return RL_JobUtils.IsDpw(character) && RL_DpwFallenTreeComponent.IsHoldingRunningChainsaw(character);
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return false; }
}
