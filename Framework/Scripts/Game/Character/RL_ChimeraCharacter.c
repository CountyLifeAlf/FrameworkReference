modded class SCR_ChimeraCharacter {
	protected ref ScriptInvokerVoid m_OnAccountUpdated;

	[RplProp()]
	protected string m_sIdentityId = "";
	[RplProp()]
	protected string m_sCharacterId = "";
	[RplProp()]
	protected string m_sName = "";
	[RplProp()]
	protected int m_iAge = 0;
	[RplProp()]
	protected int m_iCash = 0;
	[RplProp()]
	protected int m_iBank = 0;
	[RplProp()]
	protected int m_iJailTime = 0;
	[RplProp()]
	protected string m_sLicenses = "";
	[RplProp()]
	protected string m_sRecipes = "";
	[RplProp()]
	protected int m_gangId = -1;
	[RplProp()]
	protected int m_gangRank = -1;
	[RplProp()]
	protected int m_aparmentId = 0;
	[RplProp()]
	protected string m_sApartment = "";
	[RplProp()]
	protected bool m_bSeatBelt = false;
	[RplProp()]
	protected int m_iConnectedAt = 0;
	[RplProp()]
	protected int m_iTotalPlayTime = 0;
	[RplProp()]
	protected bool m_bHasWarrant = false;
	[RplProp()]
	protected ref array<string> m_aPerkChainIds;
	[RplProp()]
	protected ref array<int> m_aPerkTierLevels;

	protected vector m_vHouseBoundsMin;
	protected vector m_vHouseBoundsMax;
	protected bool m_bHasHouseBounds = false;
	protected IEntity m_eHouseEntity;
	[RplProp()]
	protected string m_sOwnedHouseId = "";

	[RplProp()]
	protected bool m_bCanOpenInventory = true;
	[RplProp()]
	protected string m_sCurrentJob = "";
	[RplProp()]
	protected string m_sCFaction = "";
	[RplProp()]
	protected int m_iCFactionRank = 0;
	[RplProp()]
	protected int m_iCFactionDept = 0;
	[RplProp()]
	protected int m_iCFactionType = 0;
	[RplProp()]
	protected bool m_bPoliceTraining = false;

	protected int m_iCFactionSignedonAt = 0;
	protected int m_iCFactionTotalActivity = 0;
	protected int m_iCFactionLastActivity = 0;
	protected ref array<ref RL_FactionsData> m_aFactions = {};

	[RplProp()]
	protected int m_iDonatorLevel = 0;
	[RplProp()]
	protected int m_iAdminLevel = 0;

	protected bool m_bInGM = false;

	protected int m_iLastShotTimestamp = 0;

	protected static const int NewPlayerPlayTime = 172800;

	void InitCharacterServer(RL_CharacterAccount account) {
		//RegisterWeaponEventHandlers();

		m_sIdentityId = account.GetIdentityId();
		m_sCharacterId = account.GetCharacterId();
		m_sName = account.GetName();
		m_iAge = account.GetAge();
		m_iJailTime = account.GetJailTime();

		m_sCurrentJob = account.GetCurrentJob();
		m_sCFaction = account.GetCurrentFaction();

		m_sLicenses = account.GetLicenses();
		m_sRecipes = account.GetRecipes();
		m_gangId = account.GetGangId();
		m_gangRank = account.GetGangRank();
		m_aparmentId = account.GetApartmentLocationId();
		m_sApartment = account.GetApartment();
		m_iConnectedAt = account.GetConnectedAt();
		m_iTotalPlayTime = account.GetPlayTime();
		m_bHasWarrant = account.GetHasWarrant();
		SCR_ChimeraCharacter.Cast(this).LoadPerkTiersFromAccount(account);
		m_iDonatorLevel = account.GetDonatorLevel();
		m_iAdminLevel = account.GetAdminLevel();

		if (!HasHouseBounds()) InitializeHouseData(account.GetOwnedHouseId(), account.GetOwnedHousePrefab());

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(this);
		if(keysComp) keysComp.SyncKeysToOwner();

		m_aFactions = account.GetFactions();

		if (m_sCFaction != "" && !SetCurrentFaction(m_sCFaction)) Print("Invalid Faction:" + m_sCFaction);

		Replication.BumpMe();

		RL_RadioUtils.SetRandomFrequency(this);
	}

	void InitCharacterLocal() {
		// Make an empty transaction to refresh hud
		int randomDelay = Math.RandomInt(1, 1500);
		GetGame().GetCallqueue().CallLater(LocalTransactMoney, randomDelay, false, 0, 0, "", RplId.Invalid());
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if(character) {
			GetGame().GetCallqueue().CallLater(character.FetchSkills, randomDelay*2, false);
			character.InitAnimationKeyBinds();
		}
		m_bSeatBelt = false;
		GetGame().GetCallqueue().CallLater(CreateOwnedHouseMarker, 10000, false);
		RL_MapUIComponent.UnstreamInvsibleMarkers();
		RL_RadioUtils.SetPhoneTransceiverMute(this, true);
		RL_PhoneSettings.LoadPhoneSettings();
	}

	ScriptInvokerVoid GetOnAccountUpdated() {
		if (!m_OnAccountUpdated) m_OnAccountUpdated = new ScriptInvokerVoid();
		return m_OnAccountUpdated;
	}

	void InvokeOnAccountUpdated() {
		if (m_OnAccountUpdated) m_OnAccountUpdated.Invoke();
	}

	void SetInGM(bool newState) { m_bInGM = newState; }
	bool IsInGM() { return m_bInGM; }

	int GetAdminLevel() { return m_iAdminLevel; }
	int GetDonatorLevel() { return m_iDonatorLevel; }

	void SetFactionActivityLogout() {
		if (m_sCFaction != "None" || m_sCFaction != "") return;

		int factionPlayTime = GetFactionActivity();

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.UpdateCurrentFaction(m_sCharacterId, m_sCFaction, factionPlayTime, true);
	}

	int GetFactionActivity(bool reset = false) {
		if (m_iCFactionSignedonAt == 0 || m_iCFactionLastActivity == 0) return 0;

		int activity = (System.GetTickCount() - m_iCFactionLastActivity) / 1000;
		if (reset) m_iCFactionLastActivity = System.GetTickCount();

		return activity;
	}

	array<ref RL_FactionsData> GetFactions() {
		if (!m_aFactions) return {};
		return m_aFactions;
	}

	string GetCurrentFaction() {
		if (!m_sCFaction) return string.Empty;
		return m_sCFaction;
	}

	int GetCurrentFactionRank() { return m_iCFactionRank; }
	int GetCurrentFactionDept() { return m_iCFactionDept; }
	int GetCurrentFactionType() { return m_iCFactionType; }

	bool SetCurrentFaction(string newFaction) {
		if(!Replication.IsServer()) return false;
		if (!m_aFactions || m_aFactions.Count() == 0) return false;

		if ((newFaction == "None" || newFaction == "") && m_sCFaction != "None" && m_sCFaction != "") {
			SetFactionActivityLogout();
			ClearFaction();
			Replication.BumpMe();
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			characterHelper.UpdateCurrentFaction(m_sCharacterId, m_sCFaction);
			return true;
		}

		foreach (RL_FactionsData faction : m_aFactions) {
			if (faction.GetFactionName() == newFaction) {
				if (m_sCFaction != newFaction) m_bPoliceTraining = false;
				m_sCFaction = newFaction;
				m_iCFactionRank = faction.GetFactionRank();
				m_iCFactionDept = faction.GetFactionDept();
				m_iCFactionType = faction.GetFactionType();
				m_iCFactionTotalActivity = faction.GetFactionActivity();
				m_iCFactionSignedonAt = System.GetTickCount();
				m_iCFactionLastActivity = System.GetTickCount();
				Replication.BumpMe();

				RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
				if (characterHelper) characterHelper.UpdateCurrentFaction(m_sCharacterId, m_sCFaction);

				return true;
			}
		}

		return false;
	}

	void SetFactions(notnull array<ref RL_FactionsData> newFactions) {
		if (!Replication.IsServer()) return;

		m_aFactions = newFactions;

		if (m_sCFaction != "" && !SetCurrentFaction(m_sCFaction)) {
			//Print("Invalid Current Faction:" + m_sCFaction + " signing out");
			ClearFaction();
			Replication.BumpMe();
		}
	}

	void ClearFaction() {
		m_sCFaction = "";
		m_iCFactionRank = 0;
		m_iCFactionDept = 0;
		m_iCFactionType = 0;
		m_iCFactionSignedonAt = 0;
		m_iCFactionTotalActivity = 0;
		m_iCFactionLastActivity = 0;
		m_bPoliceTraining = false;
	}

	string GetIdentityId() { return m_sIdentityId; }

	string GetCharacterId() {
		if (!m_sCharacterId || m_sCharacterId == "") return "-1";

		return m_sCharacterId;
	}

	bool IsValidCharacter() {
		if (!m_sCharacterId || m_sCharacterId == "" || m_sCharacterId == "-1") return false;
		return true;
	}

	int GetCash() { return m_iCash; }

	int GetBank() { return m_iBank; }

	string GetCharacterName() { return m_sName; }

	int GetAge() { return m_iAge; }

	int GetJailTime() { return m_iJailTime; }

	int GetPoliceRank() {
		if (m_sCFaction != "Police") return 0;
		return m_iCFactionRank;
	}

	int GetPoliceDept() {
		if (m_sCFaction != "Police") return 0;
		return m_iCFactionDept;
	}

	// Title within the rank (see GetPoliceRankName); 0 = the base title.
	int GetPoliceType() {
		if (m_sCFaction != "Police") return 0;
		return m_iCFactionType;
	}

	int GetMedicRank() {
		if (m_sCFaction != "EMS") return 0;
		return m_iCFactionRank;
	}

	int GetMafiaRank() {
		if (m_sCFaction != "Mafia") return 0;
		return m_iCFactionRank;
	}

	bool IsMafia() {
		return (m_sCFaction == "Mafia" && m_iCFactionRank > 0);
	}

	bool IsPolice() {
		return (m_sCFaction == "Police" && m_iCFactionRank > 0);
	}

	bool IsMedic() {
		return (m_sCFaction == "EMS" && m_iCFactionRank > 0);
	}
	
	bool IsIncapacitated() {
		CharacterControllerComponent controller = GetCharacterController();
		if (controller && controller.IsUnconscious()) return true;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(GetDamageManager());
		if (damageManager && damageManager.IsWaitingForCpr()) return true;

		return false;
	}

	int GetConnectedForSeconds() {
		return (System.GetTickCount() - m_iConnectedAt) / 1000;
	}

	int GetTotalPlayTime() {
		return m_iTotalPlayTime + GetConnectedForSeconds();
	}

	bool IsNewPlayer() {
		return GetTotalPlayTime() < NewPlayerPlayTime;
	}

	string GetLicenses() { return m_sLicenses; }

	string GetRecipes() { return m_sRecipes; }

	bool HasLicense(string license) {
		if (!m_sLicenses || m_sLicenses.IsEmpty()) return false;

		array<string> licenseArray = {};
		m_sLicenses.Split(",", licenseArray, true);

		foreach (string lic : licenseArray) {
			//Print("[RL_ChimeraCharacter] HasLicense foreach loop");
			if (lic == license) return true;
		}

		return false;
	}

	bool HasRecipe(string recipe) {
		if (!m_sRecipes || m_sRecipes.IsEmpty()) return false;

		array<string> recipeArray = {};
		m_sRecipes.Split(",", recipeArray, true);

		foreach (string rec : recipeArray) {
			if (rec == recipe) return true;
		}

		return false;
	}

	int GetGangId() { return m_gangId; }

	void SetGangId(int gangId) {
		m_gangId = gangId;
		Replication.BumpMe();
	}

	int GetGangRank() { return m_gangRank; }

	void SetGangRank(int gangRank) {
		m_gangRank = gangRank;
		Replication.BumpMe();
	}

	int GetApartmentLocationId() { return m_aparmentId; }

	void SetApartmentLocationId(int apartmentId) {
		m_aparmentId = apartmentId;
		Replication.BumpMe();
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.SetApartmentId(GetCharacterId(), apartmentId);
	}

	bool HasApartment() { return !m_sApartment.IsEmpty(); }

	string GetApartment() { return m_sApartment; }

	void SetApartment(string apartment) {
		m_sApartment = apartment;
		Replication.BumpMe();
	}

	bool GetHasWarrant() { return m_bHasWarrant; }

	void SetHasWarrant(bool hasWarrant) {
		m_bHasWarrant = hasWarrant;
		Replication.BumpMe();
	}

	void SetCanOpenInventory(bool value) {
		m_bCanOpenInventory = value;
		Replication.BumpMe();
	}

	bool GetCanOpenInventory() { return m_bCanOpenInventory; }


	bool GetHouseBounds(out vector boundsMin, out vector boundsMax) {
		if (!m_bHasHouseBounds) return false;

		boundsMin = m_vHouseBoundsMin;
		boundsMax = m_vHouseBoundsMax;
		return true;
	}

	void SetHouseBounds(vector boundsMin, vector boundsMax) {
		m_vHouseBoundsMin = boundsMin;
		m_vHouseBoundsMax = boundsMax;
		m_bHasHouseBounds = true;
		//PrintFormat("[RL_ChimeraCharacter] Set house bounds [%1, %2]", boundsMin, boundsMax);
	}

	void ClearHouseBounds() {
		m_vHouseBoundsMin = vector.Zero;
		m_vHouseBoundsMax = vector.Zero;
		m_bHasHouseBounds = false;
		m_eHouseEntity = null;
		Replication.BumpMe();
	}

	bool HasHouseBounds() { return m_bHasHouseBounds; }

	string GetOwnedHouseId() { return m_sOwnedHouseId; }

	void SetOwnedHouseId(string houseId) {
		m_sOwnedHouseId = houseId;
		Replication.BumpMe();
	}

	void ClearOwnedHouseId() {
		m_sOwnedHouseId = "";
		Replication.BumpMe();
	}

	bool HasOwnedHouse() { return !m_sOwnedHouseId.IsEmpty(); }

	void InitializeHouseData(string houseId, string housePrefab) {
		if (!Replication.IsServer()) return;
		
		SetOwnedHouseId(houseId);
		if (!houseId.IsEmpty()) {
			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if(!houseManager) return;
			RL_HouseComponent houseComp = houseManager.GetHouseCompByUniqueId(houseId);
			if(houseComp) houseManager.GetAndSpawnUpgrades(houseId);
			vector boundsMin, boundsMax;
			if (houseManager.GetHouseBoundsByUniqueId(houseId, boundsMin, boundsMax)) SetHouseBounds(boundsMin, boundsMax);
		}
	}

	protected void CreateHouseMarker(vector housePosition, string houseId, vector boundsMin, vector boundsMax) {
		PrintFormat("[RL_ChimeraCharacter] Creating house marker for house %1", houseId);
		string markerText = "My House";
		string iconName = "HOUSE";
		Color markerColor = Color.FromInt(0xFF00FF00);
		float expireTimeMs = 0;
		RL_MapUtils.CreateMarkerClient(housePosition, markerText, iconName, markerColor, expireTimeMs);
	}

	void LocalTransactMoney(int cashUpdate = 0, int bankUpdate = 0, string transactType = string.Empty, RplId atmRplId = RplId.Invalid()) {
		string characterId = GetCharacterId();
		if (!characterId || characterId == "-1" || characterId == string.Empty) return;

		Rpc(RpcAsk_LocalTransactMoney, cashUpdate, bankUpdate, transactType, atmRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_LocalTransactMoney(int cashUpdate, int bankUpdate, string transactType, RplId atmRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_LocalTransactMoney", this);
		if (IsDeleted()) return;
		string characterId = GetCharacterId();
		if (!IsValidCharacter() || !characterId || characterId == "-1" || characterId == string.Empty) return;

		if (cashUpdate > 0 && bankUpdate > 0) {
			Print("[RpcAsk_LocalTransactMoney] cannot be used to add cash and bank, CID " + characterId);
			return;
		}

		int totalChange = cashUpdate + bankUpdate;
		if(totalChange > 0) {
			PrintFormat("[RpcAsk_LocalTransactMoney] cannot be used to add money, CID %1", characterId);
			return;
		}
		PrintFormat("[RpcAsk_LocalTransactMoney] characterId=%1 cashUpdate=%2 bankUpdate=%3 transactType=%4", characterId, cashUpdate, bankUpdate, transactType);
		if (transactType == string.Empty || transactType == "AtmWithdraw" || transactType == "AtmDeposit") {
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			if (characterHelper) characterHelper.TransactMoney(characterId, cashUpdate, bankUpdate, this, transactType);
		}

		RonaAtmSpread(atmRplId);
	}

	void ServerTransactMoney(string characterId, int cashUpdate, int bankUpdate, Managed callbackThis = null, string callbackFunction = string.Empty) {
		if (!callbackThis) callbackThis = this;
		PrintFormat("ServerTransactMoney characterId=%1 cashUpdate=%2 bankUpdate=%3 transactType=%4", characterId, cashUpdate, bankUpdate, callbackFunction);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(characterId, cashUpdate, bankUpdate, callbackThis, callbackFunction);
	}

	void TransactMoneyCallback(int cash, int bank) {
		if (!Replication.IsServer()) return;
		if (IsDeleted()) return;
		m_iCash = cash;
		m_iBank = bank;
		Replication.BumpMe();
		//PrintFormat("TransactMoneyCallback BumpMe done cash=%1, bank=%2", cash, bank);
		Rpc(RpcDo_TransactMoneyCallback);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TransactMoneyCallback() {
		if(RL_Utils.IsDedicatedServer()) return;
		InvokeOnAccountUpdated();
	}

	void AdjustJailTimeCallback(int newJailTime) {
		if (!Replication.IsServer()) return;
		Print("[RL_ChimeraCharacter] AdjustJailTimeCallback m_iJailTime=" + m_iJailTime + " newJailTime=" + newJailTime + " cid=" + GetCharacterId());
		m_iJailTime = newJailTime;
		Replication.BumpMe();
		Rpc(RpcDo_AdjustJailTimeCallback, newJailTime);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_AdjustJailTimeCallback(int newJailTime) {
		if(RL_Utils.IsDedicatedServer()) return;
		m_iJailTime = newJailTime;
		InvokeOnAccountUpdated();
	}

	void Notify(string content, string title = "", int duration = 5, int type = 0) {
		Rpc(RpcDo_Notify, content, title, duration, type);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Notify(string content, string title, int duration, int type) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(content, title, duration, type);
	}

	void ShowBreakingNews(string headline, string subline, int duration) {
		Rpc(RpcDo_ShowBreakingNews, headline, subline, duration);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowBreakingNews(string headline, string subline, int duration) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_BreakingNewsBanner.Show(headline, subline, duration);
	}

	void ShowAdminWarning(int duration = 30) {
		Rpc(RpcDo_ShowAdminWarning, duration);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowAdminWarning(int duration) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		hud.ShowAdminWarning();
	}

	void AtmTransferMoney(int targetPlayerId, string targetPlayerName, int amount, RplId atmRplId = RplId.Invalid(), bool byPhone = false) {
		Rpc(RpcAsk_AtmTransferMoney, targetPlayerId, targetPlayerName, amount, atmRplId, byPhone);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AtmTransferMoney(int targetPlayerId, string targetPlayerName, int amount, RplId atmRplId, bool byPhone) {
		RL_Utils.LogRpcAsk("RpcAsk_AtmTransferMoney", this);
		if (IsDeleted()) return;
		string senderCid = GetCharacterId();
		if (!IsValidCharacter() || !senderCid || senderCid == "-1" || senderCid == string.Empty) return;

		if (!Replication.IsServer()) return;
		Print("RpcAsk_AtmTransferMoney");

		SCR_ChimeraCharacter senderCharacter = SCR_ChimeraCharacter.Cast(this);
		if (!senderCharacter) return;

		string notificationTitle = GetAtmTransferTitle(byPhone);

		if (senderCharacter.GetBank() < amount) {
			senderCharacter.Notify("Insufficient funds for transfer.", notificationTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		if (amount < 10) {
			senderCharacter.Notify("Minimal transfer amount is $10 before fees.", notificationTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		IEntity targetEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(targetPlayerId);
		if (!targetEntity) {
			senderCharacter.Notify("Target player is not available.", notificationTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(targetEntity);
		if (!targetCharacter) {
			senderCharacter.Notify("Target player is not valid.", notificationTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		string targetCid = targetCharacter.GetCharacterId();
		Tuple5<string, string, string, int, bool> context(senderCid, targetCid, targetPlayerName, amount, byPhone);
		if (amount <= 0) return;
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(senderCid, 0, -amount, this, "AtmTransferMoneyCallback", context);

		RonaAtmSpread(atmRplId);
	}

	protected void RonaAtmSpread(RplId atmRplId) {
		if (!atmRplId || !atmRplId.IsValid()) return;
		IEntity eAtmEnt = EPF_NetworkUtils.FindEntityByRplId(atmRplId);
		if (!eAtmEnt) return;

		RL_RonaSpreadComponent ronaComp = RL_Comp<RL_RonaSpreadComponent>.Find(eAtmEnt);
		if (!ronaComp) return;

		ronaComp.ChanceToInfectThem(this);
		ronaComp.ChanceToInfectThis(this);
	}

	void AtmTransferMoneyCallback(bool success, Managed context) {
		Print("AtmTransferMoneyCallback");
		if (!context) return;
		Tuple5<string, string, string, int, bool> typedContext = Tuple5<string, string, string, int, bool>.Cast(context);
		if (!typedContext) return;
		SCR_ChimeraCharacter senderCharacter = RL_Utils.FindCharacterById(typedContext.param1);
		SCR_ChimeraCharacter targetCharacter = RL_Utils.FindCharacterById(typedContext.param2);
		if (!targetCharacter || !senderCharacter) return;

		if (success) {
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

			int feeAmount;
			if (typedContext.param5) {
				feeAmount = Math.Clamp(Math.Round(typedContext.param4 / 10), 1, 10000); // 10% fee on phone
			} else {
				feeAmount = Math.Clamp(Math.Round(typedContext.param4 / 20), 1, 10000); // 5% fee at atm
			}

			int finalAmount = typedContext.param4 - feeAmount;
			if (typedContext.param4 < 10 || feeAmount < 1 || finalAmount < 1) return;

			Tuple6<string, string, string, int, bool, int> targetContext(typedContext.param1, typedContext.param2, typedContext.param3, typedContext.param4, typedContext.param5, feeAmount);
			if (characterHelper) characterHelper.TransactMoney(typedContext.param2, 0, finalAmount, this, "AtmTransferMoneyTargetCallback", targetContext);
		} else {
			string notificationTitle = GetAtmTransferTitle(typedContext.param5);
			if (senderCharacter) senderCharacter.Notify("Transfer failed, insufficient funds.", notificationTitle, 5, RL_NotificationType.ERROR);
		}
	}

	void AtmTransferMoneyTargetCallback(bool success, Managed context) {
		Print("AtmTransferMoneyTargetCallback");
		if (!context) return;
		Tuple6<string, string, string, int, bool, int> typedContext = Tuple6<string, string, string, int, bool, int>.Cast(context);
		if (!typedContext) return;
		SCR_ChimeraCharacter senderCharacter = RL_Utils.FindCharacterById(typedContext.param1);
		SCR_ChimeraCharacter targetCharacter = RL_Utils.FindCharacterById(typedContext.param2);
		if (!targetCharacter || !senderCharacter) return;

		bool byPhone = typedContext.param5;
		string notificationTitle = GetAtmTransferTitle(byPhone);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

		if (success) {
			int originalAmount = typedContext.param4;
			int feeAmount = typedContext.param6;
			int finalAmount = originalAmount - feeAmount;
			if (originalAmount < 10 || feeAmount < 1 || finalAmount <= 0) return;

			// Each side resolves the other by their own contact name or number, never the real name
			if (senderCharacter) senderCharacter.SendBankTransferSent(typedContext.param2, finalAmount, feeAmount, originalAmount, byPhone);
			if (targetCharacter) targetCharacter.SendBankTransferReceived(typedContext.param1, finalAmount, byPhone);

			JsonSaveContext jsonData = new JsonSaveContext();
			//Print("[RL_ChimeraCharacter] AtmTransferMoneyTargetCallback GetOrigin");
			if (senderCharacter) jsonData.WriteValue("location", senderCharacter.GetOrigin().ToString());
			jsonData.WriteValue("senderCharacterID", typedContext.param1);
			jsonData.WriteValue("targetCharacterID", typedContext.param2);
			jsonData.WriteValue("targetPlayerName", typedContext.param3);
			jsonData.WriteValue("amount", originalAmount);
			jsonData.WriteValue("amountFee", feeAmount);
			jsonData.WriteValue("amountAfterFee", finalAmount);
			jsonData.WriteValue("byPhone", byPhone);

			if (characterHelper) characterHelper.PlayerLog(typedContext.param1, "ATM Transfer", jsonData.SaveToString());
		} else {
			if (characterHelper) characterHelper.TransactMoney(typedContext.param1, 0, typedContext.param4, this, "", null);
			if (senderCharacter) senderCharacter.Notify("Transfer failed, target account error. Your money has been refunded.", notificationTitle, 5, RL_NotificationType.ERROR);
		}
	}

	protected string GetAtmTransferTitle(bool byPhone = false) {
		if (byPhone) return "BANKING APP";
		return "ATM";
	}

	void SendBankTransferSent(string targetCid, int finalAmount, int feeAmount, int originalAmount, bool byPhone) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_BankTransferSent, targetCid, finalAmount, feeAmount, originalAmount, byPhone);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BankTransferSent(string targetCid, int finalAmount, int feeAmount, int originalAmount, bool byPhone) {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("Successfully transferred %1 to %2 after a fee of %3 from the %4 total", RL_Utils.FormatMoney(finalAmount), RL_LocalContacts.GetDisplayName(targetCid), RL_Utils.FormatMoney(feeAmount), RL_Utils.FormatMoney(originalAmount)), GetAtmTransferTitle(byPhone), 15);
	}

	void SendBankTransferReceived(string senderCid, int finalAmount, bool byPhone) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_BankTransferReceived, senderCid, finalAmount, byPhone);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BankTransferReceived(string senderCid, int finalAmount, bool byPhone) {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("You received %1 from %2.", RL_Utils.FormatMoney(finalAmount), RL_LocalContacts.GetDisplayName(senderCid)), GetAtmTransferTitle(byPhone));
	}

	void OpenPhone() {
		//Why cant we just use "this", idk, it's fucked
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || !RL_Utils.CanPerformAction(character)) return;
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_PhoneMenu);
	}

	void ServerAddXp(int category, int addition) {
		if (!Replication.IsServer()) return;
		if (!IsValidCharacter()) return;

		RL_SkillsDbHelper experienceHelper = GetSkillsDbHelper();
		if(experienceHelper) experienceHelper.AddXpToQueue(this.GetCharacterId(), category, addition);
	}

	void ServerAddSkillXpWithCharacterXp(int skillCategory, int skillXp, int characterXp = 0) {
		if (skillCategory == RL_SkillsCategory.CHARACTER) {
			ServerAddXp(RL_SkillsCategory.CHARACTER, skillXp + characterXp);
			return;
		}

		if (skillXp > 0) ServerAddXp(skillCategory, skillXp);
		if (characterXp > 0) ServerAddXp(RL_SkillsCategory.CHARACTER, characterXp);
	}

	RL_SkillsDbHelper GetSkillsDbHelper() {
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(!eventManager) return null;
		return eventManager.GetSkillsDbHelper();
	}

	SCR_AudioSource PlayCommonSoundLocally(string soundName, vector mat[4] = { "0 0 0", "0 0 0", "0 0 0" }) {
		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";
		soundConfig.m_sSoundEventName = soundName;
		soundConfig.m_eFlags = SCR_Enum.RemoveFlag(soundConfig.m_eFlags, EAudioSourceConfigurationFlag.Static);

		if (mat == { "0 0 0", "0 0 0", "0 0 0" }) {
			SCR_ChimeraCharacter localChar = RL_Utils.GetLocalCharacter();
			if (localChar && !localChar.IsDeleted()) localChar.GetTransform(mat);
		}

		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		SCR_AudioSource audioSource = soundManagerEntity.CreateAudioSource(this, soundConfig, mat[3]);
		if (!audioSource) return null;

		soundManagerEntity.PlayAudioSource(audioSource);
		return audioSource;
	}

	void PlayCommonSoundWorld(string soundName) {
		Print("[RL_ChimeraCharacter] PlayCommonSoundWorld cid=" + GetCharacterId() + " " + soundName);
		Rpc(RpcDo_PlayCommonSoundWorld, soundName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayCommonSoundWorld(string soundName) {
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";

		if (soundName == "SOUND_VOICE_COUGH") soundConfig.m_sSoundProject = "{C9BE186498C3B447}Sounds/Character/Character_Voice_Animations.acp";

		soundConfig.m_sSoundEventName = soundName;
		soundConfig.m_eFlags = SCR_Enum.RemoveFlag(soundConfig.m_eFlags, EAudioSourceConfigurationFlag.Static);

		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!soundManagerEntity) return;

		SCR_AudioSource audioSource = soundManagerEntity.CreateAudioSource(this, soundConfig, GetOrigin());
		if (!audioSource) return;

		soundManagerEntity.PlayAudioSource(audioSource);
	}

	void PlayCommonSoundOwner(string soundName) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_PlayCommonSoundOwner, soundName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PlayCommonSoundOwner(string soundName) {
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";
		soundConfig.m_sSoundEventName = soundName;

		SCR_SoundManagerModule soundManager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!soundManager) return;

		SCR_AudioSource audioSource = soundManager.CreateAudioSource(this, soundConfig, GetOrigin());
		if (!audioSource) return;

		soundManager.PlayAudioSource(audioSource);
	}

	void PlayerLog(string logType, string logData) {
		Rpc(RpcAsk_PlayerLog, logType, logData);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_PlayerLog(string logType, string logData) {
		RL_Utils.LogRpcAsk("RpcAsk_PlayerLog", this);
		if (IsDeleted()) return;
		//Print("[RpcAsk_PlayerLog] logType=" + logType + " logData=" + logData);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(GetCharacterId(), logType, logData);
	}
	
	void BuyLicenseServer(ELicenseType licenseType, int price) {
		if (!Replication.IsServer()) return;
		if (price <= 0) return;

		if (GetBank() < price) {
			Notify("Insufficient bank funds to purchase this license.", "License Purchase");
			return;
		}

		string licenseString = licenseType.ToString();
		if (HasLicense(licenseString)) {
			Notify("You already have this license.", "License Purchase");
			return;
		}

		Tuple1<string> context(licenseString);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(GetCharacterId(), 0, -price, this, "BuyLicensePaymentCallback", context);
	}

	void BuyLicensePaymentCallback(bool success, Managed context) {
		if (!GetGame()) return;
		RplComponent rpl = RplComponent.Cast(FindComponent(RplComponent));
		if (!rpl) return;

		if (!success || !context) {
			Notify("Failed to purchase license.", "License Purchase");
			Rpc(RpcDo_BuyLicenseCallback, false, "");
			return;
		}

		Tuple1<string> typedContext = Tuple1<string>.Cast(context);
		if (!typedContext) {
			Rpc(RpcDo_BuyLicenseCallback, false, "");
			return;
		}

		string licenseString = typedContext.param1;
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.AddLicense(GetCharacterId(), licenseString, this, "BuyLicenseCallback");
	}
	
	void BuyLicenseCallback(bool success, string results) {
		if (!GetGame()) return;
		if (IsDeleted()) return;
		RplComponent rpl = RplComponent.Cast(FindComponent(RplComponent));
		if (!rpl) return;

		if (success && !results.IsEmpty()) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			string licenses;
			if (loadContext.ReadValue("licenses", licenses)) {
				m_sLicenses = licenses;
				Replication.BumpMe();
			}
		}

		Rpc(RpcDo_BuyLicenseCallback, success, results);
	}

	//! Reads and consumes a recipe item in the character's inventory. The server takes the
	//! recipe from the item itself; the client only names which item to use.
	void LearnRecipeAndDestroy(int gadgetRplId) {
		Rpc(RpcAsk_LearnRecipeAndDestroy, gadgetRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LearnRecipeAndDestroy(int gadgetRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_LearnRecipeAndDestroy", this);
		if (!Replication.IsServer() || IsDeleted() || !IsValidCharacter()) return;

		IEntity gadgetEntity = EPF_NetworkUtils.FindEntityByRplId(gadgetRplId);
		if (!gadgetEntity || gadgetEntity.IsDeleted()) return;
		RL_UnlockRecipeGadget gadget = RL_UnlockRecipeGadget.Cast(gadgetEntity.FindComponent(RL_UnlockRecipeGadget));
		if (!gadget) return;

		// Only an item this character is carrying (inventory or hands).
		InventoryStorageManagerComponent ownInventory = RL_InventoryUtils.GetResponsibleStorageManager(this);
		if (gadgetEntity.GetRootParent() != this && (!ownInventory || !ownInventory.Contains(gadgetEntity))) return;

		string recipeId = gadget.GetRecipeId();
		if (recipeId.IsEmpty()) return;

		if (HasRecipe(recipeId)) {
			Notify("You already know this recipe.", "CRAFTING");
			return;
		}

		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(gadgetEntity);
		if (!invManager || !invManager.TryDeleteItem(gadgetEntity)) return;

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.AddRecipe(GetCharacterId(), recipeId, this, "LearnRecipeCallback");
	}

	void LearnRecipeCallback(bool success, string results) {
		if (IsDeleted()) return;
		if (success && !results.IsEmpty()) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			string recipes;

			if (loadContext.ReadValue("recipes", recipes)) {
				m_sRecipes = recipes;
				Replication.BumpMe();
			}
		}

		Rpc(RpcDo_LearnRecipeCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LearnRecipeCallback(bool success, string results) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success && !results.IsEmpty()) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			string recipes;
			if (loadContext.ReadValue("recipes", recipes)) {
				m_sRecipes = recipes;
				RL_Utils.Notify("Recipe learned!", "CRAFTING", 5, RL_NotificationType.SUCCESS);
				InvokeOnAccountUpdated();
			}
		} else {
			RL_Utils.Notify("Failed to learn recipe.", "CRAFTING", 5, RL_NotificationType.ERROR);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BuyLicenseCallback(bool success, string results) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success && !results.IsEmpty()) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;

			string licenses;
			if (loadContext.ReadValue("licenses", licenses)) {
				m_sLicenses = licenses;
				RL_Utils.Notify("License purchased successfully!", "License Purchase", 5, RL_NotificationType.SUCCESS);
				InvokeOnAccountUpdated();
			} else {
				RL_Utils.Notify("Failed to parse license response.", "License Purchase", 5, RL_NotificationType.ERROR);
			}
		} else {
			RL_Utils.Notify("Failed to purchase license.", "License Purchase", 5, RL_NotificationType.ERROR);
		}
	}

	void EjectFromVehicle() {
		Rpc(RpcDo_EjectFromVehicle);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_EjectFromVehicle() {
		if(RL_Utils.IsDedicatedServer()) return;
		IEntity vehicle = this.GetParent();
		if (!vehicle || vehicle.IsDeleted()) return;

		//SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(GetCompartmentAccessComponent());
		if (!access) return;

		SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cController) return;
		cController.StopCharacterGesture();

		access.GetOutVehicle(EGetOutType.TELEPORT, -1, true, true);
	}

	void CloseAllMenus() {
		if (!Replication.IsServer()) {
			RpcDo_CloseAllMenus();
		} else {
			Rpc(RpcDo_CloseAllMenus);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CloseAllMenus() {
		if(RL_Utils.IsDedicatedServer()) return;
		Print("[CloseMenuDebug] RL_ChimeraCharacter CloseAllMenus");
		MenuManager menuManager = GetGame().GetMenuManager();
		int playerId = RL_Utils.GetPlayerId();
		bool isAdminInGM = (SCR_Global.IsAdmin(playerId) && IsInGM());
		RL_Hud hud = RL_Hud.GetCurrentInstance();

		if (menuManager && (menuManager.IsAnyMenuOpen() || menuManager.IsAnyDialogOpen()) && !isAdminInGM && hud && hud.GetHudVisible()) {
			menuManager.CloseAllMenus();
		}
	}

	protected void CreateOwnedHouseMarker() {
		if (Replication.IsServer()) return;

		if (HasOwnedHouse()) {
			vector housePosition = ParseHouseIdToPosition(m_sOwnedHouseId);
			if (housePosition != vector.Zero) {
				CreateHouseMarker(housePosition, m_sOwnedHouseId, vector.Zero, vector.Zero);
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
				if (character) character.SetHouseBoundsLocal(m_sOwnedHouseId);
			}
		}
	}

	vector ParseHouseIdToPosition(string houseId) {
		if (houseId.IsEmpty()) return vector.Zero;

		array<string> coordinates = {};
		houseId.Split("_", coordinates, true);

		if (coordinates.Count() != 3) return vector.Zero;

		float x = coordinates[0].ToFloat();
		float y = coordinates[1].ToFloat();
		float z = coordinates[2].ToFloat();

		return Vector(x, y, z);
	}

	void DoGatherGesture() {
		Rpc(RpcDo_GatherGesture);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GatherGesture() {
		if (RL_Utils.IsDedicatedServer()) return;
		Print("[RL_ChimeraCharacter] RpcDo_GatherGesture");
		CharacterControllerComponent characterController = GetCharacterController();
		if (characterController) characterController.TryPlayItemGesture(EItemGesture.EItemGesturePickUp, null, "Character_ActionGrab");
	}

/*
	protected void RegisterWeaponEventHandlers() {
		return;
		EventHandlerManagerComponent eventHandlerManager = EventHandlerManagerComponent.Cast(FindComponent(EventHandlerManagerComponent));
		if (!eventHandlerManager) return;
		eventHandlerManager.RegisterScriptHandler("OnProjectileShot", this, OnWeaponFired);
	}

	protected void UnregisterWeaponEventHandlers() {
		return;
		EventHandlerManagerComponent eventHandlerManager = EventHandlerManagerComponent.Cast(FindComponent(EventHandlerManagerComponent));
		if (!eventHandlerManager) return;
		eventHandlerManager.RemoveScriptHandler("OnProjectileShot", this, OnWeaponFired);
	}

	protected void OnWeaponFired(int playerID, BaseWeaponComponent weapon, IEntity entity) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (character && !character.IsDeleted()) {
			character.ApplyGSR();
			character.OnCasingShot(weapon);
		}

		m_iLastShotTimestamp = System.GetTickCount();
	}

	int GetLastShotTimestamp() { return m_iLastShotTimestamp; }

	bool HasShotWithin(int windowMs) {
		if (m_iLastShotTimestamp == 0) return false;

		return (System.GetTickCount() - m_iLastShotTimestamp) < windowMs;
	}

	void ~SCR_ChimeraCharacter() {
		//UnregisterWeaponEventHandlers();
	}
*/
}
