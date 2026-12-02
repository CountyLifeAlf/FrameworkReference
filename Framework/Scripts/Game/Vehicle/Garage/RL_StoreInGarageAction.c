class RL_StoreInGarageAction : ScriptedUserAction
{
	protected RL_VehicleSystemComponent m_spawnComponent;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_spawnComponent = RL_Comp<RL_VehicleSystemComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Store Vehicle", pUserEntity);
		RL_VehicleSystemComponent vehicleSystem = RL_Comp<RL_VehicleSystemComponent>.Find(pOwnerEntity);
		if (!m_spawnComponent || !vehicleSystem) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.IsDeleted()) return;
		if (IsPoliceOnly() && !character.IsPolice()) return;
		if (IsEMSOnly() && !character.IsMedic()) return;
		if (!CheckFactionOnly(character)) return;

		character.StoreVehicle(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Store Vehicle";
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
