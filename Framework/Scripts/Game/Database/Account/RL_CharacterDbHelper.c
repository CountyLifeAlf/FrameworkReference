class RL_CharacterDbHelper : RL_DbHelper
{
	protected static ref RL_CharacterDbHelper m_selfRef;
	static ref RL_CharacterDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_CharacterDbHelper();
		return m_selfRef;
	}

	// Extended callback for character reload with extra context
	void LoadCharacterWithContext(Managed callbackThis, string callbackFunction, string uid, string cid, RplId playerRplId, string contextIdentityId, string contextCharacterId)
	{
		Tuple3<RplId, string, string> context(playerRplId, contextIdentityId, contextCharacterId);
		
		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

		newCallback.SetRequestPath("fetchcharacter/" + uid + "/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_CharacterDbHelper: Rest context not initialized (LoadCharacterWithContext)", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void LoadCharacters(Managed callbackThis, string callbackFunction, string uid)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("fetchcharacters/" + uid);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void LoadCharacter(Managed callbackThis, string callbackFunction, string uid, string cid)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("fetchcharacter/" + uid + "/" + cid);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_CharacterDbHelper: Rest context not initialized 1", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}


	void AddCharacter(Managed callbackThis, string callbackFunction, RL_CharacterAccount character)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("insertcharacter");

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 2", LogLevel.ERROR);
            return;
        }

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("name", character.GetName());
		jsonCtx.WriteValue("age", character.GetAge());
		jsonCtx.WriteValue("uid", character.GetIdentityId());
		jsonCtx.WriteValue("prefab", character.GetPrefab());

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	void TransactMoney(string cid, int cashUpdate = 0, int bankUpdate = 0, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		if (!callbackThis) callbackThis = this;
		//Print("[RL_CharacterDbHelper] TransactMoney start");
		if (!cid || cid == "-1" || cid == "")
			return;

		RL_CallbackTransactMoney newCallback = new RL_CallbackTransactMoney();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

		newCallback.SetRequestPath("transactmoney/" + cid);
		
		AddToCallbackCache(newCallback);
		
        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 3", LogLevel.ERROR);
            return;
        }

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(cid);
		if(!character || character.IsDeleted())
		{
			PrintFormat("[RL_CharacterDbHelper] TransactMoney no character found, CID %1, Callback %2", cid, callbackFunction);
			return;
		}
		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("cash_update", cashUpdate);
		jsonCtx.WriteValue("bank_update", bankUpdate);
		//Print("[RL_CharacterDbHelper] TransactMoney GetOrigin");
		jsonCtx.WriteValue("location", character.GetOrigin().ToString());
		jsonCtx.WriteValue("callback", callbackFunction);

		if(RL_DBHelperCheckIfNotServer()) return;
		//Print("[RL_CharacterDbHelper] TransactMoney pre-Post");
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
		PrintFormat("[RL_CharacterDbHelper] TransactMoney end callbackFunction=%1", callbackFunction);
	}


	void DropCash(SCR_ChimeraCharacter character) {
		if(!character || character.IsDeleted()) return;
		int amount = character.GetCash();
		string characterId = character.GetCharacterId();
		if(amount < 1 || characterId == string.Empty) return;

		//Spawn money a bit away from dead body
		vector mat[4];
		character.GetTransform(mat);
		vector playerOrgin = character.GetOrigin();
		if (!playerOrgin) 
		{
			Print("DropCash no origin");
			return;
		}
		playerOrgin = playerOrgin + (mat[2] * 1); // mat[2] is forward vector, multiply by 1 meter

		Tuple3<string, int, vector> context(characterId, amount, playerOrgin);
		TransactMoney(characterId, (-amount), 0, this, "DropCashCallback", context);
	}

	void DropCashCallback(bool success, Managed context)
	{
		Print("DropCashCallback");
		if (!success || !context)
		{
			Print("DropCashCallback failed to remove cash", LogLevel.ERROR);
			return;
		}
		Tuple3<string, int, vector> typedContext = Tuple3<string, int, vector>.Cast(context);
		if(!typedContext) return;

		//Print("DropCashCallback " + typedContext.param1 + " " + typedContext.param2);
		ResourceName prefabName = "{9D11935DAD20B182}Prefabs/Items/Currencies/DroppedCash.et";
		IEntity droppedCashEntity = EPF_Utils.SpawnEntityPrefab(prefabName, typedContext.param3);

		RL_DroppedCashComponent droppedCashComponent = RL_Comp<RL_DroppedCashComponent>.Find(droppedCashEntity);
		if (!droppedCashComponent)
			return;

		droppedCashComponent.SetProps(typedContext.param1, typedContext.param2);
	}


	void AdjustJailTime(string cid, int jailTime = 0, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		RL_CallbackAdjustJailTime newCallback = new RL_CallbackAdjustJailTime();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("adjustjailtime/" + cid);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 4", LogLevel.ERROR);
            return;
        }

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("jail_time", jailTime);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	void AddLicense(string characterId, string license, Managed callbackThis = null, string callbackFunction = "")
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("addlicense/" + characterId + "/" + license);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 6", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}
	void RemoveLicense(string characterId, string license, Managed callbackThis = null, string callbackFunction = "")
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("removelicense/" + characterId + "/" + license);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized RemoveLicense", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}

	void AddRecipe(string characterId, string recipe, Managed callbackThis = null, string callbackFunction = "")
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath("addrecipe/" + characterId + "/" + recipe);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 9", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}

	void PlayerLog(string characterId, string logType, string logData) {
		PlayerLog_S(characterId, logType, logData);
		//GetGame().GetCallqueue().CallLater(PlayerLog_S, 1, false, characterId, logType, logData);
	}

	protected void PlayerLog_S(string characterId, string logType, string logData)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("playerlog/" + characterId);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 11", LogLevel.ERROR);
            return;
        }

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("log_type", logType);
		jsonCtx.WriteValue("log_data", logData);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	void SetApartmentId(string characterId, int apartmentId)
	{
		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("setapartmentid/" + characterId + "/" + apartmentId);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 12", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}

	void UpdatePlayTime(string characterId, string characterUid, int totalPlayTime, bool disconnected = false)
	{
		if (totalPlayTime < 1 || characterId == "" || characterUid == "")
			return;

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("updateplaytime/" + characterId + "/" + characterUid + "/" + totalPlayTime + "/" + disconnected);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 13", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void UpdateAllPlayTimes()
	{
		if (!m_restContext) {
			Print("[RL_CharacterDbHelper] UpdateAllPlayTimes: Rest context not initialized", LogLevel.ERROR);
			return;
		}

		m_restContext.SetHeaders(m_baseHeaders);
		string requestURL = "updateallplaytimes";

		array<int> characterIds = {};
		array<int> playTimes = {};
		array<int> factionActivity = {};
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();

		foreach (SCR_ChimeraCharacter character : characters) {
			//Print("[RL_CharacterDbHelper] UpdateAllPlayTimes foreach loop");
			if (!character || character.IsDeleted())
				continue;

			string characterId = character.GetCharacterId();
			if (!characterId || characterId == "-1")
				continue;

			characterIds.Insert(characterId.ToInt(0));
			playTimes.Insert(character.GetTotalPlayTime());

			if (character.GetCurrentFaction() != "") {
				factionActivity.Insert(character.GetFactionActivity(true));
			} else {
				factionActivity.Insert(0);
			}
		}

		if (characterIds.Count() < 1)
			return;

		if (characterIds.Count() != (playTimes.Count() + factionActivity.Count()) / 2)
		{
			Print("[RL_CharacterDbHelper] UpdateAllPlayTimes: playTimes array count mismatch, aborting");
			return;
		}

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("ids", string.Format("%1|", SCR_StringHelper.Join("|", characterIds)));
		jsonCtx.WriteValue("pts", string.Format("%1|", SCR_StringHelper.Join("|", playTimes)));
		jsonCtx.WriteValue("fa", string.Format("%1|", SCR_StringHelper.Join("|", factionActivity)));
		string outputJson = jsonCtx.SaveToString();

		//Print(outputJson);
		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath(requestURL);

		AddToCallbackCache(newCallback);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), outputJson);
	}

	void UpdateOnlineState(string characterUid, bool disconnected = false, bool reset = false)
	{
		if (characterUid == "")
			return;

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("updateonline/" + characterUid + "/" + disconnected + "/" + reset);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 14", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void UpdateLastLogin(string characterId)
	{
		if (characterId == "")
			return;

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("updatelastlogin/" + characterId);

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 15", LogLevel.ERROR);
            return;
        }

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	void LogCrimeHistory(string characterId, string charge, int ticketAmount, int jailTimeAmount, string officerChargingId, string arrestNotes = "", string licenseRevoked = "")
	{
		if (characterId == "" || officerChargingId == "")
			return;
		RL_MdtRecordsService.Forget(characterId);

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("logcrimehistory");

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 16", LogLevel.ERROR);
            return;
        }

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("cid", characterId.ToInt());
		jsonCtx.WriteValue("charge", charge);
		jsonCtx.WriteValue("ticket_amount", ticketAmount);
		jsonCtx.WriteValue("jail_time_amount", jailTimeAmount);
		jsonCtx.WriteValue("officer_charging_cid", officerChargingId.ToInt());
		jsonCtx.WriteValue("notes", arrestNotes);
		jsonCtx.WriteValue("license_revoked", licenseRevoked);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}

	//! A plain callback, or one that also gets the context back when a context is given
	protected RL_RestCallback NewTicketCallback(Managed callbackThis, string callbackFunction, Managed context)
	{
		if (callbackThis && callbackFunction && context)
		{
			RL_RestCallbackAndContext contextCallback = new RL_RestCallbackAndContext();
			contextCallback.SetCallback(callbackThis, callbackFunction, context);
			return contextCallback;
		}

		RL_RestCallback callback = new RL_RestCallback();
		if (callbackThis && callbackFunction)
			callback.SetCallback(callbackThis, callbackFunction);
		else
			callback.SetCallback(this, "EmptyHelperCallback");
		return callback;
	}

	void GetTicketAmount(string characterId, int ticketId, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		if (characterId == "" || ticketId < 1)
			return;

		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction, context);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

		newCallback.SetRequestPath("getticketamount/" + characterId + "/" + ticketId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_CharacterDbHelper: Rest context not initialized (GetTicketAmount)", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	//! context: given, the callback is (bool success, string data, Managed context) (RL_RestCallbackAndContext)
	void GetUnpaidTickets(string characterId, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		if (characterId == "")
			return;

		RL_RestCallback newCallback = NewTicketCallback(callbackThis, callbackFunction, context);

		newCallback.SetRequestPath("getunpaidtickets/" + characterId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_CharacterDbHelper: Rest context not initialized (GetUnpaidTickets)", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	//! context: given, the callback is (bool success, string data, Managed context) (RL_RestCallbackAndContext)
	void PayTicket(string characterId, int ticketId, Managed callbackThis = null, string callbackFunction = "", Managed context = null)
	{
		if (characterId == "" || ticketId < 1)
			return;
		RL_MdtRecordsService.Forget(characterId);

		RL_RestCallback newCallback = NewTicketCallback(callbackThis, callbackFunction, context);

		newCallback.SetRequestPath("payticket/" + characterId + "/" + ticketId);

		AddToCallbackCache(newCallback);

		if (!m_restContext)
		{
			Print("RL_CharacterDbHelper: Rest context not initialized (PayTicket)", LogLevel.ERROR);
			return;
		}

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), "");
	}

	void UpdateCurrentFaction(string characterId, string newFaction = "", int factionActivity = 0, bool signout = false)
	{
		if (characterId == "")
			return;

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("updatecurrentfaction");

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_CharacterDbHelper: Rest context not initialized 17", LogLevel.ERROR);
            return;
        }

		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("cid", characterId.ToInt());
		jsonCtx.WriteValue("name", newFaction);
		jsonCtx.WriteValue("activity", factionActivity);
		jsonCtx.WriteValue("signout", signout);

		if(RL_DBHelperCheckIfNotServer()) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), jsonCtx.SaveToString());
	}
	
	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_CharacterDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}
}
