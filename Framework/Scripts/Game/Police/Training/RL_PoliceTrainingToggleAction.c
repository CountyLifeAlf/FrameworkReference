class RL_PoliceTrainingToggleAction : RL_BaseAction
{
	protected static const string POLICE_FACTION = "Police";

	protected ActionsManagerComponent m_ActionsManager;
	protected bool m_bPoliceNpcResolved = false;
	protected bool m_bIsPoliceNpc = false;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ActionsManager = ActionsManagerComponent.Cast(pManagerComponent);
	}

	//! FactionNPC is shared by several factions; only offer training where the NPC's sign-in action is for Police
	protected bool IsPoliceNpc()
	{
		if (m_bPoliceNpcResolved) return m_bIsPoliceNpc;
		if (!m_ActionsManager) return false;

		m_bPoliceNpcResolved = true;

		array<BaseUserAction> actions = {};
		m_ActionsManager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			RL_FactionSignInOutAction signInAction = RL_FactionSignInOutAction.Cast(action);
			if (signInAction && signInAction.GetFactionName() == POLICE_FACTION)
			{
				m_bIsPoliceNpc = true;
				break;
			}
		}

		return m_bIsPoliceNpc;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.IsDeleted()) return;
		if (!IsPoliceNpc()) return;

		if (!character.IsPolice())
		{
			character.Notify("You must be signed into Police to change training status", "TRAINING", 5, RL_NotificationType.ERROR);
			return;
		}

		bool training = !character.IsPoliceTraining();
		if (!character.SetPoliceTraining(training)) return;

		if (training)
			character.Notify("On training status, you no longer count toward police online", "TRAINING", 5, RL_NotificationType.SUCCESS);
		else
			character.Notify("Returned to active duty", "TRAINING", 5, RL_NotificationType.SUCCESS);
	}

	override protected bool CanShowAction(IEntity user)
	{
		if (!IsPoliceNpc()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && character.IsPolice();
	}

	override bool GetActionNameScript(out string outName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && character.IsPoliceTraining())
			outName = "Return to Active Duty";
		else
			outName = "Go to Training Status";

		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
