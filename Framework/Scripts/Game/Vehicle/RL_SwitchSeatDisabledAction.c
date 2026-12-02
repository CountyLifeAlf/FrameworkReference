class RL_SwitchSeatDisabledAction : SCR_SwitchSeatAction {
	override bool CanBePerformedScript(IEntity user) { return false; }
	override bool CanBeShownScript(IEntity user) { return false; }
};
