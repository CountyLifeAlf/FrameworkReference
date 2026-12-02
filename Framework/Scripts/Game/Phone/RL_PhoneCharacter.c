modded class SCR_ChimeraCharacter
{ 
    protected Managed m_callbackWidget;
    protected string m_callbackFunction;
    
    void GetPlayerList(Managed callbackWidget, string callbackFunction, bool showPolice = true, bool showSameGang = true)
    {
        m_callbackWidget = callbackWidget;
        m_callbackFunction = callbackFunction;
        Rpc(RpcAsk_GetPlayerList, RL_Utils.GetPlayerId(), true, true);
    }
    protected ref array<int> m_playerList;
    protected ref array<string> m_nameList;
    // Character IDs matching m_playerList by index; resolved on the server so they work outside streaming range
    protected ref array<string> m_characterIdList;
    array<string> GetCharacterIdList()
    {
        return m_characterIdList;
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetPlayerList(int requestorId, bool showPolice, bool showSameGang)
    {
        RL_Utils.LogRpcAsk("RpcAsk_GetPlayerList", this);
		if (IsDeleted()) return;
        m_playerList = {};
        m_nameList = {};
        m_characterIdList = {};
        array<ref RL_PlayerData> tempSortingList = {};

        //array<int> playerList = {};
		//GetGame().GetPlayerManager().GetPlayers(playerList);
        PlayerManager playerManager = GetGame().GetPlayerManager();
        if(!playerManager) return;
        array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
            if(!character || character.IsDeleted())
                continue;
            string playerName = character.GetCharacterName();
            if(!playerName || playerName == "")
                continue;
            int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
            // Dont include the current player
            if(playerId == requestorId)
                continue;

            if(!showPolice && character.IsPolice())
                continue;

            if (!showSameGang && this.GetGangId() != -1 && this.GetGangId() == character.GetGangId())
                continue;
            
            tempSortingList.Insert(RL_PlayerData(playerId, playerName, character.GetCharacterId()));
        }
        tempSortingList.Sort();
        foreach (RL_PlayerData o: tempSortingList) {
            //Print("[RL_PhoneCharacter] RpcAsk_GetPlayerList foreach loop 2");
            m_playerList.Insert(o.m_iPlayerId);
            m_nameList.Insert(o.m_sName);
            m_characterIdList.Insert(o.m_sCharacterId);
        }
        Rpc(RpcDo_GetPlayerListCallback, m_playerList, m_nameList, m_characterIdList);
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_GetPlayerListCallback(array<int> playerList, array<string> nameList, array<string> characterIdList)
    {
        if(RL_Utils.IsDedicatedServer()) return;
        m_characterIdList = characterIdList;
        ScriptModule scriptModule = GetGame().GetScriptModule();
        if(scriptModule && m_callbackWidget && m_callbackFunction)    
            scriptModule.Call(m_callbackWidget, m_callbackFunction, true, null, playerList, nameList);
    }
} 
class RL_PlayerData
{
    int m_iPlayerId;
    string m_sCharacterId;

    [SortAttribute()]
    string m_sName;

    void RL_PlayerData(int playerId, string playerName, string characterId = "")
    {
        m_iPlayerId = playerId;
        m_sName = playerName;
        m_sCharacterId = characterId;
    }
}