class RL_StartPrisonBreakAction : RL_MajorCrimeStartAction
{
	protected static const string REQUIRED_ITEM_PREFAB = "{BCF6135B706C8DA2}Prefabs/Items/HackTool.et";
	protected static const int MIN_POLICE_REQUIRED = 12;

	protected RL_PrisonHackComponent m_HackComponent;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_HackComponent = RL_Comp<RL_PrisonHackComponent>.Find(pOwnerEntity);
	}

	override RL_MajorCrimeType GetMajorCrimeType()
	{
		return RL_MajorCrimeType.PRISON_EVENT;
	}

	override int GetMajorSubCrime()
	{
		return RL_MajorSubCrime.PRISON_HACK;
	}

	override bool CanBeginMajorCrime(IEntity owner, IEntity user, out string reason)
	{
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_PrisonHackComponent>.Find(owner);
		if (!m_HackComponent) return false;

		if (!m_HackComponent.CanStartHack(user, reason))
			return false;

		if (!HasRequiredItem(SCR_ChimeraCharacter.Cast(user)))
		{
			reason = "Missing hack tool";
			return false;
		}

		return true;
	}

	override protected bool BeginMajorCrime(IEntity owner, IEntity user, RL_MajorCrimeReport report)
	{
		if (!Replication.IsServer()) return false;
		if (!user || user.IsDeleted()) return false;

		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_PrisonHackComponent>.Find(owner);

		if (!m_HackComponent) return false;

		return m_HackComponent.ServerStartHack(user, report);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_HackComponent)
		{
			outName = m_HackComponent.GetHackStatusText();
			return true;
		}
		outName = "Hack Prison Security";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsPolice()) return false;
		
		if (m_HackComponent && m_HackComponent.IsHackInProgress())
			return false;
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager && manager.IsPrisonBreakActive())
			return false;
		
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsPolice()) return false;
		if (!RL_Utils.CanPerformAction(user)) return false;
		
		if (m_HackComponent && m_HackComponent.IsHackInProgress())
		{
			SetCannotPerformReason("Hack already in progress");
			return false;
		}
		
		if (m_HackComponent && m_HackComponent.IsHackFailed())
		{
			SetCannotPerformReason("Hack tool destroyed");
			return false;
		}

		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager && manager.IsPrisonBreakActive())
		{
			SetCannotPerformReason("Prison break already active");
			return false;
		}
		
		if (!RL_Utils.IsDevServer())
		{
			BaseGameMode gameMode = GetGame().GetGameMode();
			RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
			string majorCrimeReason;
			if (majorCrimeManager && !majorCrimeManager.CanStartMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_HACK, majorCrimeReason))
			{
				SetCannotPerformReason(majorCrimeReason);
				return false;
			}
		}
		
		if (!RL_Utils.IsDevServer())
		{
			int policeCount = RL_Utils.GetPoliceOnlineCount();
			if (policeCount < MIN_POLICE_REQUIRED)
			{
				SetCannotPerformReason(string.Format("Need %1 police online (%2 online)", MIN_POLICE_REQUIRED, policeCount));
				return false;
			}
		}

		if (!HasRequiredItem(character))
		{
			SetCannotPerformReason("Missing hack tool");
			return false;
		}

		return true;
	}
	
	protected bool HasRequiredItem(SCR_ChimeraCharacter character)
	{
		if (!character) return false;
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;
		return RL_InventoryUtils.GetAmount(inventoryManager, REQUIRED_ITEM_PREFAB, true) >= 1;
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
