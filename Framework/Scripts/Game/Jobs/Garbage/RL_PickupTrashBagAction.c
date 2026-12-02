class RL_PickupTrashBagAction : ScriptedUserAction
{
	protected RL_DpwTrashBagComponent m_Bag;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Bag = RL_DpwTrashBagComponent.Cast(pOwnerEntity.FindComponent(RL_DpwTrashBagComponent));
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Pick Up Trash Bag", pUserEntity);
		if (!Replication.IsServer() || !m_Bag) return;
		m_Bag.Collect(SCR_ChimeraCharacter.Cast(pUserEntity));
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Pick up trash bag";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_Bag && !m_Bag.IsCollected() && RL_JobUtils.IsDpw(SCR_ChimeraCharacter.Cast(user));
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return false; }
}
