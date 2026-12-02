class RL_RepairFloorAction : RL_RepairWallAction {
	override bool GetActionNameScript(out string outName) {
		outName = "Repair Floor";
		return true;
	}
}
