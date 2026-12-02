class RL_OpenPoliceChargeMenu : ScriptedUserAction
{
	SCR_ChimeraCharacter m_ownerCharacter;
	SCR_ChimeraCharacter m_userCharacter;
    protected RL_PoliceChargeUI m_chargeMenu;

	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Ticket/Jail", pUserEntity);
		
        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_PoliceChargeMenu); 
		if (!menuBase) return;
        m_chargeMenu = RL_PoliceChargeUI.Cast(menuBase);
		if (!m_chargeMenu) return;
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!m_ownerCharacter || !m_userCharacter) return;
		m_chargeMenu.SetEntities(m_ownerCharacter, m_userCharacter);
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Ticket/Jail";

		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter || !m_ownerCharacter) return false;

		return (
			RL_ChargeRules.CanCharge(m_userCharacter) &&
			m_userCharacter != m_ownerCharacter &&
			RL_MedicalUtils.IsAlive(m_ownerCharacter)
		);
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