class RL_RestCallbackAndContext : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		ArmaReforgerScripted game = GetGame();
		if (!game) return;
		ScriptModule scriptModule = game.GetScriptModule();
		if (!scriptModule) return;

		if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && m_callbackContext)
		{
			IEntity entityCheck = IEntity.Cast(m_callbackThis);
			if (entityCheck && entityCheck.IsDeleted())
			{
				PrintFormat("[RL_CB_CRASH] STALE ENTITY in CtxOnSuccessOld! func=%1 path=%2", m_callbackFunction, m_sRequestPath);
				return;
			}
			PrintFormat("[RL_CB_DEBUG] PRE CtxOnSuccessOld Call func=%1 path=%2", m_callbackFunction, m_sRequestPath);
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, data, m_callbackContext);
			if (m_callbackFunction) PrintFormat("[RL_CB_DEBUG] POST CtxOnSuccessOld Call func=%1", m_callbackFunction);
		}
	}

	override void OnErrorOld(int errorCode)
	{
		PrintFormat("[RL_RestCallback] shits broke errorCode=%1 m_callbackFunction=%2 m_sRequestPath=%3", errorCode, m_callbackFunction, m_sRequestPath);
		ArmaReforgerScripted game = GetGame();
		if (!game) return;
		ScriptModule scriptModule = game.GetScriptModule();
		if (!scriptModule) return;

		if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && m_callbackContext)
		{
			IEntity entityCheck = IEntity.Cast(m_callbackThis);
			if (entityCheck && entityCheck.IsDeleted())
			{
				PrintFormat("[RL_CB_CRASH] STALE ENTITY in CtxOnErrorOld! func=%1 path=%2", m_callbackFunction, m_sRequestPath);
				return;
			}
			PrintFormat("[RL_CB_DEBUG] PRE CtxOnErrorOld Call func=%1 path=%2", m_callbackFunction, m_sRequestPath);
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, "", m_callbackContext);
			if (m_callbackFunction) PrintFormat("[RL_CB_DEBUG] POST CtxOnErrorOld Call func=%1", m_callbackFunction);
		}
	}
}
