enum RL_EHauntedAttemptState
{
	RINGING,	// knock/voice playing at the door, outcome pending
	ENTERING,	// teleporting into the maze
	IN_MAZE,	// deadline running
	LEAVING		// teleporting out (escape, give-up or timeout)
}

enum RL_EHauntedOutcome
{
	KILL,
	KNOCKOUT,
	MAZE
}

enum RL_EHauntedTeleport
{
	ENTRY,
	ESCAPE,
	RETURN
}

//! One player's run. ID-only: never holds the character or any entity.
class RL_HauntedAttempt : Managed
{
	int m_iAttemptId;
	string m_sIdentityId;
	string m_sCharacterId;
	int m_iPlayerId;
	int m_iLifetimeId;
	ResourceName m_sConfig;
	RL_EHauntedAttemptState m_eState;
	RL_EHauntedOutcome m_eOutcome;
	RplId m_DoorbellId;
	vector m_vKnockPosition;	// where the player stood when they knocked; timeouts/give-ups return here
	int m_iDeadline;	// System.GetUnixTime() seconds; valid while IN_MAZE
	RL_EHauntedTeleport m_eTeleport;
	vector m_vTeleportTarget;
	int m_iTeleportTries;
}

//! Server-side owner of the haunted house event. Persistent singleton so delayed work never
//! runs on a character that may have been deleted (see async-lifetime rule): every callback
//! carries (identityId, attemptId), resolves the live character by CharID and re-checks it.
//! Session only: a restart clears the active runs and both once-per-restart lists.
class RL_HauntedHouseHelper : Managed
{
	protected static ref RL_HauntedHouseHelper s_Instance;

	protected ref map<string, ref RL_HauntedAttempt> m_mActive = new map<string, ref RL_HauntedAttempt>();
	protected ref set<string> m_UsedIdentities = new set<string>();
	// Accounts that escaped this session. One entry per account at most; a restart clears it.
	protected ref set<string> m_EscapedIdentities = new set<string>();
	// Last knock spot per account this session, so a maze door can still send someone home after their run closed.
	protected ref map<string, vector> m_mLastKnockPosition = new map<string, vector>();
	protected ref map<ResourceName, ref RL_HauntedHouseConfig> m_mConfigs = new map<ResourceName, ref RL_HauntedHouseConfig>();
	protected ref set<ResourceName> m_InvalidConfigs = new set<ResourceName>();
	protected int m_iNextAttemptId;

	static RL_HauntedHouseHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_HauntedHouseHelper();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	// Config
	//------------------------------------------------------------------------------------------------
	RL_HauntedHouseConfig GetConfig(ResourceName path)
	{
		if (path.IsEmpty() || m_InvalidConfigs.Contains(path)) return null;
		RL_HauntedHouseConfig config = m_mConfigs.Get(path);
		if (config) return config;

		Resource resource = BaseContainerTools.LoadContainer(path);
		if (resource && resource.IsValid())
			config = RL_HauntedHouseConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));

		string error = "config failed to load";
		if (config) error = config.Validate();
		if (!error.IsEmpty())
		{
			Print("[RL_HauntedHouse] Config " + path + " is invalid, doorbell disabled: " + error, LogLevel.ERROR);
			m_InvalidConfigs.Insert(path);
			return null;
		}

		m_mConfigs.Insert(path, config);
		return config;
	}

	//------------------------------------------------------------------------------------------------
	// Identity
	//------------------------------------------------------------------------------------------------
	protected RL_HauntedAttempt GetAttempt(string identityId, int attemptId)
	{
		RL_HauntedAttempt attempt = m_mActive.Get(identityId);
		if (!attempt || attempt.m_iAttemptId != attemptId) return null;
		return attempt;
	}

	//! The live character for this attempt, or null if it was deleted, respawned or changed hands.
	protected SCR_ChimeraCharacter ResolveCharacter(RL_HauntedAttempt attempt)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld() || !attempt) return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(attempt.m_sCharacterId);
		if (!character || character.IsDeleted()) return null;
		if (!character.MatchesHauntedLifetime(attempt.m_iLifetimeId, attempt.m_iPlayerId)) return null;
		return character;
	}

	protected bool IsConscious(SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent controller = character.GetCharacterController();
		return controller && controller.GetLifeState() == ECharacterLifeState.ALIVE;
	}

	protected void Close(RL_HauntedAttempt attempt, string result)
	{
		if (!attempt) return;
		PrintFormat("[RL_HauntedHouse] attempt=%1 cid=%2 closed: %3", attempt.m_iAttemptId, attempt.m_sCharacterId, result);
		RL_HauntedAttempt current = m_mActive.Get(attempt.m_sIdentityId);
		if (current == attempt) m_mActive.Remove(attempt.m_sIdentityId);
	}

	protected void Log(string characterId, string action, string detail)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("action", action);
		json.WriteValue("detail", detail);
		RL_CharacterDbHelper.GetInstance().PlayerLog(characterId, "HauntedHouse", json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	// Doorbell
	//------------------------------------------------------------------------------------------------
	void RequestDoorbell(RL_HauntedDoorbellComponent doorbell, SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer() || !doorbell || !character || character.IsDeleted()) return;
		IEntity bellEntity = doorbell.GetOwner();
		if (!bellEntity) return;

		RL_HauntedHouseConfig config = GetConfig(doorbell.GetConfigPath());
		if (!config || !config.m_bEnabled || !doorbell.IsOpen())
		{
			character.Notify("Nobody's home.", "Haunted House");
			return;
		}

		if (!character.IsValidCharacter() || !IsConscious(character) || character.IsRestrained() || character.IsInVehicle()) return;
		if (vector.Distance(character.GetOrigin(), bellEntity.GetOrigin()) > config.m_fInteractDistance) return;

		string identityId = character.GetIdentityId();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		int playerId = 0;
		if (playerManager) playerId = playerManager.GetPlayerIdFromControlledEntity(character);
		if (identityId.IsEmpty() || playerId <= 0) return;

		if (config.m_bOncePerRestart && m_UsedIdentities.Contains(identityId))
		{
			character.Notify("The house has already judged you. Come back after the next restart.", "Haunted House");
			return;
		}
		// One live run at a time, even with the restart cap off. A run left by a dead/respawned character is replaced.
		RL_HauntedAttempt existing = m_mActive.Get(identityId);
		if (existing && ResolveCharacter(existing) == character) return;

		if (doorbell.IsBusy())
		{
			character.Notify("Someone is already at the door.", "Haunted House");
			return;
		}

		// Reserve before rolling or scheduling anything: this ring is the player's one attempt.
		m_UsedIdentities.Insert(identityId);
		doorbell.SetBusy(config.m_iDoorbellBusyMs);

		RL_HauntedAttempt attempt = new RL_HauntedAttempt();
		attempt.m_iAttemptId = ++m_iNextAttemptId;
		attempt.m_sIdentityId = identityId;
		attempt.m_sCharacterId = character.GetCharacterId();
		attempt.m_iPlayerId = playerId;
		attempt.m_iLifetimeId = character.GetHauntedLifetimeId();
		attempt.m_sConfig = doorbell.GetConfigPath();
		attempt.m_eState = RL_EHauntedAttemptState.RINGING;
		attempt.m_DoorbellId = EPF_NetworkUtils.GetRplId(bellEntity);
		attempt.m_vKnockPosition = character.GetOrigin();
		m_mLastKnockPosition.Set(identityId, attempt.m_vKnockPosition);

		int roll = Math.RandomInt(0, 100);
		if (roll < config.m_iKillChancePercent)
			attempt.m_eOutcome = RL_EHauntedOutcome.KILL;
		else if (roll < config.m_iKillChancePercent + config.m_iKnockoutChancePercent)
			attempt.m_eOutcome = RL_EHauntedOutcome.KNOCKOUT;
		else
			attempt.m_eOutcome = RL_EHauntedOutcome.MAZE;
		m_mActive.Set(identityId, attempt);
		Log(attempt.m_sCharacterId, "Knock", typename.EnumToString(RL_EHauntedOutcome, attempt.m_eOutcome));

		// Knock first; the house only answers once the knock has played through.
		doorbell.PlayVoice(config.m_sKnockSound);
		GetGame().GetCallqueue().CallLater(OnDoorbellAnswer, config.m_iKnockSoundMs, false, identityId, attempt.m_iAttemptId);
	}

	//! Level 3+ admins open/close the house at the door. Closing only stops new knocks; runs in progress finish normally.
	void RequestToggleOpen(RL_HauntedDoorbellComponent doorbell, SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer() || !doorbell || !character || character.IsDeleted()) return;
		if (character.GetAdminLevel() <= 2) return;
		IEntity bellEntity = doorbell.GetOwner();
		RL_HauntedHouseConfig config = GetConfig(doorbell.GetConfigPath());
		if (!bellEntity || !config) return;
		if (vector.Distance(character.GetOrigin(), bellEntity.GetOrigin()) > config.m_fInteractDistance) return;

		if (!config.m_bEnabled)
		{
			character.Notify("The haunted house is disabled in its config (m_bEnabled).", "Haunted House", 5, RL_NotificationType.ERROR);
			return;
		}

		bool open = !doorbell.IsOpen();
		doorbell.SetOpen(open);
		if (open)
		{
			character.Notify("The haunted house is now OPEN.", "Haunted House", 5, RL_NotificationType.PRIMARY);
			Log(character.GetCharacterId(), "AdminOpened", string.Empty);
		}
		else
		{
			character.Notify("The haunted house is now CLOSED. Players already in the maze can finish.", "Haunted House", 5, RL_NotificationType.PRIMARY);
			Log(character.GetCharacterId(), "AdminClosed", string.Empty);
		}
	}

	protected void OnDoorbellAnswer(string identityId, int attemptId)
	{
		RL_HauntedAttempt attempt = GetAttempt(identityId, attemptId);
		if (!attempt || attempt.m_eState != RL_EHauntedAttemptState.RINGING) return;
		RL_HauntedHouseConfig config = GetConfig(attempt.m_sConfig);
		if (!config)
		{
			Close(attempt, "config gone before the answer");
			return;
		}

		// The voice is cosmetic: a missing doorbell must not strand the run, so the outcome is scheduled regardless.
		RL_HauntedDoorbellComponent doorbell = RL_Comp<RL_HauntedDoorbellComponent>.Find(EPF_NetworkUtils.FindEntityByRplId(attempt.m_DoorbellId));
		if (doorbell)
		{
			switch (attempt.m_eOutcome)
			{
				case RL_EHauntedOutcome.KILL: doorbell.PlayVoice(config.m_sLethalVoice); break;
				case RL_EHauntedOutcome.KNOCKOUT: doorbell.PlayVoice(config.m_sKnockoutVoice); break;
				default: doorbell.PlayVoice(config.m_sEntryVoice); break;
			}
		}

		GetGame().GetCallqueue().CallLater(OnDoorbellOutcome, config.m_iOutcomeDelayMs, false, identityId, attemptId);
	}

	protected void OnDoorbellOutcome(string identityId, int attemptId)
	{
		RL_HauntedAttempt attempt = GetAttempt(identityId, attemptId);
		if (!attempt || attempt.m_eState != RL_EHauntedAttemptState.RINGING) return;

		SCR_ChimeraCharacter character = ResolveCharacter(attempt);
		RL_HauntedHouseConfig config = GetConfig(attempt.m_sConfig);
		if (!character || !config || !IsConscious(character))
		{
			Close(attempt, "player gone or down before the outcome");
			return;
		}

		if (attempt.m_eOutcome == RL_EHauntedOutcome.KILL)
		{
			SCR_CharacterDamageManagerComponent damageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
			if (damageManager && !damageManager.IsWaitingForCpr()) damageManager.ForceUnconsciousnessAndCpr();
			Close(attempt, "killed at the door");
			return;
		}

		if (attempt.m_eOutcome == RL_EHauntedOutcome.KNOCKOUT)
		{
			// Same blackout as dehydration/starvation (RL_MetabolismComponent.TickStarvation): black flash + ragdoll, no damage.
			character.Flashed(1, true, true);
			character.DoRagdollLocal(false);
			Close(attempt, "knocked out at the door");
			return;
		}

		RL_HauntedHousePoint entrance = RL_HauntedHousePoint.GetRandomPoint(RL_EHauntedPointRole.MAZE_ENTRANCE);
		if (!entrance)
		{
			Print("[RL_HauntedHouse] No MAZE_ENTRANCE point placed", LogLevel.ERROR);
			character.Notify("The door won't open.", "Haunted House");
			Close(attempt, "no maze entrance");
			return;
		}

		attempt.m_eState = RL_EHauntedAttemptState.ENTERING;
		StartTeleport(attempt, character, config, RL_EHauntedTeleport.ENTRY, entrance.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	// Teleport + arrival check
	//------------------------------------------------------------------------------------------------
	protected void StartTeleport(RL_HauntedAttempt attempt, SCR_ChimeraCharacter character, RL_HauntedHouseConfig config, RL_EHauntedTeleport kind, vector target)
	{
		attempt.m_eTeleport = kind;
		attempt.m_vTeleportTarget = target;
		attempt.m_iTeleportTries = 0;
		SendTeleport(attempt, character, config);
	}

	protected void SendTeleport(RL_HauntedAttempt attempt, SCR_ChimeraCharacter character, RL_HauntedHouseConfig config)
	{
		attempt.m_iTeleportTries++;
		character.HauntedTeleport(attempt.m_vTeleportTarget, config.m_sTeleportSound);
		GetGame().GetCallqueue().CallLater(OnArrivalCheck, config.m_iArrivalCheckDelayMs, false, attempt.m_sIdentityId, attempt.m_iAttemptId, attempt.m_iTeleportTries);
	}

	protected void OnArrivalCheck(string identityId, int attemptId, int tryNumber)
	{
		RL_HauntedAttempt attempt = GetAttempt(identityId, attemptId);
		if (!attempt || tryNumber != attempt.m_iTeleportTries) return;
		if (attempt.m_eState != RL_EHauntedAttemptState.ENTERING && attempt.m_eState != RL_EHauntedAttemptState.LEAVING) return;

		SCR_ChimeraCharacter character = ResolveCharacter(attempt);
		RL_HauntedHouseConfig config = GetConfig(attempt.m_sConfig);
		if (!character || !config)
		{
			Close(attempt, "player gone during teleport");
			return;
		}

		if (vector.Distance(character.GetOrigin(), attempt.m_vTeleportTarget) <= config.m_fArrivalTolerance)
		{
			OnArrived(attempt, character, config);
			return;
		}

		if (attempt.m_iTeleportTries < config.m_iTeleportAttempts && IsConscious(character))
		{
			SendTeleport(attempt, character, config);
			return;
		}

		// Gave up teleporting: no maze timer, no reward.
		character.HauntedMazeStop();
		character.Notify("The house lost track of you.", "Haunted House");
		Log(attempt.m_sCharacterId, "TeleportFailed", typename.EnumToString(RL_EHauntedTeleport, attempt.m_eTeleport));
		Close(attempt, "teleport failed");
	}

	protected void OnArrived(RL_HauntedAttempt attempt, SCR_ChimeraCharacter character, RL_HauntedHouseConfig config)
	{
		switch (attempt.m_eTeleport)
		{
			case RL_EHauntedTeleport.ENTRY:
			{
				attempt.m_eState = RL_EHauntedAttemptState.IN_MAZE;
				attempt.m_iDeadline = System.GetUnixTime() + config.m_iMazeDurationSeconds;
				character.HauntedMazeStart(config.m_iMazeDurationSeconds, config.m_sMazeMusic);
				GetGame().GetCallqueue().CallLater(OnDeadline, config.m_iMazeDurationSeconds * 1000, false, attempt.m_sIdentityId, attempt.m_iAttemptId);
				if (config.m_iWarningSecondsRemaining > 0)
					GetGame().GetCallqueue().CallLater(OnWarning, (config.m_iMazeDurationSeconds - config.m_iWarningSecondsRemaining) * 1000, false, attempt.m_sIdentityId, attempt.m_iAttemptId);
				Log(attempt.m_sCharacterId, "EnteredMaze", config.m_iMazeDurationSeconds.ToString());
				return;
			}
			case RL_EHauntedTeleport.ESCAPE:
			{
				// The payout is the one place a completion counts, so the cap is enforced here, reserved before granting.
				if (config.m_bOneEscapePerRestart && m_EscapedIdentities.Contains(attempt.m_sIdentityId))
				{
					Log(attempt.m_sCharacterId, "EscapedAgain", string.Empty);
					Close(attempt, "already escaped this restart, no reward");
					return;
				}
				m_EscapedIdentities.Insert(attempt.m_sIdentityId);
				string rewards = GrantRewards(character, config);
				// Let the teleport sound finish before the demon speaks. The run closes now, so the callback carries its own IDs.
				GetGame().GetCallqueue().CallLater(OnCompleteVoice, config.m_iCompleteVoiceDelayMs, false, attempt.m_sCharacterId, attempt.m_iLifetimeId, attempt.m_iPlayerId, config.m_sMazeCompleteVoice);
				Log(attempt.m_sCharacterId, "Escaped", rewards);
				Close(attempt, "escaped: " + rewards);
				return;
			}
			case RL_EHauntedTeleport.RETURN:
			{
				character.PlayCommonSoundOwner(config.m_sMazeFailVoice);
				Close(attempt, "returned to the house");
				return;
			}
		}
	}

	protected void OnCompleteVoice(string characterId, int lifetimeId, int playerId, string soundEvent)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld()) return;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (!character || character.IsDeleted() || !character.MatchesHauntedLifetime(lifetimeId, playerId)) return;
		character.PlayCommonSoundOwner(soundEvent);
	}

	//------------------------------------------------------------------------------------------------
	// Maze
	//------------------------------------------------------------------------------------------------
	protected void OnWarning(string identityId, int attemptId)
	{
		RL_HauntedAttempt attempt = GetAttempt(identityId, attemptId);
		if (!attempt || attempt.m_eState != RL_EHauntedAttemptState.IN_MAZE) return;
		SCR_ChimeraCharacter character = ResolveCharacter(attempt);
		RL_HauntedHouseConfig config = GetConfig(attempt.m_sConfig);
		if (!character || !config) return;
		character.Notify(string.Format("%1 seconds left to escape.", config.m_iWarningSecondsRemaining), "Haunted Maze");
	}

	protected void OnDeadline(string identityId, int attemptId)
	{
		RL_HauntedAttempt attempt = GetAttempt(identityId, attemptId);
		if (!attempt || attempt.m_eState != RL_EHauntedAttemptState.IN_MAZE) return;
		EndInMaze(attempt, false, "TimedOut");
	}

	//! Escape/give-up door. Without a live run the player is just sent back to the house.
	void RequestMazeDoor(IEntity door, SCR_ChimeraCharacter character, bool escape)
	{
		if (!Replication.IsServer() || !door || !character || character.IsDeleted()) return;
		if (!IsConscious(character) || character.IsRestrained()) return;

		string identityId = character.GetIdentityId();
		RL_HauntedAttempt attempt = m_mActive.Get(identityId);
		RL_HauntedHouseConfig config;
		if (attempt) config = GetConfig(attempt.m_sConfig);

		float maxDistance = 4;
		if (config) maxDistance = config.m_fInteractDistance;
		if (vector.Distance(character.GetOrigin(), door.GetOrigin()) > maxDistance) return;

		if (!attempt || attempt.m_eState != RL_EHauntedAttemptState.IN_MAZE || ResolveCharacter(attempt) != character)
		{
			// Mid-teleport: let the arrival check finish instead of sending them two places at once.
			if (attempt && (attempt.m_eState == RL_EHauntedAttemptState.LEAVING || attempt.m_eState == RL_EHauntedAttemptState.ENTERING)) return;
			SendStrandedHome(character);
			return;
		}

		// Strict deadline: at exactly the limit the run has already expired, even if the timer callback is late.
		bool inTime = System.GetUnixTime() < attempt.m_iDeadline;
		if (escape && inTime)
			EndInMaze(attempt, true, "Escape");
		else if (escape)
			EndInMaze(attempt, false, "TimedOut");
		else
			EndInMaze(attempt, false, "GaveUp");
	}

	protected void EndInMaze(RL_HauntedAttempt attempt, bool escaped, string reason)
	{
		SCR_ChimeraCharacter character = ResolveCharacter(attempt);
		RL_HauntedHouseConfig config = GetConfig(attempt.m_sConfig);
		if (!character || !config)
		{
			Close(attempt, reason + ", player gone");
			return;
		}

		attempt.m_eState = RL_EHauntedAttemptState.LEAVING;
		character.HauntedMazeStop();

		if (!IsConscious(character))
		{
			Close(attempt, reason + ", player down in the maze");
			return;
		}

		// Already paid out this restart: send them home like a give-up instead of to the reward point.
		if (escaped && config.m_bOneEscapePerRestart && m_EscapedIdentities.Contains(attempt.m_sIdentityId))
		{
			character.Notify("The house already let you go once. No reward until the next restart.", "Haunted Maze");
			escaped = false;
			reason = "EscapedAgain";
		}

		Log(attempt.m_sCharacterId, reason, string.Empty);

		vector target;
		if (escaped)
		{
			RL_TractorBeamSpawnPoint rewardPoint = RL_TractorBeamSpawnPoint.GetRandomSpawnPoint();
			if (rewardPoint)
			{
				StartTeleport(attempt, character, config, RL_EHauntedTeleport.ESCAPE, rewardPoint.GetOrigin());
				return;
			}
			// No UFO spawns on this map: still pay out, back where they knocked.
			Print("[RL_HauntedHouse] No RL_TractorBeamSpawnPoint placed, paying out at the knock position", LogLevel.WARNING);
			StartTeleport(attempt, character, config, RL_EHauntedTeleport.ESCAPE, attempt.m_vKnockPosition);
			return;
		}

		StartTeleport(attempt, character, config, RL_EHauntedTeleport.RETURN, attempt.m_vKnockPosition);
	}

	//! For someone in the maze with no live run: their last knock spot this session, else an optional HOUSE_RETURN
	//! point (only needed for players left in the maze across a server restart).
	protected bool GetStrandedReturnPosition(string identityId, out vector position)
	{
		if (m_mLastKnockPosition.Find(identityId, position) && position != vector.Zero) return true;

		RL_HauntedHousePoint point = RL_HauntedHousePoint.GetRandomPoint(RL_EHauntedPointRole.HOUSE_RETURN);
		if (!point)
		{
			Print("[RL_HauntedHouse] Player in the maze with no run and no HOUSE_RETURN point placed; cannot send them home", LogLevel.ERROR);
			return false;
		}
		position = point.GetOrigin();
		return true;
	}

	protected void SendStrandedHome(SCR_ChimeraCharacter character)
	{
		vector target;
		if (!GetStrandedReturnPosition(character.GetIdentityId(), target))
		{
			character.Notify("The house won't let you leave this way. Contact an admin.", "Haunted Maze");
			return;
		}
		character.HauntedMazeStop();
		character.HauntedTeleport(target, string.Empty);
		Log(character.GetCharacterId(), "LeftWithoutRun", string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Rewards
	//------------------------------------------------------------------------------------------------
	//! Rolls every pool once and puts the items straight into the player's inventory (overflow drops at their feet).
	protected string GrantRewards(SCR_ChimeraCharacter character, RL_HauntedHouseConfig config)
	{
		array<ResourceName> prefabs = {};
		array<int> counts = {};
		int budget = config.m_iMaxRewardItems;

		foreach (RL_HauntedLootPool pool : config.m_aLootPools)
		{
			if (budget <= 0) break;
			if (Math.RandomInt(0, 100) >= pool.m_iChancePercent) continue;

			array<RL_HauntedLootEntry> candidates = {};
			foreach (RL_HauntedLootEntry entry : pool.m_aEntries)
			{
				candidates.Insert(entry);
			}

			for (int pick = 0; pick < pool.m_iPicks && !candidates.IsEmpty() && budget > 0; pick++)
			{
				int index = PickWeighted(candidates);
				RL_HauntedLootEntry chosen = candidates[index];
				candidates.Remove(index);

				int count = Math.Min(Math.RandomInt(chosen.m_iMinCount, chosen.m_iMaxCount + 1), budget);
				prefabs.Insert(chosen.m_Prefab);
				counts.Insert(count);
				budget -= count;

				if (chosen.m_PairedPrefab.IsEmpty() || budget <= 0) continue;
				int paired = Math.Min(count * Math.RandomInt(chosen.m_iPairedMinCount, chosen.m_iPairedMaxCount + 1), budget);
				if (paired <= 0) continue;
				prefabs.Insert(chosen.m_PairedPrefab);
				counts.Insert(paired);
				budget -= paired;
			}
		}

		string summary;
		foreach (int i, ResourceName prefab : prefabs)
		{
			int added = RL_InventoryUtils.AddAmount(character, prefab, counts[i], true, "haunted_house");
			summary += string.Format("%1 x%2/%3; ", prefab, added, counts[i]);
		}
		if (summary.IsEmpty()) summary = "nothing";
		return summary;
	}

	protected int PickWeighted(array<RL_HauntedLootEntry> entries)
	{
		int total;
		foreach (RL_HauntedLootEntry entry : entries)
		{
			total += entry.m_iWeight;
		}
		int roll = Math.RandomInt(0, total);
		foreach (int i, RL_HauntedLootEntry entry : entries)
		{
			roll -= entry.m_iWeight;
			if (roll < 0) return i;
		}
		return entries.Count() - 1;
	}
}
