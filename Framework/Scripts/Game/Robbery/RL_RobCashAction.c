class RL_RobCashAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Rob Cash", pUserEntity);
		
		if (!Replication.IsServer() || !CanBePerformedScript(pUserEntity)) return;

		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);

		if (!m_ownerCharacter || !m_userCharacter) return;
		if (!RL_Utils.WithinDistance(m_userCharacter, m_ownerCharacter, 3)) {
			Print("[RL_RobCashAction] Rob Cash failed distance owner=" + m_ownerCharacter.GetCharacterId() + " robber=" + m_userCharacter.GetCharacterId());
			return;
		}

		int targetCash = m_ownerCharacter.GetCash();
		
		if (targetCash <= 0)
		{
			m_userCharacter.Notify("Victim has no cash to rob.", "ROBBERY", 5, RL_NotificationType.ERROR);
			return;
		}

		m_userCharacter.RobCashSvr(m_ownerCharacter.GetCharacterId());
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Rob Cash";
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
			
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter)
			return false;

		if (m_ownerCharacter == m_userCharacter)
		{
			SetCannotPerformReason("Cannot rob yourself");
			return false;
		}

		if (!RL_MedicalUtils.IsAlive(m_ownerCharacter))
		{
			SetCannotPerformReason("Target must be alive");
			return false;
		}

		if (!m_ownerCharacter.IsZiptied())
		{
			SetCannotPerformReason("Target must be ziptied");
			return false;
		}

		if (m_ownerCharacter.IsHandcuffed())
		{
			SetCannotPerformReason("Cannot rob police detainees");
			return false;
		}

		if (m_ownerCharacter.GetCash() <= 0)
		{
			SetCannotPerformReason("Target has no cash");
			return false;
		}

		return true;
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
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