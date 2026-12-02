sealed class RL_Utils {	
	protected static const int FULL_PLAYER_COUNT = 100;
	protected static const float MIN_EVENT_MULTIPLIER = 0.5;
	protected static int s_iServerTimeOffset = 0;

	sealed static float GetEventMultiplier() {
		PlayerManager pm = GetGame().GetPlayerManager();
		if(!pm) return MIN_EVENT_MULTIPLIER;
		int activePlayers = pm.GetPlayerCount();
		float multiplier = MIN_EVENT_MULTIPLIER + ((activePlayers * (1.0 - MIN_EVENT_MULTIPLIER)) / FULL_PLAYER_COUNT);
		multiplier = Math.Clamp(multiplier, MIN_EVENT_MULTIPLIER, 1.0);
		PrintFormat("[RL_Utils] GetEventMultiplier activePlayers=%1 multiplier=%2", activePlayers, multiplier);
		return multiplier;
	}

	static void SetServerTimeOffset(int offset) { s_iServerTimeOffset = offset; }

	static int GetSyncedUnixTime() { return System.GetUnixTime() + s_iServerTimeOffset; }

	static void RotateRelative(IEntity parent, IEntity object, int rotation) {
		vector parentAngles = parent.GetAngles(); // <0.000000,-47.339584,0.000000> ---- [1] = rotation -180 to +180
		parentAngles[1] = parentAngles[1] + rotation;
		object.SetAngles(parentAngles);
	}

	static RL_SpawnLogic GetSpawnLogic() {
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return null;

		SCR_RespawnSystemComponent respawnSystem = RL_Comp<SCR_RespawnSystemComponent>.Find(gameMode);
		if (!respawnSystem) return null;

		return RL_SpawnLogic.Cast(respawnSystem.GetSpawnLogic());
	}

	static bool IsDedicatedServer() { return Replication.IsServer() && RplSession.Mode() == RplMode.Dedicated; }

	static int GetPlayerId() {
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc) return -1;
		return pc.GetPlayerId();
	}

	static string FormatMoney(int value, bool includeSymbol = true) {
		string result = "";
		if (!value) {
			if (includeSymbol) return "$ 0";
			return "0";
		}

		bool isNegative = value < 0;
		if (isNegative) value = Math.AbsInt(value);

		string formatted = string.Format("%1", value);
		int len = formatted.Length();

		for (int i = 0; i < len; i++) {
			result = formatted.Get(len - i - 1) + result;
			if ((i + 1) % 3 == 0 && i + 1 < len) result = "," + result;
		}

		if (isNegative) {
			if (includeSymbol) return "$ -" + result;
			return "-" + result;
		}

		if (includeSymbol) return "$ " + result;
		return result;
	}

	static void TeleportPlayer(IEntity player, vector position, vector rotation = vector.Zero) {
		if(!player) return;
		vector emptyPosition;
		SCR_WorldTools.FindEmptyTerrainPosition(emptyPosition, position, 2);
		emptyPosition = emptyPosition + "0 0.1 0";
		player.SetOrigin(emptyPosition);
	}

	sealed static float GetDistance(IEntity thingOne, IEntity thingTwo) {
		if(!thingOne || !thingTwo) return -1;
		//if (Replication.IsServer()) Print("[RL_Utils] GetDistance GetOrigin");
		return (vector.Distance(thingOne.GetOrigin(), thingTwo.GetOrigin()));
	}

	sealed static bool WithinDistance(IEntity thingOne, IEntity thingTwo, float distance) {
		if(!thingOne || !thingTwo) return false;
		return (GetDistance(thingOne, thingTwo) < distance);
	}

	static bool CheckNearHospital(IEntity character) {
		BaseWorld world = GetGame().GetWorld();
		if (!world || !character || character.IsDeleted()) return false;

		// hospital markers, named entities in map. slow
		IEntity HospitalLocation1 = world.FindEntityByName("Hospital1");
		IEntity HospitalLocation2 = world.FindEntityByName("Hospital2");
		IEntity HospitalLocation3 = world.FindEntityByName("Hospital3");

		if (HospitalLocation1 && RL_Utils.WithinDistance(character, HospitalLocation1, 60)) return true;
		if (HospitalLocation2 && RL_Utils.WithinDistance(character, HospitalLocation2, 60)) return true;
		if (HospitalLocation3 && RL_Utils.WithinDistance(character, HospitalLocation3, 60)) return true;

		return false;
	}

	static bool UptimeGreaterThan(int minutes) {
		float uptimeMs = GetGame().GetWorld().GetWorldTime();
		return (uptimeMs / 60000) > minutes;
	}

	static ref array<IEntity> m_nearbyEntities = new array<IEntity>;
	static ref array<IEntity> m_nearbyEntities2 = new array<IEntity>;
	static string requiredComp = "";

	static array<IEntity> GetNearbyVehicles(vector center, float radius, string comp = "") {
		if(m_nearbyEntities) m_nearbyEntities.Clear();
		if(!m_nearbyEntities) m_nearbyEntities = new array<IEntity>;
		requiredComp = comp;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, InsertEntity, FilterVehicles);
		return m_nearbyEntities;
	}

	static array<IEntity> GetNearbyCharacters(vector center, float radius) {
		if(m_nearbyEntities2) m_nearbyEntities2.Clear();
		if(!m_nearbyEntities2) m_nearbyEntities2 = new array<IEntity>;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, InsertEntity2, FilterCharacters);
		return m_nearbyEntities2;
	}

	static bool InsertEntity(IEntity ent) {
		if (ent && m_nearbyEntities) {
			m_nearbyEntities.Insert(ent);
			return true;
		}
		return false;
	}

	static bool InsertEntity2(IEntity ent) {
		if (ent && m_nearbyEntities2) {
			m_nearbyEntities2.Insert(ent);
			return true;
		}
		return false;
	}

	static bool FilterVehicles(IEntity ent) { return (ent.IsInherited(Vehicle) && (requiredComp.IsEmpty() || ent.FindComponent(requiredComp.ToType()))); }

	static bool FilterCharacters(IEntity ent) { return (!!SCR_ChimeraCharacter.Cast(ent)); }

	static bool FilterCharactersNotInVehicle(IEntity ent) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(ent);
		if (!ent || !character || character.IsDeleted() || character.IsInVehicle() || Vehicle.Cast(ent.GetParent())) return false;

		return true;
	}

	static void Notify(string content, string title = "", int duration = 5, int type = 0, string imageOverride = "") {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		hud.AddNotification(content, title, duration, type, imageOverride);
	}

	//! Server only. Same per-character owner RPC fan-out as the server-wide restart notifications.
	static void BroadcastBreakingNews(string headline, string subline) {
		if (!Replication.IsServer()) return;

		int duration = RL_BreakingNewsBanner.DEFAULT_DURATION;
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.GetCharacterId() || character.GetCharacterId() == "-1") continue;
			character.ShowBreakingNews(headline, subline, duration);
		}
	}

	static void NotifyAllPolice(string message, string messageTitle, string category = "", vector location = "0 0 0", int callerCid = -1, string callerName = "", int autoResolveAfter = 900, int markerId = 0) {
		if (!Replication.IsServer()) return;

		string notifyMessage = message;
		if (!callerName.IsEmpty()) notifyMessage = string.Format("%1\nFrom: %2", message, callerName);

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.IsPolice()) continue;
			character.PlayCommonSoundOwner("SOUND_DISPATCHPTT");
			character.Notify(notifyMessage, messageTitle, 5, RL_NotificationType.PRIMARY);
		}

		if (!category.IsEmpty()) {
			RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
			dispatchHelper.CreateEmergency("police", category, callerCid, callerName, message, messageTitle, location, markerId, autoResolveAfter);
		}
	}

	static void NotifyAllPoliceWithPanicSound(string message, string messageTitle, string soundName, ResourceName requiredItem, string category = "", vector location = "0 0 0", int callerCid = -1, string callerName = "", int autoResolveAfter = 900, int markerId = 0) {
		if (!Replication.IsServer()) return;

		string notifyMessage = message;
		if (!callerName.IsEmpty()) notifyMessage = string.Format("%1\nFrom: %2", message, callerName);

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.IsPolice()) continue;

			if (!soundName.IsEmpty() && RL_InventoryUtils.GetAmount(character, requiredItem, true) > 0) character.PlayCommonSoundWorld(soundName);

			character.Notify(notifyMessage, messageTitle, 5, RL_NotificationType.PRIMARY);
		}

		if (!category.IsEmpty()) {
			RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
			dispatchHelper.CreateEmergency("police", category, callerCid, callerName, message, messageTitle, location, markerId, autoResolveAfter);
		}
	}

	static void NotifyAllCivs(string message, string messageTitle) {
		if (!Replication.IsServer()) return;

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			//Print("[RL_Utils] NotifyAllCivs foreach loop");
			if (!character || character.IsDeleted() || character.IsPolice() || character.IsMedic()) continue;
			character.Notify(message, messageTitle, 5, RL_NotificationType.PRIMARY);
		}
	}

	static void NotifyAllEMS(string message, string messageTitle, string category = "", vector location = "0 0 0", int callerCid = -1, string callerName = "", int autoResolveAfter = 900, int markerId = 0) {
		if (!Replication.IsServer()) return;

		string notifyMessage = message;
		if (!callerName.IsEmpty()) notifyMessage = string.Format("%1\nFrom: %2", message, callerName);

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.IsMedic()) continue;
			character.PlayCommonSoundOwner("SOUND_DISPATCHPTT");
			character.Notify(notifyMessage, messageTitle, 5, RL_NotificationType.PRIMARY);
		}

		if (!category.IsEmpty()) {
			RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
			dispatchHelper.CreateEmergency("ems", category, callerCid, callerName, message, messageTitle, location, markerId, autoResolveAfter);
		}
	}

	static void NotifyAllDPW(string message, string messageTitle, string category = "", vector location = "0 0 0", int callerCid = -1, string callerName = "", int autoResolveAfter = 900, int markerId = 0) {
		if (!Replication.IsServer()) return;

		string notifyMessage = message;
		if (!callerName.IsEmpty()) notifyMessage = string.Format("%1\nFrom: %2", message, callerName);

		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || !character.IsDpw()) continue;
			character.PlayCommonSoundOwner("SOUND_DISPATCHPTT");
			character.Notify(notifyMessage, messageTitle, 5, RL_NotificationType.PRIMARY);
		}

		if (!category.IsEmpty()) {
			RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
			dispatchHelper.CreateEmergency("dpw", category, callerCid, callerName, message, messageTitle, location, markerId, autoResolveAfter);
		}
	}

	static int GetDPWOnlineCount() {
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(!eventManager) return 0;
		return eventManager.GetDPWOnlineCount();
	}

	static int GetPoliceOnlineCount(EPoliceDept dept = 0) {
		if (dept == 0) {
			RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
			if(!eventManager) return 0;
			return eventManager.GetPoliceOnlineCount();
		}

		int count = 0;
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || !character.IsValidCharacter() || !character.IsPolice() || character.IsPoliceTraining()) continue;
			if (character.GetPoliceDept() == dept) count++;
		}
		return count;
	}

	static int GetPoliceTrainingCount() {
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(!eventManager) return 0;
		return eventManager.GetPoliceTrainingCount();
	}

	static int GetEMSOnlineCount() {
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(!eventManager) return 0;
		return eventManager.GetEMSOnlineCount();
	}

	sealed static SCR_ChimeraCharacter FindCharacterById(string characterId) {
		if (!characterId) return null;

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if(!persistenceManager) {
			Print("FindCharacterById could not find EPF_PersistenceManager", LogLevel.ERROR);
			return null;
		}
		IEntity entity = persistenceManager.FindEntityByPersistentId(characterId);
		if (!entity || entity.IsDeleted()) {
			Print(string.Format("Failed to find character ID %1 entity", characterId), LogLevel.ERROR);
			return null;
		}
		return SCR_ChimeraCharacter.Cast(entity);
	}

	static string GetPlayerName(int playerId) {
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(playerId);
		if (!playerEntity || playerEntity.IsDeleted()) return "";
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if(!character) return "";
		return character.GetCharacterName();
	}

	sealed static string GetCharacterIdByPlayerId(int playerId) {
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(playerId);
		if (!playerEntity || playerEntity.IsDeleted()) return "";
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if (!character) return "";

		return character.GetCharacterId();
	}

	sealed static SCR_ChimeraCharacter GetLocalCharacter() {
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc) return null;
		IEntity playerEntity = pc.GetControlledEntity();
		if (!playerEntity || playerEntity.IsDeleted()) return null;

		return SCR_ChimeraCharacter.Cast(playerEntity);
	}

	sealed static IEntity GetLocalCharacterEntity() {
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc) return null;
		IEntity playerEntity = pc.GetControlledEntity();
		if (!playerEntity || playerEntity.IsDeleted()) return null;

		return playerEntity;
	}

	static array<SCR_ChimeraCharacter> GetAllCharacters() {
		array<SCR_ChimeraCharacter> characters = {};
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if(!playerManager) return characters;
		array<int> playerIds = new array<int>();
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds) {
			IEntity playerEntity = playerManager.GetPlayerControlledEntity(playerId);
			if(!playerEntity) continue;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
			if(!character) continue;
			characters.Insert(character);
		}
		return characters;
	}

	static bool CanPerformAction(IEntity entity) {
		if (!entity) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character) return false;
		if (!character.IsValidCharacter()) return false;
		if (character.IsRestrained()) return false;
		if (!RL_MedicalUtils.IsAlive(character)) return false;
		SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (characterController && characterController.IsLoitering()) return false;

		return true;
	}

	static bool IsDevServer() { return false; }

	static string GetRandomName() {
		// change this in future
		array<string> firstNames = {
			"Benjamin", "Kinga", "Borat", "Kevin", "Ben", "Shadows", "Blake", "Spooz", "Nathan", "Tung Tung"
		};

		array<string> lastNames = {
			"Sahur", "Decker", "Murphy", "Fritz", "Holder", "Wall", "Watkins", "Paul", "Flynn", "Kane", "Phelps", "Pierce", "Davidson", "Donovan", "Kaufman", "Kent", "Kirk", "Kramer", "Massey", "Whitehead", "Eaton", "Knox", "Tyler", "Lane", "Bray", "Griffin", "Larson", "Morales", "Powers", "Hodges", "Hall"
		};

		string randomFirst = firstNames.GetRandomElement();
		string randomLast = lastNames.GetRandomElement();

		return string.Format("%1 %2", randomFirst, randomLast);
	}

	static string FormatTimeDisplay(float seconds) {
		int timeMinutes = Math.Floor(seconds / 60);
		int timeSecondsInt = Math.Floor(Math.Mod(seconds, 60));

		if (timeMinutes > 0)
			return string.Format("%1m %2s", timeMinutes, timeSecondsInt);
		else
			return string.Format("%1s", timeSecondsInt);
	}

	static bool EjectAllPlayers(IEntity vehicle) {
		if (!vehicle || vehicle.IsDeleted()) return false;
		SCR_BaseCompartmentManagerComponent m_CompartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(vehicle);
		if (!m_CompartmentManager) return false;

		bool ejected = false;
		array<BaseCompartmentSlot> compartments = {};
		m_CompartmentManager.GetCompartments(compartments);
		if(!compartments) return false;

		foreach (BaseCompartmentSlot compartment : compartments) {
			//Print("[RL_Utils] EjectAllPlayers foreach loop");
			if (compartment) {
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(compartment.GetOccupant());
				if (character && !character.IsDeleted()) {
					character.EjectFromVehicle();
					ejected = true;
				}
			}
		}

		return ejected;
	}

	static string ShortenIdentityId(string identityId) {
		string shortIdentityId = "ERROR";
		if(identityId && identityId.Length() > 3) {
			shortIdentityId = (identityId.Substring((identityId.Length() - 3), 3));
			shortIdentityId.ToUpper();
		}
		return shortIdentityId;
	}

	static string GetDiscordLinkCode(string identityId, string characterId) {
		Print("GetDiscordLinkCode");
		Print(identityId);
		Print(characterId);
		if (!identityId || !characterId || identityId.Length() < 4 || characterId.Length() < 2) return "ERROR 2A (PLEASE REJOIN AND TRY AGAIN)";

		int firstOffset = characterId.Get(0).ToInt();
		int secondOffset = characterId.Get(1).ToInt();

		if (firstOffset + 1 >= identityId.Length() || secondOffset + 1 >= identityId.Length()) return "ERROR 2B (PLEASE REJOIN AND TRY AGAIN)";

		string firstPart = identityId.Substring(firstOffset, 3);
		string secondPart = identityId.Substring(secondOffset, 2);

		string result = string.Format("%1%2%3", firstPart, characterId, secondPart);
		result.ToUpper();

		return result;
	}

	static string GenerateRandomUid() {
		int timestamp = System.GetUnixTime();
		int randomNum = Math.RandomInt(10000, 99999);
		return string.Format("%1_%2", timestamp, randomNum);
	}

	static bool IsArrayTheSame(array<string> array1, array<string> array2) {
		if (!array1 && !array2) return true;
		if (!array1 || !array2) return false;
		if (array1.Count() != array2.Count()) return false;

		for (int i = 0; i < array1.Count(); i++) {
			Print("[RL_Utils] CompareArray for");
			if (array1[i] != array2[i]) return false;
		}

		return true;
	}

	static string GenerateRandomID(int length = 8) {
		string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
		string result = "";

		for (int i = 0; i < length; i++) {
			int randomIndex = Math.RandomInt(0, chars.Length());
			result += chars.Get(randomIndex);
		}

		return result;
	}

	static void CloseMenu(MenuBase menu) {
		//if(Replication.IsServer()) Debug.DumpStack();
		Print("[CloseMenuDebug] RL_Utils CloseMenu");
		GetGame().GetMenuManager().CloseMenu(menu);
	}

	static string ArrayToString(array<string> arr) {
		if (!arr || arr.Count() == 0) return "[]";

		string result = "";
		for (int i = 0; i < arr.Count(); i++) {
			result += arr[i];
			if (i < arr.Count() - 1) {
				result += ",";
			}
		}
		return string.Format("[%1]",result);
	}

	static void LogPerformAction(string functionName, IEntity userEntity = null) {
		if(!RL_Utils.IsDedicatedServer()) return;
		if(userEntity) {
			PlayerManager playerManager = GetGame().GetPlayerManager();
			if(playerManager) {
				int playerId = playerManager.GetPlayerIdFromControlledEntity(userEntity);
				LogPerformAction(functionName, playerId);
			}
		}
	}

	static void LogPerformAction(string functionName, int playerId) {
		string playerUid = "NONE";
		if(playerId > 0) playerUid = EPF_Utils.GetPlayerUID(playerId);
		Print("[PreformActionDebug] action=" + functionName + ", uid=" + playerUid);
	}

	static void LogRpcAsk(string functionName, IEntity userEntity = null) {
		//Print("[RpcDebug] functionName0=" + functionName);
		if(userEntity && !userEntity.IsDeleted()) {
			PlayerManager playerManager = GetGame().GetPlayerManager();
			if(playerManager) {
				int playerId = playerManager.GetPlayerIdFromControlledEntity(userEntity);
				LogRpcAsk(functionName, playerId);
			}
		}
	}

	static void LogRpcAsk(string functionName, int playerId) {
		//Print("[RpcDebug] functionName1=" + functionName + " playerId=" + playerId);
		string playerUid = "NONE";
		if(playerId && playerId > 0) playerUid = EPF_Utils.GetPlayerUID(playerId);
		Print("[RpcDebug] functionName=" + functionName + ", uid=" + playerUid);
	}

	static string GetCharacterLocationString(string characterId) {
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if(!character || character.IsDeleted()) return "";
		//Print("[RL_Utils] GetCharacterLocationString GetOrigin");
		return character.GetOrigin().ToString();
	}

	static void GetBoundingBox(IEntity owner, PointInfo corner1, PointInfo corner2, out vector mins, out vector maxs) {
		if (!corner1 || !corner2 || !owner) {
			mins = vector.Zero;
			maxs = vector.Zero;
			return;
		}

		vector mat[4];
		corner1.GetModelTransform(mat);
		vector c1 = mat[3];

		corner2.GetModelTransform(mat);
		vector c2 = mat[3];

		vector localMins = Vector(Math.Min(c1[0], c2[0]), Math.Min(c1[1], c2[1]), Math.Min(c1[2], c2[2]));
		vector localMaxs = Vector(Math.Max(c1[0], c2[0]), Math.Max(c1[1], c2[1]), Math.Max(c1[2], c2[2]));

		vector corners[8];
		corners[0] = owner.CoordToParent(Vector(localMins[0], localMins[1], localMins[2]));
		corners[1] = owner.CoordToParent(Vector(localMaxs[0], localMins[1], localMins[2]));
		corners[2] = owner.CoordToParent(Vector(localMins[0], localMaxs[1], localMins[2]));
		corners[3] = owner.CoordToParent(Vector(localMaxs[0], localMaxs[1], localMins[2]));
		corners[4] = owner.CoordToParent(Vector(localMins[0], localMins[1], localMaxs[2]));
		corners[5] = owner.CoordToParent(Vector(localMaxs[0], localMins[1], localMaxs[2]));
		corners[6] = owner.CoordToParent(Vector(localMins[0], localMaxs[1], localMaxs[2]));
		corners[7] = owner.CoordToParent(Vector(localMaxs[0], localMaxs[1], localMaxs[2]));

		mins = corners[0];
		maxs = corners[0];
		for (int i = 1; i < 8; i++) {
			mins[0] = Math.Min(mins[0], corners[i][0]);
			mins[1] = Math.Min(mins[1], corners[i][1]);
			mins[2] = Math.Min(mins[2], corners[i][2]);
			maxs[0] = Math.Max(maxs[0], corners[i][0]);
			maxs[1] = Math.Max(maxs[1], corners[i][1]);
			maxs[2] = Math.Max(maxs[2], corners[i][2]);
		}
	}

	static bool IsPositionInBounds(vector pos, vector mins, vector maxs) {
		return (pos[0] >= mins[0] && pos[0] <= maxs[0] &&
				pos[1] >= mins[1] && pos[1] <= maxs[1] &&
				pos[2] >= mins[2] && pos[2] <= maxs[2]);
	}

	sealed static IEntity SpawnEntity(typename typeName, EntitySpawnParams params = null) {
		vector origin = vector.Zero;
		if (params) origin = params.Transform[3];

		if (!typeName) {
			Print("[SpawnDebug] ERROR INVALID typeName=" + typeName + ", origin=" + origin);
			Debug.DumpStack();
			return null;
		}

		Print("[SpawnDebug] typeName=" + typeName + ", origin=" + origin);
		return GetGame().SpawnEntity(typeName, GetGame().GetWorld(), params);
	}

	sealed static IEntity SpawnEntityPrefab(Resource prefabResource, EntitySpawnParams spawnParams = null, string prefabResourceName = string.Empty) {
		vector origin = vector.Zero;
		if (spawnParams) origin = spawnParams.Transform[3];

		if (!prefabResource) {
			Print("[SpawnDebug] ERROR INVALID prefab=null, origin=" + origin);
			Debug.DumpStack();
			return null;
		}

		if (!prefabResource.IsValid()) {
			Print("[SpawnDebug] ERROR INVALID prefabName=" + prefabResourceName + ", origin=" + origin + ", resource=" + prefabResource);
			Debug.DumpStack();
			return null;
		}

		Print("[SpawnDebug] prefab=" + prefabResource.GetResource().GetResourceName() + ", origin=" + origin);
		return GetGame().SpawnEntityPrefab(prefabResource, GetGame().GetWorld(), spawnParams);
	}

	sealed static IEntity SpawnEntityPrefabLocal(Resource prefabResource, EntitySpawnParams spawnParams = null) {
		vector origin = vector.Zero;
		if (spawnParams) origin = spawnParams.Transform[3];

		if (!prefabResource || !prefabResource.IsValid()) {
			PrintFormat("[SpawnDebugLocal] ERROR INVALID prefab=%1, origin=%2 ", prefabResource, origin);
			Debug.DumpStack();
			return null;
		}

		PrintFormat("[SpawnDebugLocal] prefab=%1, origin=%2 ", prefabResource.GetResource().GetResourceName(), origin);
		return GetGame().SpawnEntityPrefabLocal(prefabResource, GetGame().GetWorld(), spawnParams);
	}

	sealed static IEntity SpawnEntityPrefab(ResourceName prefab, EntitySpawnParams spawnParams = null) { return SpawnEntityPrefab(Resource.Load(prefab), spawnParams, prefab); }

	sealed static IEntity SpawnEntityPrefabLocal(ResourceName prefab, EntitySpawnParams spawnParams = null) { return SpawnEntityPrefabLocal(Resource.Load(prefab), spawnParams); }

	sealed static IEntity SpawnEntityPrefab(ResourceName prefab, bool randomizeEditableVariant, EntitySpawnParams spawnParams = null) {
		Resource prefabResource = Resource.Load(prefab);
		if (!prefabResource || !prefabResource.IsValid()) {
			vector origin = vector.Zero;
			if (spawnParams) origin = spawnParams.Transform[3];
			Print("[SpawnDebugEx] ERROR INVALID prefab=" + prefab + ", origin=" + origin);
			return null;
		}

		Print("[SpawnDebugEx] prefab=" + prefab);
		if (!randomizeEditableVariant) return SpawnEntityPrefab(prefabResource, spawnParams);

		return SpawnEntityPrefab(Resource.Load(SCR_EditableEntityComponentClass.GetRandomVariant(prefab)), spawnParams);
	}

	sealed static IEntity SpawnEntityPrefab(ResourceName prefab, vector origin, vector rotation = "0 0 0", bool local = false) {
		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.AnglesToMatrix(rotation, spawnParams.Transform);
		spawnParams.Transform[3] = origin;

		if (local) return SpawnEntityPrefabLocal(prefab, spawnParams);

		return SpawnEntityPrefab(prefab, spawnParams);
	}

	static void DeleteEntity(IEntity entity, int delayMs = 0, string reason = string.Empty) {
		if (!entity || entity.IsDeleted()) return;

		string name = string.Empty;
		EntityPrefabData prefabData = entity.GetPrefabData();
		if (prefabData) name = prefabData.GetPrefabName();

		if (entity) {
			vector entOrigin = entity.GetOrigin();
			Print("[RL_DeleteDebug] entity=" + name + " origin=" + entOrigin + " delay=" + delayMs + " reason=" + reason);
		}

		if (delayMs <= 0)
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
		else
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, delayMs, false, entity);
	}

	static void DeleteRplEntity(IEntity entity, int delayMs = 0, string reason = string.Empty) {
		if (!entity) return;

		string name = string.Empty;
		EntityPrefabData prefabData = entity.GetPrefabData();
		if (prefabData) name = prefabData.GetPrefabName();
		vector origin = entity.GetOrigin();

		if (entity.IsDeleted()) {
			PrintFormat("[RL_DeleteDebug] SKIP already deleted rpl entity=%1 reason=%2", name, reason);
			return;
		}

		EPF_PersistenceManager mgr = EPF_PersistenceManager.GetInstance();
		if (mgr && mgr.IsAutoSaveInProgress() && delayMs < 100) {
			GetGame().GetCallqueue().CallLater(DeleteRplEntity, 500, false, entity, -1, reason);
			return;
		}

		PrintFormat("[RL_DeleteDebug] rpl entity=%1 origin=%2 delay=%3 reason=%4", name, origin, delayMs, reason);

		if (delayMs < 0) {
			RplComponent.DeleteRplEntity(entity, false);
		} else {
			GetGame().GetCallqueue().CallLater(RplComponent.DeleteRplEntity, delayMs, false, entity, false);
		}
	}

	static SCR_AudioSource PlaySound(string soundEventName, vector position, IEntity parent = null) {
		PrintFormat("PlayerSounds %1, %2, %3", soundEventName, position, parent);
		if (soundEventName == "") return null;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";
		soundConfig.m_sSoundEventName = soundEventName;
		soundConfig.m_eFlags = SCR_Enum.RemoveFlag(soundConfig.m_eFlags, EAudioSourceConfigurationFlag.Static);
		return PlaySoundConfig(soundConfig, position, parent);
	}

	static SCR_AudioSource PlaySoundConfig(SCR_AudioSourceConfiguration soundConfig, vector position, IEntity parent = null) {
		if (!soundConfig || !soundConfig.IsValid()) return null;

		PrintFormat("PlaySoundConfig %1, %2, %3", soundConfig.m_sSoundEventName, position, parent);

		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!soundManagerEntity) return null;

		SCR_AudioSource audioSource = soundManagerEntity.CreateAudioSource(parent, soundConfig, position);
		if (!audioSource) return null;

		soundManagerEntity.PlayAudioSource(audioSource);
		return audioSource;
	}
}
