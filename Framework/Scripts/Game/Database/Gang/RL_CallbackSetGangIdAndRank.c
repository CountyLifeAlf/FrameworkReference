class RL_CallbackSetGangIdAndRank : RL_RestCallback
{
    override void OnSuccessOld(string data, int dataSize)
    {
        
        bool success = true;
        RL_SetGangIdAndRankData castedResults = new RL_SetGangIdAndRankData();
        castedResults.ExpandFromRAW(data);
        
        if (!castedResults) return;

        string characterId = castedResults.cid.ToString();
        SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
        if(character && castedResults)
        {
            character.SetGangId(castedResults.gangId);
            character.SetGangRank(castedResults.gangRank);
        }

        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

        if(scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && data)
            scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, success, data);
        
    }
}
class RL_SetGangIdAndRankData : JsonApiStruct
{
    int cid = 0;
    int gangId = 0;
    int gangRank = 0;

    void RL_SetGangIdAndRankData()
    {
        RegV("cid");
        RegV("gangId");
        RegV("gangRank");
    }
}
