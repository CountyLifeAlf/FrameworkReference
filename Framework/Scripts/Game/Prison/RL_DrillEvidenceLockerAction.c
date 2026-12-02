class RL_DrillEvidenceLockerAction : RL_MajorCrimeStartAction
{
	protected static const string REQUIRED_DRILL_ITEM = "{829D838AC53C484E}Prefabs/Items/Equipment/BankRobbery/VaultDrill.et";
	protected static const int REQUIRED_POLICE_COUNT = 12;

	protected IEntity m_OwnerEntity;
	protected RL_EvidenceLockerComponent m_Locker;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_OwnerEntity = pOwnerEntity;
		m_Locker = RL_Comp<RL_EvidenceLockerComponent>.Find(pOwnerEntity);
	}

	override RL_MajorCrimeType GetMajorCrimeType()
	{
		return RL_MajorCrimeType.PRISON_EVENT;
	}

	override int GetMajorSubCrime()
	{
		return RL_MajorSubCrime.PRISON_EVIDENCE_LOCKER;
	}

	override string GetMajorCrimeName()
	{
		return "Prison Evidence Locker Breach";
	}

	override protected bool BeginMajorCrime(IEntity owner, IEntity user, RL_MajorCrimeReport report)
	{
		if (!Replication.IsServer()) return false;
		if (!user) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (!m_Locker)
			m_Locker = RL_Comp<RL_EvidenceLockerComponent>.Find(owner);

		if (!m_Locker || !m_Locker.GetOwner())
			return false;

		if (m_Locker.IsDrilling() || m_Locker.IsHeistInProgress() || m_Locker.IsOpen())
			return false;

		int policeCount = RL_Utils.GetPoliceOnlineCount();
		if (policeCount < REQUIRED_POLICE_COUNT) {
			Print("[RL_DrillEvidenceLockerAction] Need at least %1 police online (" + REQUIRED_POLICE_COUNT + "/" + policeCount + " currently online)");
			return false;
		}

		IEntity drillEntity = m_Locker.SpawnHeistDrill(user);
		if (!drillEntity)
			return false;

		RL_HeistMaintenanceComponent drillComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(drillEntity);
		if (!drillComponent)
			return false;

		if (!drillComponent.StartOperation(user))
			return false;

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Start");
		jsonData.WriteValue("crime", "Evidence Locker");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("gangId", character.GetGangId());
		jsonData.WriteValue("policeCount", policeCount);

		if (report)
			report.WriteLog(jsonData);

		if (characterHelper) characterHelper.PlayerLog(character.GetCharacterId(), "MajorAction", jsonData.SaveToString());
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (!m_Locker)
		{
			outName = "Start Drill";
			return true;
		}

		outName = m_Locker.GetDrillStatusText();
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (character && character.IsPolice())
			return false;

		if (!m_Locker) return false;

		if (m_Locker.IsOpen())
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		string reason;
		if (CanBeginMajorCrime(m_OwnerEntity, user, reason))
			return true;

		if (!reason.IsEmpty())
			SetCannotPerformReason(reason);
		return false;
	}

	override bool CanBeginMajorCrime(IEntity owner, IEntity user, out string reason)
	{
		if (!user)
		{
			reason = "Invalid user";
			return false;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (character && character.IsPolice())
		{
			reason = "Law enforcement cannot perform this action";
			return false;
		}

		if (!m_Locker || !m_Locker.GetOwner())
			return false;

		if (m_Locker.IsOpen())
		{
			reason = "Locker is already open";
			return false;
		}

		if (m_Locker.IsHeistFailed())
		{
			reason = "Drill destroyed - reset required";
			return false;
		}

		if (m_Locker.IsHeistInProgress() || m_Locker.IsDrilling())
		{
			reason = "Heist already in progress";
			return false;
		}

		RL_MajorCrimeManagerComponent majorCrimeManager = RL_MajorCrimeManagerComponent.GetInstance();
		if (!RL_Utils.IsDevServer() && majorCrimeManager && !majorCrimeManager.CanStartMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_EVIDENCE_LOCKER, reason))
			return false;

		if (!RL_Utils.IsDevServer())
		{
			int policeCount = RL_Utils.GetPoliceOnlineCount();
			if (policeCount < REQUIRED_POLICE_COUNT)
			{
				reason = string.Format("Need at least %1 police online (%2/%1 currently online)", REQUIRED_POLICE_COUNT, policeCount);
				return false;
			}
		}

		if (REQUIRED_DRILL_ITEM != "")
		{
			int itemCount = RL_InventoryUtils.GetAmount(user, REQUIRED_DRILL_ITEM);
			if (itemCount < 1)
			{
				reason = "You need a Vault Drill";
				return false;
			}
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
