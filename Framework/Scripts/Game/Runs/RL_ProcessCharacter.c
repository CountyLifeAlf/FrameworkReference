modded class SCR_ChimeraCharacter
{
    protected ref RL_ProcessAction m_processAction;

    protected int m_iProcessCount = 0;
    void ResetProcessCount()
    {
        m_iProcessCount = 0;
    }
    void RequestStartProcess(RL_ProcessAction processAction, int processCount)
    {
        if (!processAction || !processAction.GetOwner()) return;
        m_processAction = processAction;
        Print(string.Format("SetProcessCount set %1", processCount));
        Rpc(RpcAsk_RequestStartProcess, EPF_NetworkUtils.GetRplId(processAction.GetOwner()), processAction.GetActionID(), processCount);
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_RequestStartProcess(int actionEntityRplId, int actionId, int processCount)
    {
   		RL_Utils.LogRpcAsk("RpcAsk_RequestStartProcess", this);
		if (IsDeleted()) return;
        int totalProcessFee = 0;
        RL_ProcessAction processAction;
        IEntity actionEntity = EPF_NetworkUtils.FindEntityByRplId(actionEntityRplId);
        if(!actionEntity) 
        {
            Print("[RL_ProcessCharacter] No actionEntity");
            //return;
        } else {
            ActionsManagerComponent actionMgr = SCR_Global.FindActionsManagerComponent(actionEntity);
            if(actionMgr)
            {
                BaseUserAction baseAction = actionMgr.FindAction(actionId);
                if(baseAction)
                {
                    processAction = RL_ProcessAction.Cast(baseAction);
                    if(processAction)
                    {
                        PrintFormat("Found Process Action, %1", processAction);
                        totalProcessFee = processAction.GetTotalProcessFee(processCount);
                        if (GetCash() < totalProcessFee)
                        {
                            RL_Utils.Notify("Insufficient funds", "FEES", 5, RL_NotificationType.ERROR);
                            return;
                        }
                    }
                }
            }
        }
        if(!processAction)
        {
            RL_Utils.Notify("Something went wrong..", "PROCESS", 5, RL_NotificationType.ERROR);
        }
        RL_Utils.LogRpcAsk("RpcAsk_RequestStartProcess", this);
        m_iProcessCount = processCount;
        if(totalProcessFee > 0)
        {
            RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		    characterHelper.TransactMoney(GetCharacterId(), -totalProcessFee, 0, this, "ProcessFeeCallback");
            return;
        }
        Rpc(RpcDo_ProcessCallback, true);
    }
    void ProcessFeeCallback(bool success, Managed context)
	{
		Print("ProcessFeeCallback");
		
		Rpc(RpcDo_ProcessFeeCallback, success);
	}
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ProcessFeeCallback(bool success)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success || !m_processAction)
        {
            RL_Utils.Notify("Failed to pay process fee.", "PROCESS", 5, RL_NotificationType.ERROR);
            return;
        }
		RL_Utils.Notify("Payed process fee", "PROCESS", 5, RL_NotificationType.SUCCESS);
        m_processAction.FinishStartProgressBar(this);
	}
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ProcessCallback(bool success)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success || !m_processAction)
        {
            RL_Utils.Notify("Something went wrong....", "PROCESS", 5, RL_NotificationType.ERROR);
            return;
        }
        m_processAction.FinishStartProgressBar(this);
	}
    int GetProcessCount()
    {
        return m_iProcessCount;
    }
}