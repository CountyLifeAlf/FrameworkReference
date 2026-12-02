class RL_PoliceCancelHeistAction : ScriptedUserAction
{
	protected RL_HeistItemComponent m_HeistItemComp;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_HeistItemComp = RL_Comp<RL_HeistItemComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !character.IsPolice()) return;
		
		if (!m_HeistItemComp)
			m_HeistItemComp = RL_Comp<RL_HeistItemComponent>.Find(pOwnerEntity);
		
		if (!m_HeistItemComp) return;
		
		string itemName = m_HeistItemComp.GetHeistItemName();
		m_HeistItemComp.CancelOperation(string.Format("%1 removed by police", itemName));
		
		character.Notify(string.Format("%1 confiscated!", itemName), "POLICE", 5, RL_NotificationType.SUCCESS);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_HeistItemComp)
		{
			outName = string.Format("Remove %1", m_HeistItemComp.GetHeistItemName());
			return true;
		}
		outName = "Remove Equipment";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (!character.IsPolice()) return false;
		
		if (!m_HeistItemComp) return false;
		
		return m_HeistItemComp.IsInProgress() || m_HeistItemComp.IsPaused();
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		
		if (!character.IsPolice())
		{
			SetCannotPerformReason("Only police can remove this");
			return false;
		}
		
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform action right now");
			return false;
		}
		
		if (!m_HeistItemComp || (!m_HeistItemComp.IsInProgress() && !m_HeistItemComp.IsPaused()))
		{
			SetCannotPerformReason("Nothing to remove");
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
