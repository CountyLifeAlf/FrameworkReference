class RL_DestroyCasingAction : ScriptedUserAction
{
	protected RL_BulletCasingComponent m_casingComp;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_casingComp = RL_Comp<RL_BulletCasingComponent>.Find(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_casingComp) return false;
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_casingComp) return false;
		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pOwnerEntity) return;

		RplId rplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!rplId.IsValid()) return;

		RL_CasingManager.RemoveCasing(rplId);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Destroy Casings";
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
