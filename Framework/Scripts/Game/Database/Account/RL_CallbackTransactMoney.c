class RL_CallbackTransactMoney : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		bool success = true;
		RL_MoneyData castedResults = new RL_MoneyData();
		castedResults.ExpandFromRAW(data);
		if (!castedResults) return;

        ArmaReforgerScripted game = GetGame();
        if (!game) return;
		ScriptModule scriptModuleOne = game.GetScriptModule();
		if (!castedResults || !scriptModuleOne) return;

		int newCash = castedResults.cash;
		int newBank = castedResults.bank;

		if (castedResults.id == 0 && newCash == 0 && newBank == 0)
			success = false;

		if (m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && m_callbackContext)
		{
			PrintFormat("[RL_CB_DEBUG] PRE TransactMoney Call func=%1", m_callbackFunction);
			scriptModuleOne.Call(m_callbackThis, m_callbackFunction, false, null, success, m_callbackContext);
			PrintFormat("[RL_CB_DEBUG] POST TransactMoney Call func=%1", m_callbackFunction);
		}
		if (!success) return;
		if(!castedResults.id || castedResults.id < 1) return;
		string characterId = castedResults.id.ToString();
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (!character || character.IsDeleted()) return;
		ScriptModule scriptModuleTwo = game.GetScriptModule();
		if(!scriptModuleTwo) return;

		PrintFormat("[RL_CB_DEBUG] PRE TransactMoneyCallback charId=%1", characterId);
		scriptModuleTwo.Call(character, "TransactMoneyCallback", false, null, newCash, newBank);
		PrintFormat("[RL_CB_DEBUG] POST TransactMoneyCallback charId=%1", characterId);
	}

	override void OnErrorOld(int errorCode)
	{
		PrintFormat("[RL_CallbackTransactMoney] error errorCode=%1 func=%2 path=%3", errorCode, m_callbackFunction, m_sRequestPath);
		ArmaReforgerScripted game = GetGame();
		if (!game) return;
		ScriptModule scriptModule = game.GetScriptModule();
		if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && m_callbackContext)
		{
			IEntity entityCheck = IEntity.Cast(m_callbackThis);
			if (entityCheck && entityCheck.IsDeleted())
			{
				PrintFormat("[RL_CB_CRASH] STALE ENTITY in TransactMoney OnErrorOld! func=%1 path=%2", m_callbackFunction, m_sRequestPath);
				return;
			}
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, m_callbackContext);
		}
	}

	void ~RL_CallbackTransactMoney() {
		Print("[RL_CallbackTransactMoney] Deleted");
	}

}

class RL_MoneyData : JsonApiStruct
{
	int id = 0;
	int cash = 0;
	int bank = 0;

	void RL_MoneyData()
	{
		RegV("id");
		RegV("cash");
		RegV("bank");
	}

}
