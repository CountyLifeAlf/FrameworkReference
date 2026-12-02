modded class SCR_PlayerController {
	override void RAY_AskToSetupSwappedPrefab(IEntity ent, int configId) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RAY_RPC_SetupSwappedPrefab(RplId entityID, int configId) {
		Print("RAY_RPC_SetupSwappedPrefab");

		return;
	}
}
