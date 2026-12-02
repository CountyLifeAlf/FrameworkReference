class RL_RonaCureUserAction : SCR_MorphineUserAction {
	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || (!character.IsMedic() && !character.IsMafia())) return false;

		return super.CanBePerformedScript(user);
	}

	override bool CanBeShownScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || (!character.IsMedic() && !character.IsMafia())) return false;

		return super.CanBeShownScript(user);
	}
}
