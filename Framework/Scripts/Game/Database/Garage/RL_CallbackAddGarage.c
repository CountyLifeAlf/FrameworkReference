class RL_CallbackAddGarage : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
            RL_GarageItem castedResults = new RL_GarageItem();
		    castedResults.ExpandFromRAW(data);
            if(!castedResults)
            {
                Print("[RL_CallbackAddGarage] OnSuccessOld no castedResults");
                return;
            }
            bool success = castedResults.GetVehicleId();
            ArmaReforgerScripted game = GetGame();
            if (!game) return;
            ScriptModule scriptModule = game.GetScriptModule();

            if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty && castedResults.GetVehicleId())
                scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, success, castedResults.GetVehicleId(), m_callbackContext);
	}
}
