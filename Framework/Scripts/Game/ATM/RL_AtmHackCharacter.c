modded class SCR_ChimeraCharacter
{
	void AtmHackFailed(RplId targetRplId)
	{
		Rpc(RpcAsk_AtmHackFailed, targetRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AtmHackFailed(RplId targetRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_AtmHackFailed", this);
		if (IsDeleted()) return;

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(targetRplId);
		if (!entity) return;

		RL_RobberyManagerComponent robberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(entity);
		if (!robberyManager) return;

		robberyManager.AlertAllPolice();

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (character)
			character.Notify("ATM hack failed!", "ATM", 5, RL_NotificationType.ERROR);
	}
}
