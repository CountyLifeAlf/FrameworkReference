class RL_PaycheckDbHelper : RL_DbHelper
{
    protected static ref RL_PaycheckDbHelper m_selfRef;
	static ref RL_PaycheckDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_PaycheckDbHelper();
		return m_selfRef;
	}

	// Paycheck stuff
	protected static const int paycheckAmount = 350;
	protected static const int paycheckAmountEMS = 2000;
	protected static const int paycheckAmountPolice = 800;
	protected static const int paycheckAmountDPW = 1800;

	protected static const int paycheckXpAmount = 20;

	protected static const float paycheckRankBonusPolice = 160;
	protected static const float paycheckRankBonusEms = 160;
	protected static const float paycheckRankBonusDPW = 160;
	protected static const string notifyTitleText = "PAYCHECK";
	protected static const string notifyText = "You have received a paycheck for $";

	void GivePaychecks()
	{
		if (!m_restContext) {
			Print("RL_PaycheckDbHelper: Rest context not initialized", LogLevel.ERROR);
			return;
		}

		RL_CallbackPaycheckLoop newCallback = new RL_CallbackPaycheckLoop();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("paycheckloop");

		AddToCallbackCache(newCallback);

		array<int> characterIds = {};
		array<int> amounts = {};
		array<int> playTimes = {};
		array<int> expCatagories = {};
		array<int> exps = {};
		array<int> factionActivity = {};

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		if(!characters) return;
		foreach (SCR_ChimeraCharacter character : characters) {
			//Print("[RL_PaycheckDbHelper] GivePaychecks foreach loop");
			if (!character || character.IsDeleted())
				continue;

			string characterId = character.GetCharacterId();
			if (!characterId || characterId == "-1")
				continue;

			characterIds.Insert(characterId.ToInt(0));
			playTimes.Insert(character.GetTotalPlayTime());

			int amount = paycheckAmount;
			int expAmount = paycheckXpAmount;
			int expCatagory = RL_SkillsCategory.CHARACTER;

			if (character.IsPolice())
			{
				amount = Math.Round(Math.Min(paycheckAmountPolice + (paycheckRankBonusPolice * (character.GetPoliceRank() - 1)), paycheckAmountPolice * 2));
			}
			else if (character.IsMedic())
			{
				amount = Math.Round(Math.Min(paycheckAmountEMS + (paycheckRankBonusEms * (character.GetMedicRank() - 1)), paycheckAmountEMS * 2));
			} else if (character.IsDpw()) {
				amount = Math.Round(Math.Min(paycheckAmountDPW + (paycheckRankBonusDPW * (character.GetDpwRank() - 1)), paycheckAmountDPW * 2));
			}

			if (character.GetCurrentFaction() != "") {
				factionActivity.Insert(character.GetFactionActivity(true));
			} else {
				factionActivity.Insert(0);
			}

			amounts.Insert(amount);
			expCatagories.Insert(expCatagory);
			exps.Insert(expAmount);
			// The backend adds this XP itself: count it here too, so a paycheck that brings a level plays the chime
			character.ServerNoteSkillXp(expCatagory, expAmount);

			character.Notify(notifyText + amount, notifyTitleText, 5, RL_NotificationType.PRIMARY);
		}

		if (characterIds.Count() < 1)
			return;

		if (characterIds.Count() != (amounts.Count() + playTimes.Count() + expCatagories.Count() + exps.Count() + factionActivity.Count()) / 5)
		{
			Print("RL_PaycheckDbHelper: Paycheck array count mismatch, aborting");
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("ids", string.Format("%1|", SCR_StringHelper.Join("|", characterIds)));
		jsonCtx.WriteValue("am", string.Format("%1|", SCR_StringHelper.Join("|", amounts)));
		jsonCtx.WriteValue("pts", string.Format("%1|", SCR_StringHelper.Join("|", playTimes)));
		jsonCtx.WriteValue("xpc", string.Format("%1|", SCR_StringHelper.Join("|", expCatagories)));
		jsonCtx.WriteValue("xp", string.Format("%1|", SCR_StringHelper.Join("|", exps)));
		jsonCtx.WriteValue("fa", string.Format("%1|", SCR_StringHelper.Join("|", factionActivity)));
		string outputJson = jsonCtx.SaveToString();

		//Print(outputJson);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), outputJson);
	}
		
	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_PaycheckDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}

class RL_CallbackPaycheckLoop : RL_RestCallback
{
	override void OnSuccessOld(string data, int dataSize)
	{
		PrintFormat("RL_PaycheckDbHelper: Paycheck success data=%1", data);
	}

	override void OnErrorOld(int errorCode)
	{
		Print(string.Format("RL_PaycheckDbHelper: Paycheck failed. Error code: %1", errorCode), LogLevel.ERROR);
	}
}
