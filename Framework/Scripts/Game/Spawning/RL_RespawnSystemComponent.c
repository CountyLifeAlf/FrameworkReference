[BaseContainerProps(category: "Respawn")]
class RL_SpawnLogic : SCR_SpawnLogic
{
	#ifdef WORKBENCH
	[Attribute(defvalue: EPF_EPlayFromCameraHandling.IGNORE.ToString(), uiwidget: UIWidgets.ComboBox, desc: "", enums: ParamEnumArray.FromEnum(EPF_EPlayFromCameraHandling))]
	EPF_EPlayFromCameraHandling m_ePlayFromCameraHandling;

	protected bool m_bUseFromCamera;
	protected vector m_vFromCameraPosition;
	protected vector m_vFromCameraYPR;
	#endif

	protected ref map<int, IEntity> m_mLoadingCharacters = new map<int, IEntity>();

	[Attribute(category: "New character defaults")]
	protected ref array<ResourceName> m_aDefaultCharacterPrefabs;

	[Attribute(category: "New character defaults")]
	protected ref array<ref EL_DefaultLoadoutItem> m_aDefaultCharacterItems;

	
	protected ref map<int, ref RL_CharacterAccount> m_selectedCharacters = new map<int, ref RL_CharacterAccount>();
	protected ref map<int, bool> m_selectedCharactersUsedTracker = new map<int, bool>();
	protected int m_serverStartTime = 0;
	SCR_MissionHeader m_missionHeader;

	protected static RL_SpawnLogic s_Instance;

	static RL_SpawnLogic GetInstance()
	{
		return s_Instance;
	}

	override void OnInit(SCR_RespawnSystemComponent owner)
	{
		s_Instance = this;
		super.OnInit(owner);
	}

	override void OnPlayerRegistered_S(int playerId)
	{
		SCR_RespawnComponent respawnComponent = GetPlayerRespawnComponent_S(playerId);
		respawnComponent.GetOnRespawnRequestInvoker_S().Insert(OnPlayerSpawnRequest_S);
		respawnComponent.GetOnRespawnResponseInvoker_S().Insert(OnPlayerSpawnResponse_S);
	}

	void OnCharacterLoadCompleteCallback(Managed context)
	{
		auto typedContext = Tuple3<int, EPF_CharacterSaveData, EPF_PersistenceComponent>.Cast(context);
		OnCharacterLoadComplete(typedContext.param1, typedContext.param2, typedContext.param3);
	}

	protected void CreateCharacter(int playerId, string characterPersistenceId)
	{
		ResourceName prefab = GetCreationPrefab(playerId, characterPersistenceId);

		vector position, yawPitchRoll;
		GetCreationPosition(playerId, characterPersistenceId, position, yawPitchRoll);

		#ifdef WORKBENCH
		if (m_bUseFromCamera)
		{
			position = m_vFromCameraPosition;
			yawPitchRoll = m_vFromCameraYPR;
		}
		#endif

		IEntity character = EPF_Utils.SpawnEntityPrefab(prefab, position + "0 0.1 0", yawPitchRoll);
		m_mLoadingCharacters.Set(playerId, character);

		EPF_PersistenceComponent persistenceComponent = EPF_Component<EPF_PersistenceComponent>.Find(character);
		if (persistenceComponent)
		{
			persistenceComponent.SetPersistentId(characterPersistenceId);
			OnCharacterCreated(playerId, characterPersistenceId, character);
			HandoverToPlayer(playerId, character);
		}
		else
		{
			Print(string.Format("Could not create new character, prefab '%1' is missing component '%2'.", prefab, EPF_PersistenceComponent), LogLevel.ERROR);
			SCR_EntityHelper.DeleteEntityAndChildren(character);
			return;
		}
	}

	override void OnPlayerKilled_S(int playerId, IEntity playerEntity, IEntity killerEntity, notnull Instigator killer)
	{
		PrintFormat("[RL_SpawnLogic] OnPlayerKilled_S, DELETING, playerId=%1", playerId);

		OnPlayerEntityLost_S(playerId);


		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if(!character || character.IsDeleted() || !character.IsValidCharacter())
		{
			PrintFormat("[RL_SpawnLogic] OnPlayerKilled_S, NOT VALID CHARACTER, playerId=%1", playerId);
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}
		string characterId = character.GetCharacterId();

		PrintFormat("[RL_SPAWN_DEBUG] OnPlayerKilled_S queuing DelayedDelete+CreateCharacter playerId=%1 charId=%2", playerId, characterId);
		GetGame().GetCallqueue().CallLater(DelayedDelete, 100, false, character);
		GetGame().GetCallqueue().CallLater(CreateCharacter, 200, false, playerId, characterId);
	}
	override void OnPlayerDisconnected_S(int playerId, KickCauseCode cause, int timeout)
	{
		PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S, playerId=%1, cause=%2, timeout=%3)", playerId, cause, timeout);

		SCR_RespawnComponent respawnComponent = GetPlayerRespawnComponent_S(playerId);
		if(!respawnComponent)
		{
			PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S no respawnComponent, playerId=%1", playerId);
			return;
		}
		OnRespawnRequestInvoker rReqInvoker = respawnComponent.GetOnRespawnRequestInvoker_S();
		OnRespawnResponseInvoker rResInvoker = respawnComponent.GetOnRespawnResponseInvoker_S();
		if(rReqInvoker) rReqInvoker.Remove(OnPlayerSpawnRequest_S);
		if(rResInvoker) rResInvoker.Remove(OnPlayerSpawnResponse_S);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(eventManager)
			eventManager.ClearPlayerNameFromCache(playerId);

		SCR_ChimeraCharacter character;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if(pc)
		{
			IEntity entity = pc.GetControlledEntity();
			if(entity)
				character = SCR_ChimeraCharacter.Cast(entity);
			SCR_PlayerController scrPc = SCR_PlayerController.Cast(pc);
			if(scrPc) ForgetControlledEntityIds(scrPc);
			//if(m_Persistence) m_Persistence.StopTracking(scrPc);
		} else {
			PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S no PlayerController, playerId=%1", playerId);
		}
		if (character)
		{
			IEntity parent = character.GetParent();
			int connectedTime = character.GetConnectedForSeconds();
			int totalPlayTime = character.GetTotalPlayTime();
			string characterName = character.GetCharacterName();
			string characterId = character.GetCharacterId();


			Print(string.Format("[RL_SpawnLogic] Player %1 disconnected after being connected for %2 seconds, total play time %3 seconds", characterName, connectedTime, totalPlayTime));

			characterHelper.UpdatePlayTime(characterId, character.GetIdentityId(), totalPlayTime, true);
			character.DeleteAllMarkers();
			character.SetFactionActivityLogout();

			RL_LapTimerManager lapManager = RL_LapTimerManager.GetInstance();
			if(lapManager) lapManager.RemoveCharacterTimer(characterId);

			string houseId = character.GetOwnedHouseId();
			if(houseId && !houseId.IsEmpty())
			{
				RL_HouseManager houseManager = RL_HouseManager.GetInstance();
				if(houseManager)
				{
					houseManager.ClearLoadedUpgradeHouseId(houseId);
					RL_HouseComponent houseComp = houseManager.GetHouseCompByUniqueId(houseId);
					if(houseComp)
					{
						houseComp.ClearDynamicUpgrades();
						houseComp.ClearUpgrades();
					}
				}
			}

			BaseGameMode gameMode = GetGame().GetGameMode();
			if(gameMode)
			{
				RL_ApartmentManagerComponent apartmentManager = RL_Comp<RL_ApartmentManagerComponent>.Find(gameMode);
				if (apartmentManager) apartmentManager.DeleteApartment(characterId, true);
			}
			if (parent && EntityUtils.IsPlayerVehicle(parent) && !RL_EscortVehicle.Cast(parent)) {
				CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
				if (compartmentAccess)
				{
					BaseCompartmentSlot compartment = compartmentAccess.GetCompartment();
					if (compartment && compartment.IsPiloting())
					{
						//Print("++++++++++++ LOGGED OUT WHILE DRIVING !!!");
						CarControllerComponent m_Vehicle_c = RL_Comp<CarControllerComponent>.Find(parent);
						if (m_Vehicle_c)
							m_Vehicle_c.SetPersistentHandBrake(true);
					}
				}
			}

			SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
			if (dmc && dmc.IsWaitingForCpr())
			{
				PrintFormat("[RL_SpawnLogic] Combat log, deleting playerId=%1", playerId);
				JsonSaveContext jsonData = new JsonSaveContext();
				//Print("[RL_SpawnLogic] OnPlayerDisconnected_S GetOrigin");
				jsonData.WriteValue("location", character.GetOrigin().ToString());
				jsonData.WriteValue("characterName", character.GetCharacterName());
				jsonData.WriteValue("death_id", dmc.GetDeathId());

				characterHelper.PlayerLog(characterId, "Combat Log", jsonData.SaveToString());

				//Trigger delete from database
				EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
				if (persistence)
				{
					persistence.OnDelete(character);
					persistence.Delete();
				}
				GetGame().GetCallqueue().CallLater(DelayedDelete, 2000, false, character);
				return;
			}
		} else {
			if (pc && pc.GetPlayerId())
			{
				characterHelper.UpdateOnlineState(EPF_Utils.GetPlayerUID(pc.GetPlayerId()), true);
			}
		}
		if(!character || character.IsDeleted())
		{
			PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S - Transient Character, playerId=%1", playerId);
			GetGame().GetCallqueue().CallLater(CleanupTransientCharacter, 5000, false, playerId);
		} else {
			PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S - Deleting Normal Character, playerId=%1", playerId);
			SaveCharacter(playerId, character, false);
			GetGame().GetCallqueue().CallLater(DelayedDelete, 5000, false, character);
		}
	}
	protected void DelayedDelete(SCR_ChimeraCharacter character)
	{
		if(!character || character.IsDeleted()) return;

		int controllingPlayerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(character);
		if (controllingPlayerId > 0)
		{
			PrintFormat("[RL_SPAWN_DEBUG] DelayedDelete SKIP charId=%1 still controlled by playerId=%2", character.GetCharacterId(), controllingPlayerId);
			return;
		}

		string charId = character.GetCharacterId();
		PrintFormat("[RL_SPAWN_DEBUG] DelayedDelete charId=%1", charId);
		EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
		if (persistence) persistence.PauseTracking();
		RL_Utils.DeleteEntity(character, 1, "DelayedDelete");
	}
	protected void CleanupTransientCharacter(int playerId)
	{
		PrintFormat("[RL_SpawnLogic] DelayedCleanupTransient, playerId=%1", playerId);
		if(!m_mLoadingCharacters) return;
		IEntity transientCharacter = m_mLoadingCharacters.Get(playerId);
		if (!transientCharacter || transientCharacter.IsDeleted()) return;

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (pc && pc.GetControlledEntity())
		{
			PrintFormat("[RL_SpawnLogic] CleanupTransientCharacter SKIP playerId=%1 already has controlled entity", playerId);
			m_mLoadingCharacters.Remove(playerId);
			return;
		}

		SaveCharacter(playerId, transientCharacter, true);
		m_mLoadingCharacters.Remove(playerId);
		RL_Utils.DeleteEntity(transientCharacter, 1, "CleanupTransientCharacter");
	}
	protected void SaveCharacter(int playerId, IEntity character, bool isTransient)
	{
		EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
		if (!persistence)
		{
			Print("[RL_SpawnLogic] SaveCharacter no EPF_PersistenceComponent");
			return;
		}
		persistence.PauseTracking();

		if (!isTransient)
		{
			PrintFormat("[RL_SPAWN_DEBUG] PRE persistence.Save playerId=%1", playerId);
			persistence.Save(); // Transient chars should not have changes, since no handover
			PrintFormat("[RL_SPAWN_DEBUG] POST persistence.Save playerId=%1", playerId);
		}
	}
	override protected void ExcuteInitialLoadOrSpawn_S(int playerId)
	{
		int loadingCharCount = 0;
		if(m_mLoadingCharacters) loadingCharCount = Math.Max(1, m_mLoadingCharacters.Count());
		int maxDelay = Math.Min(3000, 1000*loadingCharCount);
		int randomDelay = Math.RandomInt(1, maxDelay);
		PrintFormat("[RL_SpawnLogic] ExcuteInitialLoadOrSpawn_S, delay=%1", randomDelay);
		GetGame().GetCallqueue().CallLater(RequestPlayerData_S, randomDelay, false, playerId);

		//PrintFormat("%1::ExcuteInitialLoadOrSpawn_S(playerId: %2)", Type().ToString(), playerId);
	}
	override protected void RequestPlayerData_S(int playerId)
	{
		PrintFormat("[RL_SpawnLogic] RequestPlayerData_S, playerId=%1", playerId);

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if(!playerManager)
		{
			PrintFormat("[RL_SpawnLogic] RequestPlayerData_S - return no playerManager for playerId=%1", playerId);
			return;
		}

		const PlayerController playerController = playerManager.GetPlayerController(playerId);
		if(!playerController)
		{
			PrintFormat("[RL_SpawnLogic] OnPlayerDisconnected_S - return no playerController for playerId=%1", playerId);
			return;
		}

		#ifdef WORKBENCH
		IEntity controlledEntity = playerController.GetControlledEntity();
		if (controlledEntity)
		{
			s_vPlayFromCameraPos = controlledEntity.GetOrigin();
			s_vPlayFromCameraYpr = controlledEntity.GetYawPitchRoll();
		}
		#endif
		//OnPlayerDataLoaded_S(EPersistenceStatusCode.UNAVAILABLE, null, true, new Tuple1<PlayerController>(playerController));
		//DoInitialSpawn_S(playerId);

		Tuple2<int, string> uidContext(playerId, EPF_Utils.GetPlayerUID(playerId));

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (persistenceManager && persistenceManager.GetState() < EPF_EPersistenceManagerState.ACTIVE)
		{
			// Wait with character load until the persistence system is fully loaded
			EDF_ScriptInvokerCallback callback(this, "HandlePlayerLoad", uidContext);
			persistenceManager.GetOnActiveEvent().Insert(callback.Invoke);
			return;
		}

		HandlePlayerLoad(uidContext);
	}

	override protected void OnPlayerDataLoaded_S(EPersistenceStatusCode statusCode, Managed result, bool isLast, Managed context)
	{
		//notused

	}
	override protected void DoSpawn_S(int playerId)
	{
		//notused
	}
	override void OnPlayerAuditSuccess_S(int playerId)
	{
		PrintFormat("[RL_SpawnLogic] OnPlayerAuditSuccess_S playerId=%1", playerId);
		super.OnPlayerAuditSuccess_S(playerId);

		ExcuteInitialLoadOrSpawn_S(playerId);

		RL_RespawnComponent respawnComp = RL_RespawnComponent.Cast(SCR_RespawnComponent.SGetPlayerRespawnComponent(playerId));
		if (respawnComp)
			respawnComp.SendTimeSync();

		/*if(!m_missionHeader)
			m_missionHeader = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());

		if (RplSession.Mode() != RplMode.Dedicated || !IsDediwatedSewver())
		{
			Print("--------- Workbench bypass");
			WaitForUid(playerId);
		}
		else
		{
			super.OnPlayerAuditSuccess_S(playerId);
			ExcuteInitialLoadOrSpawn_S(playerId);
		}*/
	}

	void OnAccountSelected(int playerId, RL_CharacterAccount character)
	{
		Print("[RL_SpawnLogic] OnAccountSelected");
		if(!m_selectedCharacters || !m_selectedCharactersUsedTracker || !character)
		{
			Print("OnAccountSelected nulls");
			return;
		}
		m_selectedCharacters.Set(playerId, character);
		m_selectedCharactersUsedTracker.Set(playerId, false);

		string characterId = character.GetCharacterId();

		// Check if we have prefetched data from RL_RespawnComponent
		RL_RespawnComponent respawnComponent = RL_RespawnComponent.Cast(SCR_RespawnComponent.SGetPlayerRespawnComponent(playerId));
		EPF_CharacterSaveData prefetchedData = null;
		if (respawnComponent)
			prefetchedData = respawnComponent.GetPrefetchedCharacterData(characterId);

		if (prefetchedData)
		{
			// Use prefetched data - skip the async load
			PrintFormat("[RL_SpawnLogic] OnAccountSelected: Using prefetched data for characterId=%1", characterId);
			LoadCharacter(playerId, characterId, prefetchedData);
		}
		else
		{
			// Fall back to normal async load
			PrintFormat("[RL_SpawnLogic] OnAccountSelected: No prefetched data, loading async for characterId=%1", characterId);
			Tuple2<int, string> context(playerId, characterId);
			EDF_DbFindCallbackSingle<EPF_CharacterSaveData> characterDataCallback(this, "OnCharacterDataLoaded", context);
			EPF_PersistenceEntityHelper<EPF_CharacterSaveData>.GetRepository().FindAsync(characterId, characterDataCallback);
		}
	}

	RL_CharacterAccount GetSelectedAccount(int playerId)
	{
		if(!m_selectedCharacters) return null;
		return m_selectedCharacters.Get(playerId);
	}
	protected void HandoverToPlayer(int playerId, IEntity character)
	{
		PrintFormat("[RL_SpawnLogic] HandoverToPlayer playerId=%1", playerId);
		if (!character || character.IsDeleted()) return;
		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
		{
			PrintFormat("[RL_SpawnLogic] No PlayerManager, cannot handover playerId=%1", playerId);
			if(character) SCR_EntityHelper.DeleteEntityAndChildren(character);
			return;
		}
		SCR_PlayerController playerController = SCR_PlayerController.Cast(playerManager.GetPlayerController(playerId));
		if(!persistenceManager || !playerController || !playerController.m_OnControlledEntityChanged)
		{
			EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
			if (persistence) persistence.PauseTracking();
			PrintFormat("[RL_SpawnLogic] No player controller or m_OnControlledEntityChanged, kicking playerId=%1", playerId);
			playerManager.KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			if(character) SCR_EntityHelper.DeleteEntityAndChildren(character);
			return;
		}

		EDF_ScriptInvokerCallback2<IEntity, IEntity> callback(this, "OnHandoverComplete", new Tuple1<int>(playerId));
		playerController.m_OnControlledEntityChanged.Insert(callback.Invoke);

		PrintFormat("[RL_SPAWN_DEBUG] PRE SetInitialMainEntity playerId=%1 entity=%2", playerId, character);
		playerController.SetInitialMainEntity(character);
		PrintFormat("[RL_SPAWN_DEBUG] POST SetInitialMainEntity playerId=%1", playerId);

		const SCR_BaseGameMode gamemode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gamemode)
		{
			PrintFormat("[RL_SpawnLogic] HandoverToPlayer no gamemode, playerId=%1", playerId);
			return;
		}
		gamemode.OnPlayerEntityChanged_S(playerId, null, character);

		SCR_RespawnComponent respawn = SCR_RespawnComponent.Cast(playerController.GetRespawnComponent());
		if (!respawn)
		{
			PrintFormat("[RL_SpawnLogic] HandoverToPlayer no respawn component, playerId=%1", playerId);
			return;
		}
		respawn.NotifySpawn(character);
	}
	void OnHandoverComplete(IEntity from, IEntity to, Managed context)
	{
		Tuple1<int> typedContext = Tuple1<int>.Cast(context);
		if(!typedContext) return;
		//PrintFormat("[RL_SpawnLogic] OnHandoverComplete, playerId=%1", typedContext.param1);
		if(m_mLoadingCharacters) m_mLoadingCharacters.Remove(typedContext.param1);

		RL_RespawnComponent respawnComponent = RL_RespawnComponent.Cast(SCR_RespawnComponent.SGetPlayerRespawnComponent(typedContext.param1));

		if (!respawnComponent || !m_selectedCharacters || !m_selectedCharactersUsedTracker )
		{
			Print("[RL_SpawnLogic] OnHandoverComplete nulls", LogLevel.ERROR);
			return;
		}

		RL_CharacterAccount selectedCharacter = m_selectedCharacters.Get(typedContext.param1);
		if (!selectedCharacter)
		{
			PrintFormat("[RL_SpawnLogic] OnHandoverComplete: selectedCharacter is null, playerId=%1", typedContext.param1);
			//NotifyReadyForSpawn should handle the null
		}
		bool usedTracker = m_selectedCharactersUsedTracker.Get(typedContext.param1);
		respawnComponent.NotifyReadyForSpawn(to, selectedCharacter, usedTracker);
		m_selectedCharactersUsedTracker.Set(typedContext.param1, true);
	}

	void HandlePlayerLoad(Managed context)
	{
		if(!context) return;
		Tuple2<int, string> characterContext = Tuple2<int, string>.Cast(context);
		if(!characterContext) return;
		PrintFormat("[RL_SpawnLogic] HandlePlayerLoad 2, playerId=%1", characterContext.param1);
		SCR_RespawnComponent baseRespawnComp = SCR_RespawnComponent.SGetPlayerRespawnComponent(characterContext.param1);
		if(!baseRespawnComp)
		{
			PrintFormat("[RL_SpawnLogic] HandlePlayerLoad No baseRespawnComp, playerId=%1", characterContext.param1);
			return;
		}
		RL_RespawnComponent respawnComponent = RL_RespawnComponent.Cast(baseRespawnComp);
		if (!respawnComponent) return;

		m_selectedCharacters.Set(characterContext.param1, null);
		respawnComponent.NotifySelectCharacter();

	}
	void OnCharacterDataLoaded(EDF_EDbOperationStatusCode statusCode, EPF_CharacterSaveData characterData, Managed context)
	{
		Tuple2<int, string> characterContext = Tuple2<int, string>.Cast(context);
		if(!characterContext) return;
		PrintFormat("[RL_SpawnLogic] OnCharacterDataLoaded, playerId=%1, persistenceId=%2", characterContext.param1, characterContext.param2);
		if (characterData)
		{
			LoadCharacter(characterContext.param1, characterContext.param2, characterData);
		}
		else
		{
			CreateCharacter(characterContext.param1, characterContext.param2);
		}
	}
	protected void LoadCharacter(int playerId, string characterPersistenceId, EPF_CharacterSaveData saveData)
	{
		if(!saveData || !saveData.m_iLastSaved) return;

		if(m_serverStartTime == 0)
			m_serverStartTime = System.GetUnixTime();


		int currentTime = System.GetUnixTime();
		int diff = currentTime - saveData.m_iLastSaved;
		bool lastSavedGreatedThan20 = (diff/ 60) > 20;

		bool crashLessThan20MinutesAgo = (NoRespawnOnRestart() && !lastSavedGreatedThan20);
		/*
		if(crashLessThan20MinutesAgo)
			PrintFormat("[RL_SpawnLogic] Crash, playerId=%1", playerId);
		else
			PrintFormat("[RL_SpawnLogic] No Crash, playerId=%1", playerId);
		*/
		bool isThisCodeFucked = false;
		if(!saveData.m_pTransformation)
		{
			Print("Uh oh this code is fucked");
			isThisCodeFucked = true;
		}
		if (isThisCodeFucked || (m_serverStartTime > saveData.m_iLastSaved && (!crashLessThan20MinutesAgo || saveData.m_iLastSaved == 1)))
		{
			PrintFormat("[RL_SpawnLogic] LoadCharacter Respawning after restart, playerId=%1, PersistenceId %2", playerId, characterPersistenceId);
			vector position, yawPitchRoll;
			GetCreationPosition(playerId, characterPersistenceId, position, yawPitchRoll);
			if(!saveData.m_pTransformation)
			{
				saveData.m_pTransformation = new EPF_PersistentTransformation();
				if(!saveData.m_pTransformation.m_vOrigin)
				{
					Print("NO m_pTransformation.m_vOrigin");
				}
			}
			saveData.m_pTransformation.m_vOrigin = position;
			saveData.m_pTransformation.m_vAngles = yawPitchRoll;
		} else {
			PrintFormat("[RL_SpawnLogic] LoadCharacter No respawn after restart, playerId=%1", playerId);
		}

		if(!saveData.m_pTransformation.m_vOrigin)
		{
			Print("Uh oh shit really cooked");
			return;
		}
		vector position = saveData.m_pTransformation.m_vOrigin;
		if(!SCR_WorldTools.FindEmptyTerrainPosition(position, position, 5))
		{
			PrintFormat("[RL_SpawnLogic] Found no free spawn position, playerId=%1", playerId);
			//YOLO
		}
		if(position)
			saveData.m_pTransformation.m_vOrigin = position + "0 0.1 0";

		PrintFormat("[RL_SPAWN_DEBUG] PRE saveData.Spawn playerId=%1 pos=%2", playerId, position);
		IEntity character = saveData.Spawn();
		PrintFormat("[RL_SPAWN_DEBUG] POST saveData.Spawn playerId=%1 entity=%2", playerId, character);
		if (!character || character.IsDeleted()) return;
		EPF_PersistenceComponent persistenceComponent = EPF_Component<EPF_PersistenceComponent>.Find(character);
		if (!persistenceComponent) return;

		if (m_mLoadingCharacters) m_mLoadingCharacters.Set(playerId, character);

		if (EPF_DeferredApplyResult.IsPending(saveData))
		{
			Tuple3<int, EPF_CharacterSaveData, EPF_PersistenceComponent> context(playerId, saveData, persistenceComponent);
			EDF_ScriptInvokerCallback callback(this, "OnCharacterLoadCompleteCallback", context);
			persistenceComponent.GetOnAfterLoadEvent().Insert(callback.Invoke);

			// TODO: Remove hard loading time limit when we know all spawn block bugs are fixed.
			GetGame().GetCallqueue().CallLater(OnCharacterLoadCompleteForced, 10000, false, playerId, saveData, persistenceComponent);
		}
		else
		{
			OnCharacterLoadComplete(playerId, saveData, persistenceComponent);
		}
	}
	protected void OnCharacterLoadCompleteForced(int playerId, EPF_EntitySaveData saveData, EPF_PersistenceComponent persistenceComponent)
	{
		//PrintFormat("[RL_SpawnLogic] OnCharacterLoadCompleteForced, playerId=%1", playerId);
		OnCharacterLoadComplete(playerId, saveData, persistenceComponent);

	}
	protected void OnCharacterLoadComplete(int playerId, EPF_EntitySaveData saveData, EPF_PersistenceComponent persistenceComponent)
	{
		//PrintFormat("[RL_SpawnLogic] OnCharacterLoadComplete, playerId=%1", playerId);

		if (!persistenceComponent || !saveData)
			return;

		// We only want to know this once
		persistenceComponent.GetOnAfterLoadEvent().Remove(OnCharacterLoadComplete);

		IEntity playerEntity = persistenceComponent.GetOwner();
		if (GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId) == playerEntity)
			return; // Player was force taken over after the time limit

		SCR_CharacterInventoryStorageComponent inventoryStorage = EPF_Component<SCR_CharacterInventoryStorageComponent>.Find(playerEntity);
		if (inventoryStorage)
		{
			EPF_CharacterInventoryStorageComponentSaveData charInventorySaveData = EPF_ComponentSaveDataGetter<EPF_CharacterInventoryStorageComponentSaveData>.GetFirst(saveData);
			if (charInventorySaveData && charInventorySaveData.m_aQuickSlotEntities)
			{
				array<RplId> quickBarRplIds();
				// Init with invalid ids
				int nQuickslots = inventoryStorage.GetQuickSlotItems().Count();
				quickBarRplIds.Reserve(nQuickslots);
				for (int i = 0; i < nQuickslots; i++)
				{
					quickBarRplIds.Insert(RplId.Invalid());
				}

				EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
				foreach (EPF_PersistentQuickSlotItem quickSlot : charInventorySaveData.m_aQuickSlotEntities)
				{
					IEntity slotEntity = persistenceManager.FindEntityByPersistentId(quickSlot.m_sEntityId);
					if (slotEntity && quickSlot.m_iIndex < quickBarRplIds.Count())
					{
						quickBarRplIds.Set(quickSlot.m_iIndex, EPF_NetworkUtils.GetRplId(slotEntity));
					}
				}

				// Apply quick item slots serverside to avoid initial sync back from client with same data
				inventoryStorage.EPF_Rpc_UpdateQuickSlotItems(quickBarRplIds);

				// Send quickbar to client on next frame when ownership was handed over
				GetGame().GetCallqueue().Call(inventoryStorage.EPF_SetQuickBarItems, quickBarRplIds);
			}
		}

		HandoverToPlayer(playerId, playerEntity);
	}
	protected void GetCreationPosition(int playerId, string characterPersistenceId, out vector position, out vector yawPitchRoll)
	{
		// Set spawn to debug, HandoverToPlayer will trigger spawn menu
		EPF_SpawnPoint spawnPoint = RL_SpawnPoint.GetDebugSpawnPoint();
		if (!spawnPoint)
		{
			PrintFormat("[RL_SpawnLogic] Could not spawn character, no debug spawn point on the map, playerId=%1", playerId);
			return;
		}

		spawnPoint.GetPosYPR(position, yawPitchRoll);
	}

	protected ResourceName GetCreationPrefab(int playerId, string characterPersistenceId)
	{
		if (!m_selectedCharacters.Contains(playerId) || !m_selectedCharacters.Get(playerId))
			return "{CE23D4366B47E9B9}Prefabs/Characters/Presets/White_Male_01.et";

		string prefab = m_selectedCharacters.Get(playerId).GetPrefab();
		if (prefab.IsEmpty() || !RL_RespawnComponent.ALLOWED_CHARACTER_PREFABS.Contains(prefab))
		{
			return "{CE23D4366B47E9B9}Prefabs/Characters/Presets/White_Male_01.et";
		}

		return prefab;
	}

	protected void OnCharacterCreated(int playerId, string characterPersistenceId, IEntity character)
	{
		//PrintFormat("[RL_SpawnLogic] Respawn OnCharacterCreated, playerId=%1", playerId);
		InventoryStorageManagerComponent storageManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if(!storageManager || !m_aDefaultCharacterItems) return;
		foreach (EL_DefaultLoadoutItem loadoutItem : m_aDefaultCharacterItems)
		{
			//Print("[RL_SpawnLogic] RpcAsk_RequestSpawnPoints foreach");
			if(!loadoutItem) continue;
			if (loadoutItem.m_ePurpose != EStoragePurpose.PURPOSE_LOADOUT_PROXY)
			{
				PrintFormat("Failed to add default character item, wrong EStoragePurpose, playerId=%1 prefab=%1", playerId, loadoutItem.m_rPrefab);
				continue;
			}

			IEntity slotEntity = SpawnDefaultCharacterItem(storageManager, loadoutItem);
			if (!slotEntity) continue;

			if (!storageManager.TryInsertItem(slotEntity, loadoutItem.m_ePurpose))
			{
				PrintFormat("[RL_SpawnLogic] OnCharacterCreated failed to insert default item, playerId=%1");
				SCR_EntityHelper.DeleteEntityAndChildren(slotEntity);
			}
		}
	}

	// Apply default loadout to character
	protected IEntity SpawnDefaultCharacterItem(InventoryStorageManagerComponent storageManager, EL_DefaultLoadoutItem loadoutItem)
	{
		if(!loadoutItem || !storageManager) return null;

		IEntity eOwner = storageManager.GetOwner();
		if(!eOwner || eOwner.IsDeleted()) return null;

		EntitySpawnParams spawnParams();
		//Print("[RL_RespawnSystemComponent] SpawnDefaultCharacterItem GetOrigin");
		spawnParams.Transform[3] = eOwner.GetOrigin();
		IEntity slotEntity = RL_Utils.SpawnEntityPrefab(loadoutItem.m_rPrefab, false, spawnParams);
		if (!slotEntity) return null;

		if (loadoutItem.m_aComponentDefaults)
		{
			foreach (EL_DefaultLoadoutItemComponent componentDefault : loadoutItem.m_aComponentDefaults)
			{
				if(!componentDefault) continue;
				componentDefault.ApplyTo(slotEntity);
			}
		}

		if (loadoutItem.m_aStoredItems)
		{
			array<Managed> outComponents();
			slotEntity.FindComponents(BaseInventoryStorageComponent, outComponents);

			foreach (EL_DefaultLoadoutItem storedItem : loadoutItem.m_aStoredItems)
			{
				if(!storedItem) continue;
				for (int i = 0; i < storedItem.m_iAmount; i++)
				{
					IEntity spawnedItem = SpawnDefaultCharacterItem(storageManager, storedItem);
					if(!spawnedItem) continue;

					foreach (Managed componentRef : outComponents)
					{
						BaseInventoryStorageComponent storageComponent = BaseInventoryStorageComponent.Cast(componentRef);
						if (storageComponent && storageComponent.GetPurpose() & storedItem.m_ePurpose)
						{
							if (!storageManager.TryInsertItemInStorage(spawnedItem, storageComponent)) continue;

							InventoryItemComponent inventoryItemComponent = RL_Comp<InventoryItemComponent>.Find(spawnedItem);
							if (inventoryItemComponent && !inventoryItemComponent.GetParentSlot()) continue;

							break;
						}
					}
				}
			}
		}
		return slotEntity;
	}
	bool IsDediwatedSewver()
	{
		if(!m_missionHeader)
			m_missionHeader = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());

		if(!m_missionHeader) return false;

		return m_missionHeader.IsDediwatedSewver();
	}
	bool NoRespawnOnRestart()
	{
		if(!m_missionHeader)
			m_missionHeader = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());

		if(!m_missionHeader) return false;

		return m_missionHeader.NoRespawnOnRestart();
	}

	// Callback for reloading character account data
	void CallbackReloadAccount(bool success, string results, Managed context)
	{
		Tuple3<RplId, string, string> typedContext = Tuple3<RplId, string, string>.Cast(context);
		if (!typedContext)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: No context provided");
			return;
		}

		PrintFormat("[RL_SpawnLogic] CallbackReloadAccount success=%1, playerRplId=%2", success, typedContext.param1);

		if (!success)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount failed, kicking player");
			// Try to find player and kick them
			IEntity entity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
			if (entity)
			{
				int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromMainEntity(entity);
				if (playerId > 0)
					GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			}
			return;
		}

		// Find the player entity by RplId
		IEntity playerEntity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		if (!playerEntity || playerEntity.IsDeleted())
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not find entity by RplId");
			return;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if (!character)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Entity is not a character");
			return;
		}

		// Get the player ID from the entity
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromMainEntity(playerEntity);
		if (playerId <= 0)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not find playerId from entity");
			return;
		}

		// Get the player controller
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!pc)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not find PlayerController");
			return;
		}

		// Find the respawn component
		SCR_RespawnComponent respawnComp = GetPlayerRespawnComponent_S(playerId);
		if (!respawnComp)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not find RespawnComponent");
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}

		// Parse the character accounts
		array<ref RL_CharacterAccount> characterAccounts;
		JsonLoadContext loadContext = new JsonLoadContext();

		if (!loadContext || !loadContext.LoadFromString(results))
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Failed to parse JSON");
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}

		if (!loadContext.ReadValue("data", characterAccounts) || !characterAccounts || characterAccounts.Count() == 0)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: No character data");
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}

		// Find the matching character account
		RL_CharacterAccount selectedAccount;
		foreach (RL_CharacterAccount account : characterAccounts)
		{
			if (account && account.GetCharacterId() == typedContext.param3 && account.GetIdentityId() == typedContext.param2)
			{
				selectedAccount = account;
				break;
			}
		}

		if (!selectedAccount)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not find matching character account");
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}

		// Cast to RL_RespawnComponent to access NotifyReadyForSpawn
		RL_RespawnComponent rlRespawnComp = RL_RespawnComponent.Cast(respawnComp);
		if (!rlRespawnComp)
		{
			Print("[RL_SpawnLogic] CallbackReloadAccount: Could not cast to RL_RespawnComponent");
			GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.ERROR);
			return;
		}

		// Call NotifyReadyForSpawn with the refreshed account data
		rlRespawnComp.NotifyReadyForSpawn(character, selectedAccount, false);
	}

	// Request character reload - called from RespawnComponent
	void RequestCharacterReload(RplId playerRplId, string identityId, string characterId)
	{
		PrintFormat("[RL_SpawnLogic] RequestCharacterReload: playerRplId=%1, characterId=%2", playerRplId, characterId);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.LoadCharacterWithContext(this, "CallbackReloadAccount", identityId, characterId, playerRplId, identityId, characterId);
	}
	array<ref EL_DefaultLoadoutItem> GetDefaultCharacterItems() {return m_aDefaultCharacterItems; }

}
