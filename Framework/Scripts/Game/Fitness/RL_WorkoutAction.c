[BaseContainerProps()]
class RL_WorkoutAction : ScriptedUserAction
{
	protected static const int SKILLCHECK_STEPS = 4;
	protected static const float SKILLCHECK_SPEED = 200;
	protected static const float SKILLCHECK_ARC = 50;

	protected static const ref array<string> SKILLCHECK_PATTERN = {
		"MenuUp", "MenuRight", "MenuDown", "MenuLeft"
	};

	protected ref RL_SkillCheck m_SkillCheck;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Workout", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		array<string> keys = new array<string>();
		for (int i = 0; i < SKILLCHECK_STEPS; i++)
			keys.Insert(SKILLCHECK_PATTERN[i % SKILLCHECK_PATTERN.Count()]);

		m_SkillCheck = RL_SkillCheck.Open(SKILLCHECK_STEPS, SKILLCHECK_SPEED, SKILLCHECK_ARC, keys);
		m_SkillCheck.m_OnSuccess.Insert(OnSkillCheckSuccess);
		m_SkillCheck.m_OnFail.Insert(OnSkillCheckFail);
	}

	protected void OnSkillCheckSuccess()
	{
		SCR_ChimeraCharacter userCharacter = RL_Utils.GetLocalCharacter();
		IEntity owner = GetOwner();
		if (!userCharacter || !owner || owner.IsDeleted()) return;

		RplId ownerRplId = EPF_NetworkUtils.GetRplId(owner);
		if (!ownerRplId.IsValid()) return;

		userCharacter.WorkoutSkillCheckSuccess(ownerRplId);
	}

	protected void OnSkillCheckFail()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Workout failed - try again", "FITNESS", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Workout";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) return false;
		if (!RL_Utils.CanPerformAction(user)) return false;
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}
