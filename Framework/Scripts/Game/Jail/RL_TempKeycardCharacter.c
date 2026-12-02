modded class SCR_ChimeraCharacter
{
    protected int m_iKeyCardTimeLimit = 600; // seconds, 10 minutes
    protected float m_fKeyCardChance  = 0.02;
    protected float m_fShankChance    = 0.1;

    [RplProp()]
    protected int m_iKeycardExpireTime = 0;

    void RollJailLoot()
    {
        Rpc(RpcAsk_RollJailLoot);
    }
    
    bool HasTempKeycard()
    {
        return m_iKeycardExpireTime > 0 && RL_Utils.GetSyncedUnixTime() < m_iKeycardExpireTime;
    }
    void ResetTempKeyCard()
    {
        PrintFormat("[RL_TempKeycardCharacter] Character ID %1 reset temp keycard", this.GetCharacterId());
        m_iKeycardExpireTime = 0;
        Replication.BumpMe();
    }
    void AskResetTempKeycard(IEntity target)
    {
        Rpc(RpcAsk_ResetTempKeycard, EPF_NetworkUtils.GetRplId(target));
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_ResetTempKeycard(int targetRplId)
    {
        RL_Utils.LogRpcAsk("RpcAsk_ResetTempKeycard", this);
		if (IsDeleted()) return;
        IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetRplId);
        if(!targetEntity) return;
        SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(targetEntity);
        if(!targetCharacter) return;
        targetCharacter.ResetTempKeyCard();
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_RollJailLoot()
    {
        RL_Utils.LogRpcAsk("RpcAsk_RollJailLoot", this);
		if (IsDeleted()) return;
        SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
        if(!character || character.IsDeleted() || character.GetJailTime() < 1) return;

        RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

        float keycardChance = m_fKeyCardChance + RL_PerksUtils.GetFlatBonus(character, "DUMPSTER_DIVER", {0.02});
        float keycardRoll = Math.RandomFloat01();
        if (keycardRoll <= keycardChance)
        {
            m_iKeycardExpireTime = System.GetUnixTime() + m_iKeyCardTimeLimit;
            Replication.BumpMe();
            character.Notify("You found a keycard, run before it gets disabled", "WOW", 5, RL_NotificationType.SUCCESS);
            string sLog = string.Format("[RL_TempKeycardCharacter] Character ID %1 found a temp keycard with jailtime %2", character.GetCharacterId(), character.GetJailTime());
            Print(sLog);
            characterHelper.PlayerLog(character.GetCharacterId(), "Keycard", sLog);
        }

        float shankChance = m_fShankChance + RL_PerksUtils.GetFlatBonus(character, "SHANKER", {0.10});
        float shankRoll = Math.RandomFloat01();
        if (shankRoll <= shankChance)
        {
            int added = RL_InventoryUtils.AddAmount(character, "{CDE2FCFF8E4B5824}Prefabs/Weapons/MeleeOneHanded/Shank.et", 1, false, "jail_shank", character.GetCharacterId().ToInt());
            if (added > 0)
            {
                character.Notify("You found a shank hidden in the trash!", "wtfffff", 5, RL_NotificationType.SUCCESS);
                string sLog = string.Format("[RL_TempKeycardCharacter] Character ID %1 found a shank with jailtime %2", character.GetCharacterId(), character.GetJailTime());
                Print(sLog);
                characterHelper.PlayerLog(character.GetCharacterId(), "Shank", sLog);
            }
        }
    }
}
