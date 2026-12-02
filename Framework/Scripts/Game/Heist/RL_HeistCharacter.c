modded class SCR_ChimeraCharacter
{
	void HeistMaintenanceStartFix(RplId entityRplId)
	{
		Rpc(RpcAsk_HeistMaintenanceStartFix, entityRplId);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_HeistMaintenanceStartFix(RplId entityRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_HeistMaintenanceStartFix", this);
		if (IsDeleted()) return;
		
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(entityRplId);
		if (!entity) return;
		
		RL_HeistMaintenanceComponent comp = RL_Comp<RL_HeistMaintenanceComponent>.Find(entity);
		if (!comp) return;
		
		comp.ServerStartMinigameFix(this);
	}
	
	void HeistMaintenanceMinigameSuccess(RplId entityRplId)
	{
		Rpc(RpcAsk_HeistMaintenanceMinigameSuccess, entityRplId);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_HeistMaintenanceMinigameSuccess(RplId entityRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_HeistMaintenanceMinigameSuccess", this);
		if (IsDeleted()) return;
		
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(entityRplId);
		if (!entity) return;
		
		RL_HeistMaintenanceComponent comp = RL_Comp<RL_HeistMaintenanceComponent>.Find(entity);
		if (!comp) return;
		
		comp.ServerMinigameSuccess(this);
	}
	
	void HeistMaintenanceMinigameFailed(RplId entityRplId)
	{
		Rpc(RpcAsk_HeistMaintenanceMinigameFailed, entityRplId);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_HeistMaintenanceMinigameFailed(RplId entityRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_HeistMaintenanceMinigameFailed", this);
		if (IsDeleted()) return;
		
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(entityRplId);
		if (!entity) return;
		
		RL_HeistMaintenanceComponent comp = RL_Comp<RL_HeistMaintenanceComponent>.Find(entity);
		if (!comp) return;
		
		comp.ServerMinigameFailed(this);
	}
	
}
