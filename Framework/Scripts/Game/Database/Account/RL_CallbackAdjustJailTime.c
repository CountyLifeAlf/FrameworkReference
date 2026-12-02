class RL_CallbackAdjustJailTime : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		bool success = true;
		RL_JailData castedResults = new RL_JailData();
		castedResults.ExpandFromRAW(data);
		if(!castedResults) return;

        ArmaReforgerScripted game = GetGame();
        if (!game) return;
        ScriptModule scriptModule = game.GetScriptModule();
		if (!scriptModule) return;

		if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty)
		{
			if (m_callbackContext)
			{
				scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, success, castedResults.jailTime, m_callbackContext);
			} else {
				scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, success, castedResults.jailTime, null);
			}
		}

		string characterId = castedResults.id.ToString();
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (!character || character.IsDeleted())
			return;
		scriptModule.Call(character, "AdjustJailTimeCallback", false, null, castedResults.jailTime);
	}

}

class RL_JailData : JsonApiStruct
{
	int id = 0;
	int jailTime = 0;

	void RL_JailData()
	{
		RegV("id");
		RegV("jailTime");
	}

}
