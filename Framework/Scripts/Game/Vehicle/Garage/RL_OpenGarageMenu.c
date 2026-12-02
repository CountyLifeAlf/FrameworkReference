class RL_OpenGarageMenu : ScriptedUserAction
{
	protected IEntity m_ownerEntity;
	protected SCR_ChimeraCharacter m_character;
	protected RL_VehicleSystemComponent m_spawnComponent;
    protected RL_GarageUI m_garageMenu;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_spawnComponent = RL_Comp<RL_VehicleSystemComponent>.Find(pOwnerEntity);
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Garage", pUserEntity);
		
		m_character = SCR_ChimeraCharacter.Cast(pUserEntity);
		m_ownerEntity = pOwnerEntity;

		if(!m_character) return;
		if (!m_ownerEntity) return;
		if (IsPoliceOnly() && !m_character.IsPolice()) return;
		if (IsEMSOnly() && !m_character.IsMedic()) return;
		if (!CheckFactionOnly(m_character)) return;

        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_GarageMenu); 
		if (!menuBase) return;
        m_garageMenu = RL_GarageUI.Cast(menuBase);
		if (!m_garageMenu) return;
		m_garageMenu.SetEntities(m_ownerEntity, pUserEntity);

		m_character.LoadGarage(m_garageMenu);
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Garage";

		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (IsPoliceOnly() && !character.IsPolice()) return false;
		if (IsEMSOnly() && !character.IsMedic()) return false;
		if (!CheckFactionOnly(character)) return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (IsPoliceOnly() && !character.IsPolice()) return false;
		if (IsEMSOnly() && !character.IsMedic()) return false;
		if (!CheckFactionOnly(character)) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
	
	protected bool IsPoliceOnly()
	{
		if (!m_spawnComponent) return false;
		return m_spawnComponent.GetPoliceOnly();
	}

	protected bool IsEMSOnly()
	{
		if (!m_spawnComponent) return false;
		return m_spawnComponent.GetEMSOnly();
	}

	protected bool CheckFactionOnly(SCR_ChimeraCharacter character) {
		if (!m_spawnComponent || !character) return false;
		return m_spawnComponent.CheckFactionOnly(character);
	}
}
