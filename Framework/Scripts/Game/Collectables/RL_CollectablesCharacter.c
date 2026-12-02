modded class SCR_ChimeraCharacter
{
    protected string m_currentCollectableId;
    protected string m_currentCollectableName;
    protected int m_currentCollectableValue;
    protected RL_SkillsCategory m_currentXpCategory;
    protected int m_currentXpReward;
    
    string EncodeString(string input)
    {
        string encoded = "";
        for (int i = 0; i < input.Length(); i++)
        {
            Print("[RL_CollectablesCharacter] EncodeString for");
            int charCode = input.ToAscii(i);
            if (encoded.IsEmpty())
                encoded = charCode.ToString();
            else
                encoded += charCode.ToString();
        }
        return encoded;
    }
    
    void CollectCollectable(string collectableId, string collectableName, int collectableValue, RL_SkillsCategory xpCategory, int xpReward)
    {
        Rpc(RpcAsk_CollectCollectable, collectableId, collectableName, collectableValue, xpCategory, xpReward);
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_CollectCollectable(string collectableId, string collectableName, int collectableValue, RL_SkillsCategory xpCategory, int xpReward)
    {
        RL_Utils.LogRpcAsk("RpcAsk_CollectCollectable", this);
		if (IsDeleted()) return;
        RL_CollectablesDbHelper collectablesHelper = RL_CollectablesDbHelper.GetInstance();
        
        string encodedId = EncodeString(collectableName);
        
        m_currentCollectableId = encodedId;
        m_currentCollectableName = collectableName;
        m_currentCollectableValue = collectableValue;
        m_currentXpCategory = xpCategory;
        m_currentXpReward = xpReward;
        
        int cid = GetCharacterId().ToInt();
        
        collectablesHelper.CheckCollectableOwnership(cid, encodedId, this, "CheckCollectableCallback");
    }
    
    void CheckCollectableCallback(bool success, string results)
    {
        if (IsDeleted()) return;
        JsonLoadContext loadContext = new JsonLoadContext();
        if(!loadContext.LoadFromString(results)) return;
        
        int collectableOwned = 0;
        loadContext.ReadValue("owned", collectableOwned);
        
        if (success && collectableOwned == 0)
        {
            string uid = GetIdentityId();
            int cid = GetCharacterId().ToInt();
            RL_CollectablesDbHelper collectablesHelper = RL_CollectablesDbHelper.GetInstance();
            collectablesHelper.AddCollectable(uid, cid, m_currentCollectableId, m_currentCollectableName, m_currentCollectableValue, this, "AddCollectableCallback");
        }
        else if (success && collectableOwned == 1)
        {
            Rpc(RpcDo_CollectableAlreadyOwned);
        }
        else
        {
            Rpc(RpcDo_CollectableError, "Failed to check collectable ownership");
        }
    }
    
    void AddCollectableCallback(bool success, string results)
    {
        if (IsDeleted()) return;
        if (success)
        {
            if (!m_currentXpCategory) return;
            if (m_currentXpReward > 0)
                ServerAddSkillXpWithCharacterXp(m_currentXpCategory, 0, 0);
            
            if (m_currentCollectableValue > 0)
                ServerTransactMoney(GetCharacterId(), 0, m_currentCollectableValue, this, "AddCollectable");
            
            Rpc(RpcDo_CollectableSuccess, m_currentXpReward, m_currentCollectableValue, m_currentXpCategory);
        }
        else
        {
            Rpc(RpcDo_CollectableError, "Failed to add collectable");
        }
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_CollectableSuccess(int xpReward, int moneyReward, RL_SkillsCategory xpCategory)
    {
        if(RL_Utils.IsDedicatedServer()) return;
        string message = "Successfully collected item!";
        
        if (xpReward > 0)
        {
            string categoryName = RL_SkillsUtils.CategoryIdToName(xpCategory);
            message += string.Format("\n+%1 %2 XP", xpReward, categoryName);
        }
        
        if (moneyReward > 0)
            message += string.Format("\n+$%1 added to bank", moneyReward);
            
        RL_Utils.Notify(message, "COLLECTABLES", 5, RL_NotificationType.PRIMARY);
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_CollectableAlreadyOwned()
    {
        if(RL_Utils.IsDedicatedServer()) return;
        RL_Utils.Notify("You already own this collectable!", "COLLECTABLES", 5, RL_NotificationType.ERROR);
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_CollectableError(string errorMessage)
    {
        if(RL_Utils.IsDedicatedServer()) return;
        RL_Utils.Notify("Failed to collect item: " + errorMessage, "COLLECTABLES", 5, RL_NotificationType.ERROR);
    }
}
