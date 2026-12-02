[ComponentEditorProps(category: "ReforgerTest/Spawning", description: "")]
class RL_RespawnComponentClass : SCR_RespawnComponentClass
{
}

class RL_RespawnComponent : SCR_RespawnComponent
{
	protected ref RL_RespawnUI m_respawnMenu;

	protected ref array<ref RL_CharacterAccount> m_characterAccounts = {};
	protected SCR_ChimeraCharacter m_newCharacter;

	protected ref array<string> m_clientSpawnTitles = {};
	protected ref array<vector> m_clientSpawnPositions = {};
	protected ref array<vector> m_clientSpawnRotations = {};
	
	// we don't even need this anymore because we made license plates set on  restart lol
	static const ref array<string> m_aSpawnItemRemovalList = {
		"{4B2B64395CFF15AC}Prefabs/Core/RL_LicensePlate.et",
		"{4F6673E18A5A5974}PrefabsEditable/Mines/E_Mine_PMN4.et",
		"{7A82FE978603F137}Prefabs/Weapons/Launchers/RPG7/Launcher_RPG7.et",
		"{D182DCDD72BF7E34}Prefabs/Weapons/MachineGuns/M60/MG_M60.et",
		"{4D2C1E8F3A81F894}Prefabs/Weapons/Magazines/Box_762x51_M60_100rnd_4Ball_1Tracer.et",
		"{5375FA7CB1F68573}Prefabs/Weapons/Ammo/Ammo_Grenade_HE_M406.et",
		"{2B31AEEECD592461}Prefabs/Weapons/Rifles/M110/M110Heli.et",
		"{3343A055A83CB30D}Prefabs/Weapons/Grenades/M18/Smoke_M18_Red.et"

	};

	static const ref array<string> ALLOWED_CHARACTER_PREFABS = {
		"{C465F15DDF56A6D8}Prefabs/Characters/Presets/Asian_Male_02.et",
		"{BFD6AFB8A1D8E2F9}Prefabs/Characters/Presets/Black_Male_02.et",
		"{CE23D4366B47E9B9}Prefabs/Characters/Presets/White_Male_01.et",
		"{C465F15DDF56A6D8}",
		"{BFD6AFB8A1D8E2F9}",
		"{CE23D4366B47E9B9}"
	};
	
	// Prefetched character save data - keyed by character ID
	protected ref map<string, ref EPF_CharacterSaveData> m_mPrefetchedCharacterData = new map<string, ref EPF_CharacterSaveData>();
	protected int m_iPrefetchPendingCount = 0;
	protected bool m_bPrefetchComplete = false;
	protected int m_iSpawnNotifyRetries = 0;
	protected static const int MAX_SPAWN_NOTIFY_RETRIES = 3000;
	
	// Client-side character loadout data for previews - keyed by character ID  
	protected ref map<string, ref array<string>> m_mCharacterLoadoutPrefabs = new map<string, ref array<string>>();

	// Camera shizz
	protected CameraManager m_cameraManager;
	protected CameraBase m_spawnCamera;
	protected CameraBase m_orginalCamera;
	protected bool m_bEnableCameraMoves;

	protected int m_iTimeBetweenActions = 2500; // in ms
	protected int m_iLastActionTime = -1;

	bool IsSpamming(bool silent = false)
	{
		int currentTime = System.GetTickCount();
		int diff;

		if (m_iLastActionTime == -1)
			diff = m_iTimeBetweenActions + 1; // Ensure first action isn't blocked
		else
			diff = currentTime - m_iLastActionTime;


		if (diff < m_iTimeBetweenActions)
		{
			if (!silent)
				RL_Utils.Notify("Canceled, slow down", "ACTION", 5, RL_NotificationType.ERROR);
			return true;
		}

		m_iLastActionTime = currentTime;

		return false;
	}

	SCR_ChimeraCharacter GetCharacter()
	{
		return m_newCharacter;
	}

	void SendTimeSync()
	{
		Rpc(RpcDo_SyncServerTime, System.GetUnixTime());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SyncServerTime(int serverTime)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Utils.SetServerTimeOffset(serverTime - System.GetUnixTime());
	}

	void NotifySelectCharacter()
	{
		if (!m_PlayerController || m_PlayerController.IsDeleted())
		{
			Print("[RL_RespawnComponent] NotifySelectCharacter has no player controller");
			return;
		}
		string identityId = EPF_Utils.GetPlayerUID(m_PlayerController.GetPlayerId());
		Rpc(RpcDo_NotifySelectCharacter, identityId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_NotifySelectCharacter(string identityId)
	{
		Print("RpcDo_NotifySelectCharacter");
		if(RL_Utils.IsDedicatedServer())
		{
			Print("ERROR RpcDo_NotifySelectCharacter running server side");
			return;
		}
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_RespawnMenu);
		m_respawnMenu = RL_RespawnUI.Cast(menuBase);
		if(!m_respawnMenu) return;
		m_respawnMenu.OpenSelectCharacterFrame(this, identityId);
		Rpc(RpcAsk_LoadAccounts);
	}
	void NotifyReadyForSpawn(IEntity playerEntity, RL_CharacterAccount selectedAccount, bool wasAccountUsedBefore)
	{
		//Print("NotifyReadyForSpawn 1");
		if (!playerEntity || !selectedAccount)
		{
			Print("NotifyReadyForSpawn, NO new playerEntity or selectedAccount");
			ErrorKick();
			return;
		}
		m_newCharacter = SCR_ChimeraCharacter.Cast(playerEntity);
		if (!m_newCharacter)
		{
			Print("NotifyReadyForSpawn, NO new character");
			ErrorKick();
			return;
		}
		if(wasAccountUsedBefore)
		{
			Print("NotifyReadyForSpawn 2 WasAlreadyUsedToSpawn");
			
			RL_SpawnLogic spawnLogic = RL_Utils.GetSpawnLogic();
			if (!spawnLogic)
			{
				Print("[RL_RespawnComponent] NotifyReadyForSpawn: No spawnLogic");
				ErrorKick();
				return;
			}
			
			// Get player RplId to track through callback
			RplId playerRplId = EPF_NetworkUtils.GetRplId(m_newCharacter);
			if (!playerRplId || playerRplId == RplId.Invalid())
			{
				Print("[RL_RespawnComponent] NotifyReadyForSpawn: No RplIdentity for reload");
				ErrorKick();
				return;
			}
			
			// Request character reload through spawn logic
			spawnLogic.RequestCharacterReload(playerRplId, selectedAccount.GetIdentityId(), selectedAccount.GetCharacterId());
			return;
		}
		//Print("NotifyReadyForSpawn 2");
		
		// Cache Account
		m_newCharacter.InitCharacterServer(selectedAccount);



		// Set Nametag
		Print("[RL_RespawnComponent] " + selectedAccount.GetFactions().Count());
/*
		CharacterIdentityComponent identityComponent = RL_Comp<CharacterIdentityComponent>.Find(m_newCharacter);
		if(identityComponent)
		{
			Identity characterIdentity = identityComponent.GetIdentity();
			if(characterIdentity)
				characterIdentity.SetName(selectedAccount.GetName());
			identityComponent.CommitChanges();
		}
*/
		IEntity debugSpawn = RL_SpawnPoint.GetDebugSpawnPoint();
		bool nearDebug = false;
		if(debugSpawn && RL_Utils.WithinDistance(m_newCharacter, debugSpawn, 10))
			nearDebug = true;

		bool teleportedToJail =  false;
		if (m_newCharacter.GetJailTime() > 0)
		{
			m_newCharacter.TeleportToJail();
			teleportedToJail = true;
		}
		Print("[RL_RespawnComponent] NotifyReadyForSpawn end");
		Rpc(RpcDo_NotifySpawn, nearDebug, teleportedToJail);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_NotifySpawn(bool nearDebug, bool teleportedToJail)
	{
		Print("RL_RespawnComponent RpcDo_NotifySpawn");

		//if(!selectedCharacter)
		//	return;
		if(RL_Utils.IsDedicatedServer())
		{
			Print("ERROR RL_RespawnComponent RpcDo_NotifySpawn, running server side");
			return;
		}
		PlayerController pc = GetGame().GetPlayerController();
		if(!pc)
		{
			Print("ERROR RL_RespawnComponent RpcDo_NotifySpawn, no PlayerController");
			return;
		}

		SCR_ChimeraCharacter character;
		IEntity player = pc.GetControlledEntity();
		if(player) character = SCR_ChimeraCharacter.Cast(player);

		// Wait for new entity to be handed over to player and teleported to debug
		if (!player || !character || character.IsDeleted() || !EPF_NetworkUtils.IsOwner(character) || character.GetCharacterId().IsEmpty())
		{
			m_iSpawnNotifyRetries++;
			if (m_iSpawnNotifyRetries > MAX_SPAWN_NOTIFY_RETRIES)
			{
				Print("[RL_RespawnComponent] RpcDo_NotifySpawn gave up after max retries");
				m_iSpawnNotifyRetries = 0;
				return;
			}
			Print("RpcDo_NotifySpawn - No character yet, will try again");
			GetGame().GetCallqueue().CallLater(RpcDo_NotifySpawn, 100, false, nearDebug, teleportedToJail);
			return;
		}
		m_iSpawnNotifyRetries = 0;
		Print("[RL_RespawnComponent] RpcDo_NotifySpawn 2");

/*
		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (cCtrl) {
			SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(cCtrl.GetInventoryStorageManager());
			if (storageManager) {
				SCR_CharacterInventoryStorageComponent storage = storageManager.GetCharacterStorage();
				BaseWeaponManagerComponent weaponManager = cCtrl.GetWeaponManagerComponent();

				if (cCtrl.IsGadgetInHands()) cCtrl.RemoveGadgetFromHand();
				if (storage && weaponManager && weaponManager.GetCurrentSlot() && weaponManager.GetCurrentSlot().GetWeaponEntity()) storage.UnequipCurrentItem();
			}
		}
*/
		RL_RadioUtils.SetChannelActive(0);
		
		character.InitCharacterLocal();

		if(teleportedToJail)
		{
			RL_RespawnUI.StopLoadingMusic();
			return;
		}
		
		InApartmentCheck(character);
		
		// If near debug zone, open spawn menu
		if (nearDebug)
		{
			//Print("WithinDistance Debug");
			// Open spawn menu
			OpenSpawnMenu();
		}
		else
		{
			// No spawn menu will follow, player is at their saved location
			RL_RespawnUI.StopLoadingMusic();

			GetGame().GetCallqueue().CallLater(FallingCheck, 1000, false);
		}
	}

	protected void FallingCheck() {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character) return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (controller && controller.IsFalling()) {
			vector snapPosition;
			vector pos = character.GetOrigin() + "0 100 0";

			TraceParam trace = new TraceParam();
			trace.Start = pos;

			pos[1] = character.GetWorld().GetSurfaceY(pos[0], pos[2]);
			pos[1] = SCR_TerrainHelper.GetTerrainY(pos, character.GetWorld(), true);
			trace.End = pos;

			trace.Exclude = character;
			trace.TargetLayers = EPhysicsLayerDefs.FireGeometry | EPhysicsLayerDefs.Static;
			trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;

			SCR_TerrainHelper.SnapToGeometry(snapPosition, pos, null, character.GetWorld(), traceParam: trace);

			Print("Falling Player snapPosition=" + snapPosition);
			if (!snapPosition || snapPosition == vector.Zero) return;
			SCR_Global.TeleportLocalPlayer(snapPosition);
		}
	}

	void OpenSpawnMenu(bool factionSelect = true, string selectedFaction = "")
	{
		if (factionSelect)
		{
			MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_RespawnMenu);
			m_respawnMenu = RL_RespawnUI.Cast(menuBase);
		}
		Rpc(RpcAsk_RequestSpawnPoints, factionSelect, selectedFaction);
	}

	protected void InApartmentCheck(SCR_ChimeraCharacter character)
	{
		IEntity ApartmentsSpawnLocation = GetGame().GetWorld().FindEntityByName("ApartmentsSpawnPoint");
		if (!ApartmentsSpawnLocation || !character || character.IsDeleted())
			return;

		if (vector.Distance(character.GetOrigin(), ApartmentsSpawnLocation.GetOrigin()) < 1000)
		{
			int characterApartmentId = character.GetApartmentLocationId();

			IEntity ApartmentExitLocation = GetGame().GetWorld().FindEntityByName("ApartmentExit" + characterApartmentId);
			if (!ApartmentExitLocation)
				return;

			RL_Utils.TeleportPlayer(character, ApartmentExitLocation.GetOrigin());
		}
	}

	void OnAccountSelected(RL_CharacterAccount account)
	{
		Print("SCR_RespawnComponent OnAccountSelected");
		if(!account) return;
		Rpc(RpcAsk_OnAccountSelected, account.GetCharacterId(), account.GetPrefab());
	}

	protected bool m_bCharacterSelected = false;

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OnAccountSelected(string characterId, string characterPrefab) {
		if (!m_PlayerController || m_PlayerController.IsDeleted()) return;
		int playerId = m_PlayerController.GetPlayerId();

		RL_Utils.LogRpcAsk("RpcAsk_OnAccountSelected", playerId);
		Print("[RL_RespawnComponent] RpcAsk_OnAccountSelected, playerId=" + playerId + ", characterId=" + characterId + ", prefab=" + characterPrefab);

		if (m_bCharacterSelected) {
			Print("[RL_RespawnComponent] RpcAsk_OnAccountSelected Character already selected playerId=" + playerId + " characterId=" + characterId);
			return;
		}

		if (!m_characterAccounts) {
			PrintFormat("[RL_RespawnComponent] RpcAsk_OnAccountSelected no m_characterAccounts, playerId=%1", playerId);
			ErrorKick();
			return;
		}
		
		RL_CharacterAccount selectedCharacter;
		foreach (RL_CharacterAccount character : m_characterAccounts) {
			//Print("[RL_RespawnComponent] RpcAsk_OnAccountSelected foreach");
			if (!character) continue;
			if (character.GetCharacterId() != characterId) continue;

			selectedCharacter = character;
			break;
		}
		//Print("Setting selected account");
		//Print(selectedCharacter);
		if (!selectedCharacter) {
			PrintFormat("[RL_RespawnComponent] RpcAsk_OnAccountSelected, No character selected, playerId=%1", playerId);
			ErrorKick();
			return;
		}

		RL_SpawnLogic spawnLogic = RL_Utils.GetSpawnLogic();
		if (!spawnLogic) {
			Print("[RL_RespawnComponent] RpcAsk_OnAccountSelected: No spawnLogic");
			ErrorKick();
			return;
		}

		m_bCharacterSelected = true;

		spawnLogic.OnAccountSelected(playerId, selectedCharacter);

		selectedCharacter.SetConnectedAt();
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.UpdateLastLogin(characterId);

		string rplId = "NONE";
		if(m_PlayerController && !m_PlayerController.IsDeleted() && m_PlayerController.GetRplIdentity()) rplId = m_PlayerController.GetRplIdentity().ToString();

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm) return;
		Print(string.Format("NLBACKEND AccountSelected uid=%1, playerId=%2, RplIdentity=%3, characterId=%4, characterName=%5, name=%6",
			selectedCharacter.GetIdentityId(),
			playerId,
			rplId,
			characterId,
			selectedCharacter.GetName(),
			pm.GetPlayerName(playerId)
		));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LoadAccounts()
	{
		if (!m_PlayerController || m_PlayerController.IsDeleted())
		{
			Print("------------ RpcAsk_LoadAccounts, no m_PlayerController");
			return;
		}
		int playerId = m_PlayerController.GetPlayerId();
		RL_Utils.LogRpcAsk("RpcAsk_LoadAccounts", playerId);
		string identityId = EPF_Utils.GetPlayerUID(playerId);
		if (!identityId) return;
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.LoadCharacters(this, "OnAccountsLoaded", identityId);
		
		string rplId = "NONE";
		if(m_PlayerController && !m_PlayerController.IsDeleted() && m_PlayerController.GetRplIdentity())
			rplId = m_PlayerController.GetRplIdentity().ToString();
			PlayerManager pm = GetGame().GetPlayerManager();
			if (!pm) return;
			Print(string.Format("NLBACKEND LoadAccounts uid=%1, playerId=%2, RplIdentity=%3, platform=%4, name=%5",
				identityId,
				playerId,
				rplId,
				pm.GetPlatformKind(playerId),
				pm.GetPlayerName(playerId)
		));
	}

	void OnAccountsLoaded(bool success, string results) {
		Print("[RL_RespawnComponent] OnAccountsLoaded");
		//Print(results);
		if (!success) {
			Print("OnAccountsLoaded success false");
			ErrorKick();
			return;
		}

		if (!results || results.IsEmpty()) {
			Print("[RL_RespawnComponent] OnAccountsLoaded empty results");
			ErrorKick();
			return;
		}

		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext || !loadContext.LoadFromString(results)) {
			Print("[RL_RespawnComponent] ERROR OnAccountsLoaded failed to import JSON=" + results);
			ErrorKick();
			return;
		}

		int whitelist = 0, linked = 0, online = 0;
		float ban_expire_seconds = -1;
		loadContext.ReadValue("whitelist", whitelist);
		loadContext.ReadValue("linked", linked);
		loadContext.ReadValue("online", online);
		loadContext.ReadValue("ban_expire_seconds", ban_expire_seconds);
		if (ban_expire_seconds > 0) {
			Print("[RL_RespawnComponent] Banned, time remaining: " + ban_expire_seconds);
		  	GetGame().GetCallqueue().CallLater(ErrorKick, 5000, false);
		} else if (whitelist == -1) {
			Print("[RL_RespawnComponent] not whitelisted1");
			GetGame().GetCallqueue().CallLater(ErrorKick, 9500, false);
		} else if (whitelist == -2) {
			Print("[RL_RespawnComponent] not whitelisted2");
			GetGame().GetCallqueue().CallLater(ErrorKick, 9500, false);
		} else if (whitelist == -3) {
			Print("[RL_RespawnComponent] not whitelisted3");
			GetGame().GetCallqueue().CallLater(ErrorKick, 9500, false);
		} else if (linked == -1) {
			Print("[RL_RespawnComponent] not linked");
			GetGame().GetCallqueue().CallLater(ErrorKick, 89500, false);
		} else if (online == -1) {
			Print("[RL_RespawnComponent] still connected to other server");
			GetGame().GetCallqueue().CallLater(ErrorKick, 19500, false);
		} else if (online == -2) {
			Print("[RL_RespawnComponent] too recently on other server");
			GetGame().GetCallqueue().CallLater(ErrorKick, 19500, false);
		}

		m_characterAccounts = CastCharacterAccounts(results);
		if (!m_characterAccounts) {
			Print("OnAccountsLoaded no m_characterAccounts");
			m_characterAccounts = {};
		}

		if (!m_PlayerController || m_PlayerController.IsDeleted()) {
			Print("[RL_RespawnComponent] OnAccountsLoaded no m_PlayerController for RPC");
			return;
		}

		// Prefetch only first character's data
		if (m_characterAccounts.Count() > 0) {
			PrefetchCharacterData(m_characterAccounts[0].GetCharacterId());
		}

		Rpc(RpcDo_OnAccountsLoaded, success, results);
		//Print("[RL_RespawnComponent] OnAccountsLoaded Done");
	}
	
	// Prefetch single character data
	protected void PrefetchCharacterData(string characterId)
	{
		if (!characterId || characterId.IsEmpty()) return;

		if (!m_PlayerController || m_PlayerController.IsDeleted()) {
			Print("[PrefetchCharacterData] no player controller 1");
			return;
		}

		// Check if already cached
		if (m_mPrefetchedCharacterData && m_mPrefetchedCharacterData.Contains(characterId))
		{
			Print(string.Format("[RL_RespawnComponent] PrefetchCharacterData: Character %1 already cached", characterId));
			return;
		}
		
		Print(string.Format("[RL_RespawnComponent] PrefetchCharacterData: Fetching data for characterId=%1", characterId));
		
		Tuple1<string> context = new Tuple1<string>(characterId);
		EDF_DbFindCallbackSingle<EPF_CharacterSaveData> prefetchCallback(this, "OnCharacterDataPrefetched", context);
		EPF_PersistenceEntityHelper<EPF_CharacterSaveData>.GetRepository().FindAsync(characterId, prefetchCallback);
	}

	void RequestCharacterLoadout(string characterId) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_mCharacterLoadoutPrefabs && m_mCharacterLoadoutPrefabs.Contains(characterId)) return;

		Rpc(RpcAsk_RequestCharacterLoadout, characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestCharacterLoadout(string characterId) {
		int playerId = -1;
		if(m_PlayerController && !m_PlayerController.IsDeleted()) playerId = m_PlayerController.GetPlayerId();
		RL_Utils.LogRpcAsk("RpcAsk_RequestCharacterLoadout", playerId);

		if (!m_PlayerController || m_PlayerController.IsDeleted()) {
			Print("[RpcAsk_RequestCharacterLoadout] no player controller 0");
			return;
		}

		if (m_bCharacterSelected) {
			Print("[RpcAsk_RequestCharacterLoadout] Character already selected playerId=" + playerId + " characterId=" + characterId);
			return;
		}

		// Check if already cached
		if (m_mPrefetchedCharacterData && m_mPrefetchedCharacterData.Contains(characterId)) {
			EPF_CharacterSaveData characterData = m_mPrefetchedCharacterData.Get(characterId);
			if (characterData) {
				array<string> loadoutPrefabs = ExtractLoadoutPrefabs(characterData);
				if (loadoutPrefabs && loadoutPrefabs.Count() > 0) {
					if (!m_PlayerController || m_PlayerController.IsDeleted()) {
						Print("[RpcAsk_RequestCharacterLoadout] no player controller");
						return;
					}
					Rpc(RpcDo_ReceiveCharacterLoadout, characterId, loadoutPrefabs);
				}
			}
			return;
		}

		PrefetchCharacterData(characterId);
	}

	void OnCharacterDataPrefetched(EDF_EDbOperationStatusCode statusCode, EPF_CharacterSaveData characterData, Managed context) {
		if (!m_PlayerController || m_PlayerController.IsDeleted()) {
			Print("[RL_RespawnComponent] OnCharacterDataPrefetched no player controller 0");
			return;
		}

		Tuple1<string> typedContext = Tuple1<string>.Cast(context);
		if (!typedContext) return;

		string characterId = typedContext.param1;
		Print(string.Format("[RL_RespawnComponent] OnCharacterDataPrefetched: characterId=%1, hasData=%2", characterId, characterData != null));

		if (characterData) {
			if (m_mPrefetchedCharacterData) {
				if (m_mPrefetchedCharacterData.Contains(characterId)) {
					m_mPrefetchedCharacterData.Set(characterId, characterData);
				} else {
					m_mPrefetchedCharacterData.Insert(characterId, characterData);
				}
			}

			// Extract loadout item prefabs and send to client
			array<string> loadoutPrefabs = ExtractLoadoutPrefabs(characterData);
			if (loadoutPrefabs && loadoutPrefabs.Count() > 0) {
				if (!m_PlayerController || m_PlayerController.IsDeleted()) {
					Print("[OnCharacterDataPrefetched] no player controller");
					return;
				}
				Rpc(RpcDo_ReceiveCharacterLoadout, characterId, loadoutPrefabs);
			}
		} else {
			if (m_mPrefetchedCharacterData) {
				if (m_mPrefetchedCharacterData.Contains(characterId)) {
					m_mPrefetchedCharacterData.Set(characterId, null);
				} else {
					m_mPrefetchedCharacterData.Insert(characterId, null);
				}
			}

			Rpc(RpcDo_ReceiveCharacterLoadout, characterId, null);
		}
	}

	protected array<string> ExtractLoadoutPrefabs(EPF_CharacterSaveData saveData)
	{
		array<string> prefabs = {};
		if (!saveData)
			return prefabs;
		
		EPF_CharacterInventoryStorageComponentSaveData charInventorySaveData = EPF_ComponentSaveDataGetter<EPF_CharacterInventoryStorageComponentSaveData>.GetFirst(saveData);
		if (!charInventorySaveData)
			return prefabs;
		
		// Extract prefabs from loadout slots (clothes, vest, backpack, etc.)
		// m_aSlots contains EPF_PersistentInventoryStorageSlot items with m_pEntity containing the item save data
		if (charInventorySaveData.m_aSlots)
		{
			foreach (EPF_PersistentInventoryStorageSlot slot : charInventorySaveData.m_aSlots)
			{
				if (slot && slot.m_pEntity && slot.m_pEntity.m_rPrefab && !slot.m_pEntity.m_rPrefab.IsEmpty())
				{
					prefabs.Insert(slot.m_pEntity.m_rPrefab);
				}
			}
		}
		
		return prefabs;
	}

	EPF_CharacterSaveData GetPrefetchedCharacterData(string characterId) {
		if (!m_mPrefetchedCharacterData) return null;

		return m_mPrefetchedCharacterData.Get(characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ReceiveCharacterLoadout(string characterId, array<string> loadoutPrefabs) {
		Print(string.Format("[RL_RespawnComponent] RpcDo_ReceiveCharacterLoadout: characterId=%1, prefabCount=%2", characterId, loadoutPrefabs.Count()));
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_mCharacterLoadoutPrefabs) m_mCharacterLoadoutPrefabs = new map<string, ref array<string>>();

		if (m_mCharacterLoadoutPrefabs.Contains(characterId)) {
			Print("[RL_RespawnComponent] RpcDo_ReceiveCharacterLoadout contains");
			m_mCharacterLoadoutPrefabs.Set(characterId, loadoutPrefabs);
		} else {
			Print("[RL_RespawnComponent] RpcDo_ReceiveCharacterLoadout insert");
			m_mCharacterLoadoutPrefabs.Insert(characterId, loadoutPrefabs);
		}
		Print("[RL_RespawnComponent] RpcDo_ReceiveCharacterLoadout count " + m_mCharacterLoadoutPrefabs.Count());

		// Update the UI if menu is open
		if (m_respawnMenu) m_respawnMenu.OnCharacterLoadoutReceived(characterId, loadoutPrefabs);
	}

	array<string> GetCharacterLoadoutPrefabs(string characterId) {
		if (!m_mCharacterLoadoutPrefabs) return null;

		return m_mCharacterLoadoutPrefabs.Get(characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_OnAccountsLoaded(bool success, string results) {
		Print("RpcDo_OnAccountsLoaded");
		if(RL_Utils.IsDedicatedServer()) {
			Print("[RL_RespawnComponent] ERROR RpcDo_OnAccountsLoaded running server side");
			return;
		}
		
		if (!results || results.IsEmpty()) {
			Print("[RL_RespawnComponent] ERROR RpcDo_OnAccountsLoaded empty results");
			ErrorKick();
			return;
		}
		
		if (!m_respawnMenu) {
			Print("[RL_RespawnComponent] ERROR RpcDo_OnAccountsLoaded no m_respawnMenu");
			return;
		}

		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext || !loadContext.LoadFromString(results)) {
			Print("[RL_RespawnComponent] ERROR RpcDo_OnAccountsLoaded failed to import JSON");
			ErrorKick();
			return;
		}

		loadContext.ReadValue("data", m_characterAccounts);
		if (!m_characterAccounts) {
			Print("[RL_RespawnComponent] CastCharacterAccounts failed to read data array");
			ErrorKick();
			return;
		}

		int acountid = 0, whitelist = 0, linked = 0, online = 0;
		float ban_expire_seconds = -1;
		string uid, ban_note = "";
		loadContext.ReadValue("accountid", acountid);
		loadContext.ReadValue("whitelist", whitelist);
		loadContext.ReadValue("linked", linked);
		loadContext.ReadValue("online", online);
		loadContext.ReadValue("uid", uid);
		loadContext.ReadValue("ban_expire_seconds", ban_expire_seconds);
		loadContext.ReadValue("ban_note", ban_note);

		if (ban_expire_seconds > 0) {
			//Print("Banned, time remaining: " + ban_expire_seconds + "s reason: " + ban_note);
			m_respawnMenu.ShowBanned(ban_expire_seconds, ban_note, acountid);
			m_characterAccounts = {};
			return;
		}

		if (linked == -1) {
			//Print("not linked!!");
			m_respawnMenu.ShowNotLinked(acountid, uid);
			m_characterAccounts = {};
			return;
		} else if (whitelist == -1) {
			m_respawnMenu.ShowNotWhitelisted(acountid, uid);
			m_characterAccounts = {};
			return;
		} else if (whitelist == -2) {
			m_respawnMenu.ShowNotWhitelisted(acountid, uid);
			m_characterAccounts = {};
			return;
		} else if (whitelist == -3) {
			m_respawnMenu.ShowNotWhitelisted(acountid, uid);
			m_characterAccounts = {};
			return;
		} else if (online == -1) {
			Print("[RL_RespawnComponent] still connected to other server");
			m_respawnMenu.ShowRecentlyOnOtherServer(acountid, false);
			m_characterAccounts = {};
			return;
		} else if (online == -2) {
			Print("[RL_RespawnComponent] too recently on other server");
			m_respawnMenu.ShowRecentlyOnOtherServer(acountid, true);
			m_characterAccounts = {};
			return;
		}

		m_respawnMenu.ShowMOTD();

		m_respawnMenu.OnAccountsLoaded(success, m_characterAccounts);
	}

	array<ref RL_CharacterAccount> CastCharacterAccounts(string data)
	{
		if (!data || data.IsEmpty())
		{
			Print("[RL_RespawnComponent] CastCharacterAccounts empty data");
			return null;
		}
		
		array<ref RL_CharacterAccount> castedResults;
		JsonLoadContext loadContext = new JsonLoadContext();
		
		if (!loadContext || !loadContext.LoadFromString(data))
		{
			Print("[RL_RespawnComponent] CastCharacterAccounts failed to import JSON");
			return null;
		}
		
		if (!loadContext.ReadValue("data", castedResults))
		{
			Print("[RL_RespawnComponent] CastCharacterAccounts failed to read data array");
			return null;
		}

		return castedResults;
	}

	void AddCharacter(string name, int age, string prefab) {
		//Print("AddCharacter");
		Rpc(RpcAsk_AddCharacter, name, age, prefab);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AddCharacter(string name, int age, string prefab) {
		Print("RpcAsk_AddCharacter");
		int playerId = -1;
		if(m_PlayerController && !m_PlayerController.IsDeleted()) playerId = m_PlayerController.GetPlayerId();
		RL_Utils.LogRpcAsk("RpcAsk_AddCharacter", playerId);

		string identityId = EPF_Utils.GetPlayerUID(playerId);
		if (!identityId) return;

		if (m_bCharacterSelected) {
			Print("[RL_RespawnComponent] RpcAsk_AddCharacter Character already selected playerId=" + playerId + " identityId=" + identityId);
			Rpc(RpcDo_CharacterCreationError, "Character already selected");
			return;
		}

		array<string> nameParts = {};
		name.Split(" ", nameParts, true);

		if (nameParts.Count() < 2) {
			Rpc(RpcDo_CharacterCreationError, "Character name must contain both first and last name");
			return;
		}

		if (nameParts[0].Length() < 2 || nameParts[1].Length() < 2) {
			Rpc(RpcDo_CharacterCreationError, "First and last names must be at least 2 characters long");
			return;
		}

		if (nameParts[0].Length() > 32 || nameParts[1].Length() > 32) {
			Rpc(RpcDo_CharacterCreationError, "Names must be less than 32 characters long");
			return;
		}

		if (m_characterAccounts) {
			foreach (RL_CharacterAccount existingCharacter : m_characterAccounts) {
				//Print("[RL_RespawnComponent] RpcAsk_AddCharacter foreach");
				if (existingCharacter && existingCharacter.GetName() == name) {
					Rpc(RpcDo_CharacterCreationError, "A character with this name already exists");
					return;
				}
			}
		}

		if (age < 18 || age > 80) {
			Rpc(RpcDo_CharacterCreationError, "Age must be between 18 and 80");
			return;
		}

		if (prefab.IsEmpty() || !ALLOWED_CHARACTER_PREFABS.Contains(prefab)) {
			PrintFormat("[RL_RespawnComponent] RpcAsk_AddCharacter: invalid prefab=%1, playerId=%2", prefab, playerId);
			Rpc(RpcDo_CharacterCreationError, "Invalid character model selected");
			return;
		}

		RL_CharacterAccount characterAccount = RL_CharacterAccount.Create(identityId, name, age, prefab);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.AddCharacter(this, "AddCharacterCallback", characterAccount);
	}

	void AddCharacterCallback(bool success, string data)
	{
		if (!success || !data || data == "" || data == "Name in use" || data == "Failed to insert character")
		{
			Print("[AddCharacterCallback] Name in Use");
			Rpc(RpcDo_CharacterCreationNameInUse);
			return;
		}

		if (data == "Character limit reached")
		{
			Print("[AddCharacterCallback] Character limit reached");
			Rpc(RpcDo_CharacterCreationLimitReached);
			return;
		}

		Rpc(RpcAsk_LoadAccounts);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CharacterCreationNameInUse()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (m_respawnMenu)
		{
			m_respawnMenu.ShowNameInUse();
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CharacterCreationLimitReached()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (m_respawnMenu)
		{
			m_respawnMenu.ShowCharacterLimitReached();
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CharacterCreationError(string errorMessage)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (m_respawnMenu)
		{
			m_respawnMenu.OnCharacterCreationError(errorMessage);
		}
	}

	void OnSpawnSelected(IEntity player, vector spawnVector, vector spawnVectorRotation)
	{
		Print("SCR_RespawnComponent OnSpawnSelected");
		Print(spawnVectorRotation);
		IEntity localPlayer = RL_Utils.GetLocalCharacterEntity();
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(localPlayer);
		if(character)
		{
			Print("SCR_RespawnComponent OnSpawnSelected - Full Heal before spawn teleport");
			character.Heal();
		}
		RL_Utils.TeleportPlayer(localPlayer, spawnVector, spawnVectorRotation);
		// Remove blacklisted items from inventory when spawning
		Rpc(RpcAsk_RemoveBlacklistedItems);
		// todo change this to actually spawn the player instead of teleport?
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RemoveBlacklistedItems()
	{
		int playerId = -1;
		if (m_PlayerController && !m_PlayerController.IsDeleted())
			playerId = m_PlayerController.GetPlayerId();

		RL_Utils.LogRpcAsk("RpcAsk_RemoveBlacklistedItems", playerId);
		if (!m_PlayerController || m_PlayerController.IsDeleted()) return;
		
		IEntity playerEntity = m_PlayerController.GetControlledEntity();
		if (!playerEntity) return;

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(playerEntity);
		if (metabolism) metabolism.UnInfectPlayer(false);

		RemoveBlacklistedItemsFromInventory(playerEntity);
	}

	protected void RemoveBlacklistedItemsFromInventory(IEntity playerEntity)
	{
		if (!playerEntity || !m_aSpawnItemRemovalList || m_aSpawnItemRemovalList.Count() == 0)
			return;
		
		SCR_InventoryStorageManagerComponent inventoryManager = SCR_InventoryStorageManagerComponent.Cast(
			playerEntity.FindComponent(SCR_InventoryStorageManagerComponent)
		);

		if (!inventoryManager) return;
		
		foreach (string prefabPath : m_aSpawnItemRemovalList)
		{
			if (prefabPath.IsEmpty()) continue;
			
			array<IEntity> foundItems = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, prefabPath, true);
			foreach (IEntity item : foundItems)
			{
				if (!item) continue;
				Print(string.Format("[RL_RespawnComponent] Removing blacklisted item %1 from inventory on spawn", prefabPath));
				inventoryManager.TryDeleteItem(item);
			}
		}
	}

	void SetRespawnCamera()
	{
		//Print("SetRespawnCamera");
		if (!m_cameraManager)
			m_cameraManager = GetGame().GetCameraManager();
		if (!m_orginalCamera)
			m_orginalCamera = m_cameraManager.CurrentCamera();

		if (!m_spawnCamera)
		{
			Resource res = Resource.Load("{D6DE32D1C0FCC1C7}Prefabs/Editor/Camera/ManualCameraBase.et");
			if (res)
				m_spawnCamera = CameraBase.Cast(RL_Utils.SpawnEntityPrefabLocal(res));
		}
		if (m_cameraManager && m_spawnCamera)
		{
			m_cameraManager.SetCamera(m_spawnCamera);
		}
	}
	CameraBase GetSpawnCamera()
	{
		if (m_spawnCamera)
			return m_spawnCamera;
		return null;
	}
	void RemoveRespawnCamera()
	{
		//Print("RemoveRespawnCamera");
		if (m_cameraManager && m_orginalCamera)
		{
			//Print("[RemoveRespawnCamera] SetCamera");
			m_cameraManager.SetCamera(m_orginalCamera);
		}
		if (m_spawnCamera && !m_spawnCamera.IsDeleted())
		{
			Print("[DeleteDebug] RemoveRespawnCamera");
			SCR_EntityHelper.DeleteEntityAndChildren(m_spawnCamera);
		}
	}

	protected int m_iNextKickTime = 0;
	protected void ErrorKick() {
		int currentTime = System.GetUnixTime();
		if (m_iNextKickTime > currentTime) {
			Print("[RL_RespawnComponent] ErrorKick Antispam");
			return;
		}
		m_iNextKickTime = currentTime + 1;

		PlayerController pc = GetPlayerController();
		if(!pc) return;
		int playerId = pc.GetPlayerId();
		PlayerManager pm = GetGame().GetPlayerManager();
		if(!pm) return;
		pm.KickPlayer(playerId, PlayerManagerKickReason.ERROR);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestSpawnPoints(bool factionSelect, string selectedFaction)
	{
		Print("RpcAsk_RequestSpawnPoints");
		int playerId = -1;
		if(m_PlayerController && !m_PlayerController.IsDeleted())
			playerId = m_PlayerController.GetPlayerId();
		RL_Utils.LogRpcAsk("RpcAsk_RequestSpawnPoints", playerId);
		if (!m_PlayerController || m_PlayerController.IsDeleted()) return;

		IEntity player = m_PlayerController.GetControlledEntity();
		if(!player || player.IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
		if (!character) return;

		array<ref RL_FactionsData> factions = character.GetFactions();
		//PrintFormat("[RL_RespawnComponent] Faction count=%1", factions.Count());
		if (factions && factions.Count() > 0 && factionSelect)
		{
			//show faction login select screen
			//Print("[RL_RespawnComponent] Faction login");

			array<string> names = {};
			array<string> ranks = {};
			array<string> depts = {};
			array<string> types = {};

			foreach (RL_FactionsData faction : factions)
			{
				names.Insert(faction.GetFactionName());
				ranks.Insert(faction.GetFactionRank().ToString());
				depts.Insert(faction.GetFactionDept().ToString());
				types.Insert(faction.GetFactionType().ToString());
			}

			Rpc(RpcDo_ShowFactionLogin, names, ranks, depts, types);
			return;
		}

		if (selectedFaction != "") {
			character.SetCurrentFaction(selectedFaction);
		}

		array<EPF_SpawnPoint> availableSpawnPoints = RL_SpawnPoint.GetSpawnPointsForPlayer(
			character.GetCharacterId().ToInt(), 
			character.IsPolice(), 
			character.IsMedic(),
			character.GetAdminLevel() > 0,
			character.GetCurrentFaction(),
			character.GetGangId()
		);
		if (!availableSpawnPoints) return;

		array<string> titles = {};
		array<vector> positions = {};
		array<vector> rotations = {}; // todo put these into a class/array

		foreach (EPF_SpawnPoint spawnPoint : availableSpawnPoints)
		{
			//Print("[RL_RespawnComponent] RpcAsk_RequestSpawnPoints foreach");
			RL_SpawnPoint castedSpawn = RL_SpawnPoint.Cast(spawnPoint);
			if (castedSpawn)
			{
				vector position, yawPitchRoll;
				castedSpawn.GetPosYPR(position, yawPitchRoll);

				titles.Insert(castedSpawn.GetTitle());
				positions.Insert(position);
				rotations.Insert(yawPitchRoll);
			}
		}
		
		Rpc(RpcDo_ReceiveSpawnPoints, titles, positions, rotations);

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
		if (metabolism) metabolism.UnInfectPlayer(false);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ReceiveSpawnPoints(array<string> titles, array<vector> positions, array<vector> rotations)
	{
		Print("[RL_RespawnComponent] RpcDo_ReceiveSpawnPoints");
		if(RL_Utils.IsDedicatedServer()) return;
		m_clientSpawnTitles = titles;
		m_clientSpawnPositions = positions;
		m_clientSpawnRotations = rotations;
		
		if (m_respawnMenu)
		{
			m_respawnMenu.SetSpawnPoints(m_clientSpawnTitles, m_clientSpawnPositions, m_clientSpawnRotations);
			m_respawnMenu.OpenSelectSpawnFrame(this);
		}
	}
	void ~RL_RespawnComponent()
	{
		Print("[RL_RespawnComponent] Deleted");
		GetGame().GetCallqueue().Remove(RpcDo_NotifySpawn);
		m_iSpawnNotifyRetries = 0;
		RemoveRespawnCamera();
		m_respawnMenu = null;
		m_characterAccounts = null;
		m_newCharacter = null;
		m_clientSpawnTitles = null;
		m_clientSpawnPositions = null;
		m_clientSpawnRotations = null;
		m_mPrefetchedCharacterData = null;
		m_mCharacterLoadoutPrefabs = null;
		m_bCharacterSelected = false;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowFactionLogin(array<string> names, array<string> ranks, array<string> depts, array<string> types)
	{
		Print("[RL_RespawnComponent] RpcDo_ShowFactionLogin");
		if (RL_Utils.IsDedicatedServer()) return;

		if (m_respawnMenu)
		{
			names.Insert("None");
			ranks.Insert("0");
			depts.Insert("0");
			types.Insert("0");
			m_respawnMenu.SetFactions(names, ranks, depts, types);
			m_respawnMenu.OpenSelectFactionFrame(this);
		}
	}
}

modded enum PlayerManagerKickReason {
	ERROR = 33
}
