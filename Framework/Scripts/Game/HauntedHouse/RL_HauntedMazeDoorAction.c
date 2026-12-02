//! Maze door interaction. Escape doors end the run with a reward if the deadline has not passed;
//! give-up doors end it as a loss. Both send a player with no active run back to the house,
//! which also recovers anyone left in the maze after a restart.
class RL_HauntedMazeDoorAction : ScriptedUserAction
{
	[Attribute("1", UIWidgets.CheckBox, "Escape door (reward). Untick for a give-up door (counts as a loss).")]
	protected bool m_bEscape;

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsRestrained())
		{
			SetCannotPerformReason("You are restrained");
			return false;
		}
		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("RL_HauntedMazeDoorAction", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !pOwnerEntity) return;
		RL_HauntedHouseHelper.GetInstance().RequestMazeDoor(pOwnerEntity, character, m_bEscape);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_bEscape)
			outName = "Escape the Maze";
		else
			outName = "Give Up (Leave Maze)";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
