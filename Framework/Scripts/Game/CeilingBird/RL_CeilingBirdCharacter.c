modded class SCR_ChimeraCharacter {
    void StopSmokeDetectorSound(RplId rplId) {
        Print("[Character] StopSmokeDetectorSound");
        Rpc(RpcDo_StopSmokeDetectorSound, rplId);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_StopSmokeDetectorSound(RplId rplId) {
        Print("[Character] RpcDo_StopSmokeDetectorSound");
        if (RL_Utils.IsDedicatedServer()) return;
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (!entity) return;

        RL_CeilingBirdComponent ceilingBirdComponent = RL_Comp<RL_CeilingBirdComponent>.Find(entity);
        if (ceilingBirdComponent) ceilingBirdComponent.StopSmokeDetectorSound();
    }
}
