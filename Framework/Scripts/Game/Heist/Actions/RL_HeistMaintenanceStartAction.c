class RL_HeistMaintenanceStartAction : RL_MajorCrimeStartAction
{
	[Attribute("0", UIWidgets.ComboBox, "Major crime type triggered when starting this tool", enums: ParamEnumArray.FromEnum(RL_MajorCrimeType))]
	protected RL_MajorCrimeType m_eCrimeType;

	[Attribute("0", UIWidgets.EditBox, "Minimum police required online (0 = no requirement)")]
	protected int m_iRequiredPolice;

	protected RL_HeistMaintenanceComponent m_MaintenanceComp;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_MaintenanceComp = RL_Comp<RL_HeistMaintenanceComponent>.Find(pOwnerEntity);
	}

	override RL_MajorCrimeType GetMajorCrimeType()
	{
		return m_eCrimeType;
	}

	override protected bool BeginMajorCrime(IEntity owner, IEntity user, RL_MajorCrimeReport report)
	{
		if (!m_MaintenanceComp) return false;

		if (!m_MaintenanceComp.StartOperation(user))
			return false;

		if (m_eCrimeType != RL_MajorCrimeType.NONE)
		{
			RL_MajorCrimeManagerComponent mc = RL_MajorCrimeManagerComponent.GetInstance();
			if (mc)
			{
				mc.StartMajorCrime(m_eCrimeType);
			}
		}
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_MaintenanceComp)
			outName = m_MaintenanceComp.GetStatusText();
		else
			outName = "Start";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.IsPolice() || !m_MaintenanceComp) return false;
		return m_MaintenanceComp.IsIdle();
	}

	override bool CanBePerformedScript(IEntity user)
	{
		string reason;
		if (CanBeginMajorCrime(null, user, reason))
			return true;

		if (!reason.IsEmpty())
			SetCannotPerformReason(reason);
		return false;
	}

	override bool CanBeginMajorCrime(IEntity owner, IEntity user, out string reason)
	{
		if (!user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.IsPolice())
		{
			reason = "Cannot perform this action";
			return false;
		}

		if (!m_MaintenanceComp) return false;

		if (!RL_Utils.IsDevServer())
		{
			if (m_eCrimeType != RL_MajorCrimeType.NONE)
			{
				RL_MajorCrimeManagerComponent mc = RL_MajorCrimeManagerComponent.GetInstance();
				if (mc && !mc.CanStartMajorCrime(m_eCrimeType, 0, reason))
					return false;
			}

			if (m_iRequiredPolice > 0)
			{
				int policeCount = RL_Utils.GetPoliceOnlineCount();
				if (policeCount < m_iRequiredPolice)
				{
					reason = string.Format("Need %1 police online (%2/%1)", m_iRequiredPolice, policeCount);
					return false;
				}
			}
		}

		return m_MaintenanceComp.CanStartOperation(user, reason);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
