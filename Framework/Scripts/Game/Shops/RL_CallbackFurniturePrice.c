class RL_CallbackFurniturePrice : RL_RestCallback
{
    override void OnSuccessOld(string data, int dataSize)
    {
        bool success = true;
        int price = 0;
        if (data != "")
        {
            JsonLoadContext jsonCtx = new JsonLoadContext();
            if (jsonCtx.LoadFromString(data))
            {
                jsonCtx.ReadValue("price", price);
            }
        }

        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

        if(m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && scriptModule)
            scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, success, price);
    }
}
