class RL_CallbackLoadBaseShop : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

		if(scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && data)
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, data);
	}
}