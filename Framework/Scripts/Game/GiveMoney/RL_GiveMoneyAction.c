class RL_GiveMoneyAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;
	protected RL_GiveMoneyUI m_giveMoneyMenu;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Give Money", pUserEntity);
		
		if (RL_Utils.IsDedicatedServer()) return;

		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!m_ownerCharacter || !m_userCharacter) return;

		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud)
			return;

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_GiveMoneyMenu);
		if (!menuBase) return;
		m_giveMoneyMenu = RL_GiveMoneyUI.Cast(menuBase);
		if (!m_giveMoneyMenu) return;
		m_giveMoneyMenu.SetReceivingCharacter(m_ownerCharacter);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Give Money";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_ownerCharacter)
			return false;
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);

		if (m_ownerCharacter == userCharacter || userCharacter.GetCash() < 1)
			return false;

		return RL_MedicalUtils.IsAlive(m_ownerCharacter);
	}
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}

}
