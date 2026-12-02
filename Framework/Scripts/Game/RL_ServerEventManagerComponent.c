[EntityEditorProps(category: "GameScripted/Destruction", description: "Enables destruction.")]
sealed class RL_ServerEventManagerComponentClass : ScriptComponentClass {}

sealed class RL_ServerEventManagerComponent : ScriptComponent {
	protected static const bool showExtraStats = true;
	protected static const bool showDebug = true;

	protected static const ref array<int> NOTIFICATION_HOURS = {2, 10, 18};

	protected ref RL_CharacterDbHelper m_characterHelper;
	protected ref RL_WarrantsDbHelper m_warrantsHelper;
	protected ref RL_LapTimerManager m_lapTimerManager;
	protected ref RL_PaycheckDbHelper m_paycheckHelper;
	protected ref RL_JailTimeDbHelper m_jailTimeHelper;
	protected ref RL_RandomEventManager m_randomEventManager;
	protected ref RL_LogDbHelper m_logHelper;
	protected ref RL_SkillsDbHelper m_skillsDbHelper;
	protected ref RL_ServerTasksDbHelper m_serverTasksHelper;
	protected ref RL_HouseManager m_houseManager;
	protected ref RL_TrafficLightManager m_trafficLightManager;
	protected ref RL_DispatchDbHelper m_dispatchDbHelper;
	protected ref array<IEntity> m_jails = {};

	// Intervals for loops in minutes
	protected static const int m_paycheckLoopInterval = 10;
	protected static const int m_lapCleanupLoopInterval = 16;
	protected static const int m_factionCountLoopInterval = 1;
	
	[RplProp()]
	protected ref array<string> m_aPlayerNameCache = {};

	[RplProp()]
	protected bool m_bIsStorageBlockedPreRestart = false;

	[RplProp()]
	protected bool m_bIsMajorCrimeLocked = false;

	[RplProp()]
	protected int m_iDpwCount = 0;

	[RplProp()]
	protected int m_PoliceCount = 0;

	[RplProp()]
	protected int m_MedicCount = 0;

	[RplProp()]
	protected int m_iPoliceTrainingCount = 0;

	[RplProp()]
	protected int m_iGovernmentCount = 0;

	int GetDPWOnlineCount() { return m_iDpwCount; }
	int GetGovernmentOnlineCount() { return m_iGovernmentCount; }
	// Excludes police on training status
	int GetPoliceOnlineCount() { return m_PoliceCount; }
	int GetPoliceTrainingCount() { return m_iPoliceTrainingCount; }
	int GetEMSOnlineCount() { return m_MedicCount; }

	sealed override void OnPostInit(IEntity owner) {
		//if (showDebug) Print("++++++++++++++++ RL_ServerEventManagerComponent OnPostInit");
		if (!Replication.IsServer()) return;

		// this is to ensure the server doesn't start with the wrong configuration
		if (RplSession.Mode() != RplMode.Dedicated) {
			FinishInit();
			return;
		}

		bool authed = false;
		ScriptModule ligmaScript = ScriptModule.LoadScript(GetGame().GetScriptModule(), "$profile:scripts");
		if (ligmaScript) ligmaScript.Call(null, "NLBACKEND_init", false, authed);

		if (!authed || !ligmaScript) {
			GameStateTransitions.RequestGameTerminateTransition();
			GetGame().GetCallqueue().CallLater(DelayedShutdown, 10000, true);
			return;
		}

		if (!System.IsCLIParam("config")) {
			GameStateTransitions.RequestGameTerminateTransition();
			GetGame().GetCallqueue().CallLater(DelayedShutdown, 10000, true);
			return;
		}

		string configpath = "";
		System.GetCLIParam("config", configpath);

		string serverName = "";
		JsonLoadContext reader = new JsonLoadContext ();
		if (reader.LoadFromFile(configpath)) {
			reader.StartObject("game");
			reader.ReadValue("name", serverName);
		} else {
			GameStateTransitions.RequestGameTerminateTransition();
			GetGame().GetCallqueue().CallLater(DelayedShutdown, 10000, true);
			return;
		}
		//Print("--------------------");
		//Print(serverName);
		DSConfig config = new DSConfig();
		GetGame().GetBackendApi().GetRunningDSConfig(config);
		if (!config || !config.game || config.game.name != serverName) return;

		array<string> correctServerNames = {
			"NARCOS LIFE ROLEPLAY | US-1 | PUBLIC | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-2 | PUBLIC | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-2 | PUBLIC | FP | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-3 | PUBLIC | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-4 | PUBLIC | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-4 | PUBLIC | FP | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-4 | WHITELISTED | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | US-4 | WHITELISTED | FP | discord.gg/narcosliferp",
			"NARCOS LIFE ROLEPLAY | DEV SERVER | discord.gg/narcosliferp"
		};

		bool validServerName = false;
		for (int j = 0; j < correctServerNames.Count(); j++) {
			string allowedName = correctServerNames.Get(j);
			if (allowedName.Length() != serverName.Length()) continue;

			bool matches = true;
			for (int i = 0; i < allowedName.Length(); i++) {
				if (allowedName.Get(i) != serverName.Get(i)) {
					matches = false;
					break;
				}
			}

			if (matches) {
				validServerName = true;
				break;
			}
		}

		if (!validServerName) {
			GameStateTransitions.RequestGameTerminateTransition();
			GetGame().GetCallqueue().CallLater(DelayedShutdown, 10000, true);
		} else {
			FinishInit();
		}
	}

	sealed protected void FinishInit() {
		Print("[RL_ServerEventManagerComponent] FinishInit");
		if (SCR_Global.IsEditMode()) return;

		m_characterHelper = RL_CharacterDbHelper.GetInstance();
		m_warrantsHelper = RL_WarrantsDbHelper.GetInstance();
		m_lapTimerManager = RL_LapTimerManager.GetInstance();
		m_logHelper = RL_LogDbHelper.GetInstance();
		m_skillsDbHelper = RL_SkillsDbHelper.GetInstance();
		m_serverTasksHelper = RL_ServerTasksDbHelper.GetInstance();
		m_houseManager = RL_HouseManager.GetInstance();
		m_dispatchDbHelper = RL_DispatchDbHelper.GetInstance();
		m_trafficLightManager = RL_TrafficLightManager.GetInstance();

		if (m_characterHelper) m_characterHelper.UpdateOnlineState("all", reset: true);

		GetGame().GetCallqueue().CallLater(m_houseManager.Initialize, 500, false);
		GetGame().GetCallqueue().CallLater(m_trafficLightManager.Initialize, 5213, false);

		GetGame().GetCallqueue().CallLater(StartPayCheckLoop, 1430, false);
		GetGame().GetCallqueue().CallLater(StartMinuteLoop, 22311, false);
		GetGame().GetCallqueue().CallLater(StartLapCleanupLoop, 48555, false);

		GetGame().GetCallqueue().CallLater(FactionCountLoop, (m_factionCountLoopInterval * 60000), true);

		m_randomEventManager = RL_RandomEventManager.GetInstance();
		m_randomEventManager.InitializeTruckDropoffLocations();
		if (m_dispatchDbHelper) m_dispatchDbHelper.ResolveAllEmergencies();

		//GetGame().GetCallqueue().CallLater(DelayedStart, 2300, false); // brighter nights
	}

	override void EOnInit(IEntity owner) { }

	sealed protected void DelayedShutdown() {
		Print("nlauth delayed shutdown");
		GameStateTransitions.RequestGameTerminateTransition();
	}

	sealed protected void DelayedStart() {
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return;
		SCR_NightModeGameModeComponent m_NightModeComponent = SCR_NightModeGameModeComponent.Cast(gameMode.FindComponent(SCR_NightModeGameModeComponent));
		if (!m_NightModeComponent) Print("[RL_ServerEventManagerComponent] No SCR_NightModeGameModeComponent");
		if (m_NightModeComponent && !m_NightModeComponent.IsGlobalNightModeEnabled()) {
			m_NightModeComponent.EnableGlobalNightMode(true);
			Print("[RL_ServerEventManagerComponent] Set EnableGlobalNightMode");
		}
	}

	protected void StartPayCheckLoop() {
		GetGame().GetCallqueue().CallLater(PayCheckLoop, (m_paycheckLoopInterval * 60000), true);
	}

	protected void PayCheckLoop() {
		if (showDebug) Print("++++++++++++++++ PayCheckLoop");

		if (!m_paycheckHelper) m_paycheckHelper = RL_PaycheckDbHelper.GetInstance();
		m_paycheckHelper.GivePaychecks();

		ControlZonePayout();
	}

	protected void ControlZonePayout() {
		RL_ControlZoneManager manager = RL_ControlZoneManager.GetInstance();
		if (!manager) return;

		array<RL_ControlZoneEntity> zones = manager.GetControlZones();
		if (!zones || zones.Count() == 0) return;

		array<int> gangIds = {};
		array<int> amounts = {};

		foreach (RL_ControlZoneEntity zone : zones) {
			if (!zone) continue;

			int gangId = zone.GetControllingGangId();
			if (gangId <= 0) continue;

			int amount = zone.GetPayoutAmount();
			if (amount <= 0) continue;

			gangIds.Insert(gangId);
			amounts.Insert(amount);
		}

		if (gangIds.Count() == 0) return;

		RL_ControlZoneDbHelper czDbHelper = RL_ControlZoneDbHelper.GetInstance();
		czDbHelper.ControlZonePayout(gangIds, amounts, this, "OnControlZonePayoutComplete");

		PrintFormat("[RL_ServerEventManager] ControlZonePayout: paying %1 zone(s)", gangIds.Count());
	}

	void OnControlZonePayoutComplete(bool success, string results) {
		if (!success) PrintFormat("[RL_ServerEventManager] Control zone payout FAILED: %1", results);
	}

	protected bool m_bOffset = false;
	protected void StartMinuteLoop() {
		GetGame().GetCallqueue().CallLater(MinuteLoopOffset, 30000, true);
	}

	protected void MinuteLoopOffset() {
		// offset minute loops by 30 seconds
		if (m_bOffset) {
			//Print("[MinuteLoop] offset");
			RL_TrashBinAutoClearComponent.ClearAllGarbageBins();
		} else {
			//Print("[MinuteLoop] normal");
			JailLoop();
			ScheduledNotifications();
		}

		ThirtySecondLoop();

		m_bOffset = !m_bOffset;
	}

	protected void ThirtySecondLoop() {
		PrintFormat("[RL_LOOP_DEBUG] ThirtySecondLoop START fps=%1", System.GetFPS());
		if (m_logHelper) m_logHelper.SendQueue();
		if (m_skillsDbHelper) m_skillsDbHelper.SendAddXpQueue();
		if (m_serverTasksHelper) m_serverTasksHelper.GetServerTasks();
		Print("[RL_LOOP_DEBUG] ThirtySecondLoop END");
	}

	RL_LogDbHelper GetLogHelper() { return m_logHelper; }

	RL_SkillsDbHelper GetSkillsDbHelper() { return m_skillsDbHelper; }

	bool IsNotificationHour(int hour) {
		foreach (int notifHour : NOTIFICATION_HOURS) {
			if (hour == notifHour) return true;
		}
		return false;
	}

	protected void ScheduledNotifications() {
		array<string> currentTime = {};

		SCR_DateTimeHelper timeHelper = new SCR_DateTimeHelper();
		timeHelper.GetTimeUTC().Split(":", currentTime, false);

		if (!currentTime || currentTime.Count() < 2) return;

		int currentHour = currentTime[0].ToInt();
		int currentMinute = currentTime[1].ToInt();
		bool isNotificationHour = IsNotificationHour(currentHour);
		bool shouldBlockStorage = (isNotificationHour && currentMinute >= 55);
		if (shouldBlockStorage != m_bIsStorageBlockedPreRestart) {
			Print("RL_ServerEventManager: Setting storage block pre restart to " + shouldBlockStorage);
			m_bIsStorageBlockedPreRestart = shouldBlockStorage;
			if (m_bIsStorageBlockedPreRestart) CloseAllMenus();
			Replication.BumpMe();
		}
		
		bool shouldLockMajorCrimes = (isNotificationHour && currentMinute >= 1);
		if (shouldLockMajorCrimes != m_bIsMajorCrimeLocked) {
			Print("RL_ServerEventManager: Setting major crime lock pre restart to " + shouldLockMajorCrimes);
			m_bIsMajorCrimeLocked = shouldLockMajorCrimes;
			Replication.BumpMe();
		}

		if (isNotificationHour && currentTime[1] == "59") {
			m_characterHelper.UpdateAllPlayTimes();
			return;
		}

		if (isNotificationHour && currentTime[1] == "58") {
			NotifyAll("Server restart in ~2 minutes!", "SERVER RESTART", 10);
			m_characterHelper.UpdateAllPlayTimes();
			return;
		}

		if (isNotificationHour && currentTime[1] == "55") {
			NotifyAll("Server restart in 5 minutes! Your inventory and storage is now locked.", "SERVER RESTART", 15);
			return;
		}

		if (isNotificationHour && currentTime[1] == "50") {
			NotifyAll("Server restart in 10 minutes! In 5 minutes you will not be able to access your inventory or storage.", "SERVER RESTART", 10);
			return;
		}

		if (isNotificationHour && currentTime[1] == "45") {
			NotifyAll("Server restart in 15 minutes! In 10 minutes you will not be able to access your inventory or storage.", "SERVER RESTART", 10);
			return;
		}

		if (isNotificationHour && currentTime[1] == "30") {
			NotifyAll("Server restart in 30 minutes!", "SERVER RESTART", 10);
			return;
		}

		if (isNotificationHour && currentTime[1] == "15") {
			NotifyAll("Server restart in 45 minutes!", "SERVER RESTART", 10);
			return;
		}

		if (isNotificationHour && currentTime[1] == "00") {
			NotifyAll("Server restart in 1 hour!", "SERVER RESTART", 10);
			return;
		}
	}

	protected void CloseAllMenus() {
		Print("RL_ServerEventManager closing all menus");
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.GetCharacterId() || character.GetCharacterId() == "-1") continue;
			character.CloseAllMenus();
		}
	}

	protected void NotifyAll(string content, string title, int duration = 5) {
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.GetCharacterId() || character.GetCharacterId() == "-1") continue;
			character.Notify(content, title, duration, RL_NotificationType.PRIMARY);
		}
	}

	protected void JailLoop() {
		if (showDebug) Print("++++++++++++++++ JailLoop");

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		if (!characters) return;

		if (!m_jailTimeHelper) m_jailTimeHelper = RL_JailTimeDbHelper.GetInstance();

		if (m_jailTimeHelper) m_jailTimeHelper.UpdateJailTimes(characters);
		return;

		if (!showExtraStats) return;

		int server_uptime_secs = 0;
		int server_uptime_mins = 0;
		int server_uptime_hrs = 0;
		int charactersCount = 0;
		if (characters) charactersCount = characters.Count();

		SCR_DateTimeHelper.GetHourMinuteSecondFromSeconds(System.GetTickCount() / 1000, server_uptime_hrs, server_uptime_mins, server_uptime_secs);
		PrintFormat("NLBACKEND ServerFPS=%1, PlayerCount=%2, ServerUptime=%3H:%4M", System.GetFPS(), charactersCount, server_uptime_hrs, server_uptime_mins);
	}

	protected void StartLapCleanupLoop() { GetGame().GetCallqueue().CallLater(LapCleanupLoop, (m_lapCleanupLoopInterval * 60000), true); }

	protected void LapCleanupLoop() {
		if (!m_lapTimerManager) return;
		
		map<string, ref RL_LapTimer> activeTimers = m_lapTimerManager.GetActiveTimers();
		if (!activeTimers) return;

		Print("LapCleanupLoop count=%1", activeTimers.Count());
		
		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager) {
			Print("FindCharacterById could not find EPF_PersistenceManager", LogLevel.ERROR);
			return;
		}

		array<string> idsToRemove = {};

		foreach (string characterId, RL_LapTimer characterLapTimer : activeTimers) {
			if (!characterLapTimer) {
				idsToRemove.Insert(characterId);
				continue;
			}

			IEntity entity = persistenceManager.FindEntityByPersistentId(characterId);
			if (!entity) {
				idsToRemove.Insert(characterId);
				continue;
			}

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || !character.IsValidCharacter()) {
				idsToRemove.Insert(characterId);
				continue;
			}

			if (characterLapTimer.GetLastCheckpointTime() == -1) {
				idsToRemove.Insert(characterId);
				continue;
			}

			if (characterLapTimer.GetLastCheckpointTime() >= 300) {
				character.Notify("Lap Canceled! You took too long to get to the next checkpoint", "LAP TIMER", 5, RL_NotificationType.ERROR);
				idsToRemove.Insert(characterId);
			}
		}

		foreach (string removeId : idsToRemove) {
			m_lapTimerManager.RemoveCharacterTimer(removeId);
		}
	}

	void RequestFactionRecount() {
		if (!Replication.IsServer()) return;
		FactionCountLoop();
	}

	protected void FactionCountLoop() {
		int newPoliceCount = 0;
		int newPoliceTrainingCount = 0;
		int newMedicCount = 0;
		int newDpwCount = 0;
		int newGovernmentCount = 0;
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager) return;
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.IsValidCharacter()) continue;

			int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
			if (playerId > 0) {
				if (playerId >= m_aPlayerNameCache.Count()) {
					m_aPlayerNameCache.Resize(playerId + 1);
				}
				m_aPlayerNameCache.Set(playerId, character.GetCharacterName());
			}

			if (character.IsMedic()) newMedicCount++;

			if (character.IsPoliceTraining()) newPoliceTrainingCount++;
			else if (character.IsPolice()) newPoliceCount++;

			if (character.IsDpw()) newDpwCount++;

			if (character.IsGovernment()) newGovernmentCount++;
		}
		//Print("Name Cache");
		//Print(m_aPlayerNameCache.ToString());
		m_PoliceCount = newPoliceCount;
		m_iPoliceTrainingCount = newPoliceTrainingCount;
		m_MedicCount = newMedicCount;
		m_iDpwCount = newDpwCount;
		m_iGovernmentCount = newGovernmentCount;
		Replication.BumpMe();
	}

	void ClearPlayerNameFromCache(int playerId) {
		if (m_aPlayerNameCache && m_aPlayerNameCache.IsIndexValid(playerId)) m_aPlayerNameCache.Set(playerId, string.Empty);
	}

	string GetPlayerNameFromCache(int playerId) {
		//Print("GetPlayerNameFromCache");
		//Print(m_aPlayerNameCache.ToString());
		if (m_aPlayerNameCache && m_aPlayerNameCache.IsIndexValid(playerId)) return m_aPlayerNameCache.Get(playerId);

		return string.Empty;
	}

	static RL_ServerEventManagerComponent GetEventManager() {
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return null;
		return RL_Comp<RL_ServerEventManagerComponent>.Find(gameMode);
	}

	bool IsStorageBlockedPreRestart() { return m_bIsStorageBlockedPreRestart; }

	bool IsMajorCrimeLockedPreRestart() { return m_bIsMajorCrimeLocked; }

	IEntity GetJail() {
		if (!m_jails || m_jails.Count() == 0) return null;
		return m_jails.Get(0);
	}

	void RegisterJail(IEntity jail) {
		Print("[RL_ServerEventManager] RegisterJail " + jail);
		if (!m_jails) m_jails = {};
		if (jail) m_jails.Insert(jail);
	}
}
