modded class SCR_ChimeraCharacter
{
	void OnToggleBodycam() {
		if (IsDeleted()) return;
		if (!RL_Utils.CanPerformAction(this)) return;

		RL_BodycamComponent bodycam = RL_BodycamComponent.FindOnCharacter(this);
		if (!bodycam) return;

		IEntity bodycamEntity = bodycam.GetOwner();
		if (!bodycamEntity || bodycamEntity.IsDeleted()) return;

		RplId rplId = EPF_NetworkUtils.GetRplId(bodycamEntity);
		if (!rplId.IsValid()) return;

		Rpc(RpcAsk_ToggleBodycam, rplId);
	}

	void AutoEnableBodycam() {
		RL_BodycamComponent bodycam = RL_BodycamComponent.FindOnCharacter(this);
		if (!bodycam || bodycam.IsEnabled()) return;

		IEntity bodycamEntity = bodycam.GetOwner();
		if (!bodycamEntity || bodycamEntity.IsDeleted()) return;

		RplId rplId = EPF_NetworkUtils.GetRplId(bodycamEntity);
		if (!rplId.IsValid()) return;

		Rpc(RpcAsk_EnableBodycam, rplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ToggleBodycam(RplId bodycamRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ToggleBodycam", this);
		if (IsDeleted()) return;
		IEntity bodycamEntity = EPF_NetworkUtils.FindEntityByRplId(bodycamRplId);
		if (!bodycamEntity) return;

		RL_BodycamComponent bodycam = RL_BodycamComponent.Cast(bodycamEntity.FindComponent(RL_BodycamComponent));
		if (!bodycam) return;

		bodycam.ToggleBodycam_S();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_EnableBodycam(RplId bodycamRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_EnableBodycam", this);
		if (IsDeleted()) return;
		IEntity bodycamEntity = EPF_NetworkUtils.FindEntityByRplId(bodycamRplId);
		if (!bodycamEntity) return;

		RL_BodycamComponent bodycam = RL_BodycamComponent.Cast(bodycamEntity.FindComponent(RL_BodycamComponent));
		if (!bodycam) return;

		bodycam.EnableBodycam_S();
	}
}
