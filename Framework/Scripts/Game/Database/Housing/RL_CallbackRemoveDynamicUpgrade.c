class RL_CallbackRemoveDynamicUpgrade : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		PrintFormat("[CallbackRemoveDynamicUpgrade] OnSuccess called with data: %1", data);
        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

		if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty)
		{
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, data);
		}
	}

	override void OnErrorOld(int errorCode)
	{
		PrintFormat("[CallbackRemoveDynamicUpgrade] OnError called with code: %1", errorCode);
        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();

		if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty)
		{
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, "");
		}
	}
}