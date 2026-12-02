//! Starts the vault heist. The on/off switch, police count, required item and texts come from the building's
//! RL_MajorCrimeComponent (through the vault door)
class RL_BankDrillAction : RL_MajorCrimeStartAction
{
	protected static const float PROMPT_CHECK_INTERVAL_MS = 1000;

	protected IEntity m_OwnerEntity;
	protected SCR_BankDoorComponent m_BankDoor;
	// The prompt check counts police and walks the robber's inventory, so it runs at most once a second per user.
	// PerformAction, the report form and BeginMajorCrime always run CanBeginMajorCrime uncached.
	protected IEntity m_PromptUser;
	protected float m_fNextPromptCheck;
	protected bool m_bPromptResult;
	protected string m_sPromptReason;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_OwnerEntity = pOwnerEntity;
		m_BankDoor = RL_Comp<SCR_BankDoorComponent>.Find(pOwnerEntity);
	}

	override RL_MajorCrimeType GetMajorCrimeType()
	{
		if (m_BankDoor)
			return m_BankDoor.GetMajorCrimeType();
		return RL_MajorCrimeType.BANK_ROBBERY;
	}

	override string GetMajorCrimeName()
	{
		if (m_BankDoor)
			return m_BankDoor.GetCrimeName() + " - " + m_BankDoor.GetBankName();
		return "Bank Robbery";
	}

	override protected bool BeginMajorCrime(IEntity owner, IEntity user, RL_MajorCrimeReport report)
	{
		if (!Replication.IsServer()) return false;
		if (!user || user.IsDeleted()) return false;
		RL_Utils.LogPerformAction("Start Drill", user);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (!m_BankDoor)
			m_BankDoor = RL_Comp<SCR_BankDoorComponent>.Find(owner);

		if (!m_BankDoor || !m_BankDoor.GetOwner())
		{
			Print("[RL_BankDrillAction] No SCR_BankDoorComponent found on entity");
			return false;
		}

		// Same rules as the prompt (site on/off, cooldown, police count, required item), checked again here on the server
		string reason;
		if (!CanBeginMajorCrime(owner, user, reason))
		{
			Print("[RL_BankDrillAction] Cannot start: " + reason);
			if (!reason.IsEmpty())
				character.Notify(reason, "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return false;
		}

		int policeCount = RL_Utils.GetPoliceOnlineCount();

		if (m_BankDoor.IsDrilling() || m_BankDoor.IsHeistInProgress() || m_BankDoor.IsOpen())
		{
			Print("[RL_BankDrillAction] Cannot drill, door state prevents it");
			return false;
		}

		IEntity drillEntity = m_BankDoor.SpawnHeistDrill(user);
		if (!drillEntity)
		{
			Print("[RL_BankDrillAction] Failed to spawn heist drill");
			return false;
		}

		RL_HeistMaintenanceComponent drillComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(drillEntity);
		if (!drillComponent)
		{
			Print("[RL_BankDrillAction] Spawned drill has no RL_HeistMaintenanceComponent");
			return false;
		}

		if (!drillComponent.StartOperation(user))
		{
			Print("[RL_BankDrillAction] Failed to start drill operation");
			return false;
		}

		Print("[RL_BankDrillAction] Started drilling on bank door");
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Start");
		jsonData.WriteValue("crime", RL_MajorCrimeManagerComponent.GetCrimeTypeName(GetMajorCrimeType()));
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
		if (!m_BankDoor)
		{
			outName = "Start Drill";
			return true;
		}

		outName = m_BankDoor.GetDrillStatusText();
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user)
			return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (character && character.IsPolice())
			return false;

		if (!m_BankDoor)
			return false;

		if (m_BankDoor.IsOpen())
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		BaseWorld world = GetGame().GetWorld();
		float now = 0;
		if (world)
			now = world.GetWorldTime();

		if (!world || user != m_PromptUser || now >= m_fNextPromptCheck)
		{
			m_sPromptReason = string.Empty;
			m_bPromptResult = CanBeginMajorCrime(m_OwnerEntity, user, m_sPromptReason);
			m_PromptUser = user;
			m_fNextPromptCheck = now + PROMPT_CHECK_INTERVAL_MS;
		}

		if (m_bPromptResult)
			return true;

		if (!m_sPromptReason.IsEmpty())
			SetCannotPerformReason(m_sPromptReason);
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

		if (!m_BankDoor || !m_BankDoor.GetOwner())
			return false;

		if (!m_BankDoor.IsMajorCrimeEnabled())
		{
			reason = m_BankDoor.GetDisabledText();
			return false;
		}

		if (m_BankDoor.IsOpen())
		{
			reason = "Door is already open";
			return false;
		}

		if (m_BankDoor.IsHeistFailed())
		{
			reason = "Drill destroyed - reset required";
			return false;
		}

		if (m_BankDoor.IsHeistInProgress() || m_BankDoor.IsDrilling())
		{
			reason = "Heist already in progress";
			return false;
		}

		RL_MajorCrimeManagerComponent majorCrimeManager = RL_MajorCrimeManagerComponent.GetInstance();
		if (!RL_Utils.IsDevServer() && majorCrimeManager && !majorCrimeManager.CanStartMajorCrime(GetMajorCrimeType(), 0, reason, m_BankDoor.GetBankName()))
			return false;

		// Check police count requirement
		if (!RL_Utils.IsDevServer())
		{
			int minPolice = m_BankDoor.GetMinPolice();
			int policeCount = RL_Utils.GetPoliceOnlineCount();
			if (policeCount < minPolice)
			{
				reason = "Need at least " + minPolice + " police online (" + policeCount + "/" + minPolice + " currently online)";
				return false;
			}
		}

		ResourceName requiredItem = m_BankDoor.GetRequiredItem();
		if (!requiredItem.IsEmpty() && RL_InventoryUtils.GetAmount(user, requiredItem) < 1)
		{
			reason = m_BankDoor.GetRequiredItemText();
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
