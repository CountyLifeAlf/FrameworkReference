class RL_CollectAtmAction : ScriptedUserAction
{
	protected RL_AtmHackComponent m_HackComponent;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(pOwnerEntity);
		
		if (!m_HackComponent) return;
		
		m_HackComponent.CollectReward(pUserEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Collect Money";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsPolice()) return false;
		
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(GetOwner());
		
		if (!m_HackComponent || !m_HackComponent.IsHackComplete())
			return false;
		
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsPolice())
		{
			SetCannotPerformReason("Police cannot collect stolen money");
			return false;
		}
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform action right now");
			return false;
		}
		
		if (!m_HackComponent || !m_HackComponent.IsHackComplete())
		{
			SetCannotPerformReason("Hack not complete");
			return false;
		}
		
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
