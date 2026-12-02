class RL_ExitApartmentAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Exit Apartment", pUserEntity);
		
        m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!m_userCharacter) return;
        m_userCharacter.ExitApartment();
		m_userCharacter.PlayCommonSoundLocally("SOUND_ELEVATORBELL");
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Exit Apartment";

		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		return (
			true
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