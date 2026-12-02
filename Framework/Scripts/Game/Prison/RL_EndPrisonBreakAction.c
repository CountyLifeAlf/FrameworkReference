class RL_EndPrisonBreakAction : RL_ProgressBarAction
{
	protected static const int END_PRISON_BREAK_TIME = 60000;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_fProgressTime = END_PRISON_BREAK_TIME;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Restoring Security";
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager)
		{
			manager.EndPrisonBreak();
			manager.ResetAlarmState();
			character.Notify("Prison security has been restored", "PRISON", 5, RL_NotificationType.SUCCESS);
		}
		
		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager)
		{
			majorCrimeManager.EndMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_HACK);
		}
		
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Reset");
		jsonData.WriteValue("crime", "Prison Break");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		characterHelper.PlayerLog(character.GetCharacterId(), "MajorAction", jsonData.SaveToString());
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "End Prison Break";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (!character.IsPolice()) return false;
		if (!RL_Utils.CanPerformAction(user)) return false;

		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (!manager || !manager.IsPrisonBreakActive()) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}