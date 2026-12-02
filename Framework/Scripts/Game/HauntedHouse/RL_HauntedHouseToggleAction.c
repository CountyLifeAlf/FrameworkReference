class RL_HauntedHouseToggleAction : ScriptedUserAction
{
	protected RL_HauntedDoorbellComponent m_Doorbell;
	protected static const int m_iAdminLevelRequired = 2;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Doorbell = RL_Comp<RL_HauntedDoorbellComponent>.Find(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return m_Doorbell && character && character.GetAdminLevel() >= m_iAdminLevelRequired;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("RL_HauntedHouseToggleAction", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !m_Doorbell || character.GetAdminLevel() < m_iAdminLevelRequired) return;
		RL_HauntedHouseHelper.GetInstance().RequestToggleOpen(m_Doorbell, character);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_Doorbell && m_Doorbell.IsOpen())
			outName = "[Admin] Close Haunted House";
		else
			outName = "[Admin] Open Haunted House";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
