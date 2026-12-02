class RL_JailTimeDbHelper : RL_DbHelper
{
    protected static ref RL_JailTimeDbHelper m_selfRef;
	static ref RL_JailTimeDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_JailTimeDbHelper();
		return m_selfRef;
	}

	void UpdateJailTimes(array<SCR_ChimeraCharacter> characters)
	{
		if (!m_restContext) {
			Print("RL_JailTimeDbHelper: Rest context not initialized", LogLevel.ERROR);
			return;
		}
		RL_JailManagerComponent jailManager = RL_JailManagerComponent.GetInstance();
		RL_CallbackJailTimeLoop newCallback = new RL_CallbackJailTimeLoop();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("jailtimeloop");

		AddToCallbackCache(newCallback);

		array<int> characterIds = {};
		array<int> issueWarrantIds = {};

		foreach (SCR_ChimeraCharacter character : characters) {
			//Print("[RL_JailTimeDbHelper] UpdateJailTimes foreach loop");
			if (!character || character.IsDeleted())
				continue;

			string characterId = character.GetCharacterId();
			if (!characterId || characterId == "-1")
				continue;

			SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
			if (!cController) continue;

			if (cController.GetLifeState() == ECharacterLifeState.DEAD)
				continue;

			int jailTime = character.GetJailTime();
			if (!jailTime || jailTime <= 0)
				continue;

			if (jailManager && jailManager.IsOutsideJailBounds(character))
			{
				character.SetHasWarrant(true);
				issueWarrantIds.Insert(characterId.ToInt(0));
				character.AdjustJailTimeCallback(0);
			} else {
				jailTime--;
				characterIds.Insert(characterId.ToInt(0));
				bool bReleaseFromJail = (jailTime) <= 0;
				character.AdjustJailTimeCallback(jailTime);
				if (bReleaseFromJail) {
					character.AdjustJailTimeCallback(0);
					character.ReleaseFromJail();
				} else {
					character.AdjustJailTimeCallback(jailTime);
				}
			}
		}

		int ccount = characterIds.Count();
		int wcount = issueWarrantIds.Count();

		if (ccount < 1 && wcount < 1)
			return;

		JsonSaveContext jsonCtx = new JsonSaveContext();

		jsonCtx.WriteValue("ids", string.Format("%1|", SCR_StringHelper.Join("|", characterIds)));
		jsonCtx.WriteValue("wids", string.Format("%1|", SCR_StringHelper.Join("|", issueWarrantIds)));
		jsonCtx.WriteValue("wcrime", RL_CrimeLaws.JAIL_ESCAPE_CRIME_ID);

		string outputJson = jsonCtx.SaveToString();

		//Print(outputJson);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), outputJson);
	}
    	
	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_JailTimeDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}

class RL_CallbackJailTimeLoop : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		PrintFormat("RL_JailTimeDbHelper: Update jail time success data=%1", data);
	}

	override void OnErrorOld(int errorCode)
	{
		Print(string.Format("RL_JailTimeDbHelper: Update jail time failed. Error code: %1", errorCode), LogLevel.ERROR);
	}
}
