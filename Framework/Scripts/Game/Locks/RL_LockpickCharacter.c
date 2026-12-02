//! Lockpicking sessions for every RL_LockpickTargetAction (doors, vehicles, storage, handcuffs). The action asks for one,
//! the server checks the target and the picker, claims the lock and opens RL_LockpickMinigameUI on the picker's client,
//! then applies the answer. The minigame runs on the picker's PC, so the server only takes PICKED after a time a person
//! could manage (LOCKPICK_MIN_MS_PER_PIN a pin) and within the time limit, and re-checks the target, the distance and
//! the lockpick before opening anything.
//! The session's pins and time come from the lock's difficulty and the picker's Lockpicking rank (RL_LockpickRules).
//! The rank is one the player has claimed with Level Up on the Skills page (a tier of the LOCKSMITH perk chain), so
//! it is known from the moment they spawn. Opening a lock pays Lockpicking XP; when that makes the next rank
//! available the player is told to level up.
modded class SCR_ChimeraCharacter
{
	protected static const int LOCKPICK_ASK_COOLDOWN_MS = 1000;
	protected static const int LOCKPICK_MIN_MS_PER_PIN = 400;
	protected static const int LOCKPICK_LATE_GRACE_MS = 5000;	// network slack after the time limit

	// Server: the open session. Plain members, so they go when the character does; the lock's claim lapses by itself
	protected RplId m_LockpickTargetId = Replication.INVALID_ID;
	protected int m_iLockpickActionId = -1;
	protected int m_iLockpickPins;
	protected int m_iLockpickLimitMs;
	protected int m_iLockpickBadPin = -1;	// the pin that snaps the pick, -1: none this attempt
	protected int m_iLockpickXp;			// Lockpicking XP this lock is worth to the picker
	protected WorldTimestamp m_LockpickStartedAt;
	protected WorldTimestamp m_LockpickLastAsk;


	//------------------------------------------------------------------------------------------------
	//! Server: Lockpicking XP, the loaded skills or what was paid on top of them, whichever is ahead
	int GetLockpickXp()
	{
		return RL_LockpickRules.GetKnownXp(this);
	}

	//------------------------------------------------------------------------------------------------
	//! The rank the player has claimed: 0 (Novice) to RL_LockpickRules.TOP (Master Locksmith)
	int GetLockpickRank()
	{
		return RL_LockpickRules.GetClaimedRank(this);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: Lockpicking XP for opening a lock (RL_LockpickTargetAction.PayPickXp). When it makes the next rank
	//! available the player is told once to claim it on the Skills page; the rank itself changes there
	//! (SCR_ChimeraCharacter.PurchasePerkCallback, which plays the level-up chime)
	void ServerAddLockpickXp(int xp)
	{
		if (!Replication.IsServer() || xp <= 0)
			return;

		bool couldLevelUp = RL_LockpickRules.CanLevelUp(this);
		ServerAddXp(RL_SkillsCategory.LOCKPICKING, xp);

		if (!couldLevelUp && RL_LockpickRules.CanLevelUp(this))
		{
			string nextRank = RL_LockpickRules.GetRankName(GetLockpickRank() + 1);
			Notify("+" + xp + " Lockpicking XP. You can level up to " + nextRank + ": open Skills on your phone", "LOCKPICKING", 12, RL_NotificationType.SUCCESS);
			return;
		}

		Notify("+" + xp + " Lockpicking XP", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
	}

	//------------------------------------------------------------------------------------------------
	//! Client (RL_LockpickTargetAction.StartProgressBar)
	void LockpickAskStart(RplId targetId, int actionId)
	{
		Rpc(RpcAsk_LockpickStart, targetId, actionId);
	}

	//------------------------------------------------------------------------------------------------
	//! Client (RL_LockpickMinigameUI): once per session
	void LockpickAskFinish(RL_ELockpickResult result)
	{
		int answer = result;
		Rpc(RpcAsk_LockpickFinish, answer);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LockpickStart(RplId targetId, int actionId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_LockpickStart", this);
		if (IsDeleted())
			return;
		if (!TakeLockpickAskSlot())
			return;
		if (HasOpenLockpickSession())
		{
			Notify("You're already picking a lock", "LOCKPICKING", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_LockpickTargetAction action = RL_LockpickTargetAction.FindOnEntity(EPF_NetworkUtils.FindEntityByRplId(targetId), actionId);
		if (!action)
		{
			Print("[RL_LockpickCharacter] start refused, no pick action cid=" + GetCharacterId() + " actionId=" + actionId);
			return;
		}

		string reason;
		if (!action.ServerCanPick(this, reason))
		{
			if (!reason.IsEmpty())
				Notify(reason, "LOCKPICKING", 5, RL_NotificationType.ERROR);
			return;
		}

		if (action.SkipsMinigame(this))
		{
			action.ServerPicked(this, 0);
			return;
		}

		int rank = GetLockpickRank();
		int seconds = action.GetTimeLimitSeconds(this, rank);
		int limitMs = seconds * 1000;
		if (!action.TryClaim(GetCharacterId(), limitMs + LOCKPICK_LATE_GRACE_MS))
		{
			Notify("Someone else is picking this lock", "LOCKPICKING", 5, RL_NotificationType.ERROR);
			return;
		}

		WorldTimestamp now = GetLockpickNow();
		if (!now)
		{
			action.ReleaseClaim(GetCharacterId());
			return;
		}

		// The random part is the server's: a bad pin snaps the pick when it's lifted, so this attempt can't be won
		int pins = action.GetPins(rank);
		int badPin = -1;
		if (Math.RandomFloat01() < action.GetBadPinChance(this, rank))
			badPin = Math.RandomInt(0, pins);

		m_LockpickTargetId = targetId;
		m_iLockpickActionId = actionId;
		m_iLockpickPins = pins;
		m_iLockpickLimitMs = limitMs;
		m_iLockpickBadPin = badPin;
		m_iLockpickXp = action.GetPickXp(rank);
		m_LockpickStartedAt = now;
		int kind = action.GetLockKind();
		int difficulty = action.GetDifficulty();
		Rpc(RpcDo_LockpickOpen, kind, pins, action.GetPickLives(), seconds, badPin, difficulty, action.GetOddsText(this, rank));
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: the server's numbers. seconds is the limit, badPin the pin that snaps the pick (-1: none), difficulty the
	//! lock's RL_ELockDifficulty, odds the line that shows what the picker's rank and perk did to the pins and the time
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LockpickOpen(int kind, int pins, int lives, int seconds, int badPin, int difficulty, string odds)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (IsDeleted())
			return;

		RL_LockpickMinigameUI.Open(kind, pins, lives, seconds, badPin, difficulty, odds);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LockpickFinish(int result)
	{
		RL_Utils.LogRpcAsk("RpcAsk_LockpickFinish", this);
		if (IsDeleted())
			return;
		// No open session: a late or repeated answer
		if (m_LockpickTargetId == Replication.INVALID_ID)
			return;

		RplId targetId = m_LockpickTargetId;
		int actionId = m_iLockpickActionId;
		int pins = m_iLockpickPins;
		int limitMs = m_iLockpickLimitMs;
		int badPin = m_iLockpickBadPin;
		int xp = m_iLockpickXp;
		float elapsedMs = GetLockpickElapsedMs();
		ClearLockpickSession();

		RL_LockpickTargetAction action = RL_LockpickTargetAction.FindOnEntity(EPF_NetworkUtils.FindEntityByRplId(targetId), actionId);
		if (!action)
			return;

		action.ReleaseClaim(GetCharacterId());

		if (result == RL_ELockpickResult.PICKED)
		{
			// Every pin has to be lifted to win, and the bad pin snaps the pick when it is: only a modified client answers this
			if (badPin >= 0)
			{
				Print("[RL_LockpickCharacter] PICKED refused, past a bad pin cid=" + GetCharacterId() + " badPin=" + badPin);
				JsonSaveContext badPinLog = new JsonSaveContext();
				badPinLog.WriteValue("location", GetOrigin().ToString());
				badPinLog.WriteValue("type", "Lockpick past a bad pin");
				badPinLog.WriteValue("lock", typename.EnumToString(RL_ELockpickKind, action.GetLockKind()));
				badPinLog.WriteValue("pins", pins);
				badPinLog.WriteValue("badPin", badPin);
				RpcAsk_PlayerLog("Cheater", badPinLog.SaveToString());
				return;
			}

			// Faster than a person can set the pins: only a modified client answers this (Blake 11-09: log it as Cheater)
			int minMs = pins * LOCKPICK_MIN_MS_PER_PIN;
			if (elapsedMs < minMs)
			{
				Print("[RL_LockpickCharacter] PICKED refused, too fast cid=" + GetCharacterId() + " elapsedMs=" + elapsedMs + " pins=" + pins);
				JsonSaveContext jsonData = new JsonSaveContext();
				jsonData.WriteValue("location", GetOrigin().ToString());
				jsonData.WriteValue("type", "Lockpick too fast");
				jsonData.WriteValue("lock", typename.EnumToString(RL_ELockpickKind, action.GetLockKind()));
				jsonData.WriteValue("pins", pins);
				jsonData.WriteValue("elapsedMs", elapsedMs);
				jsonData.WriteValue("minMs", minMs);
				RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
				return;
			}

			// Past the limit: the client ends the game at the limit, but heavy lag can deliver it late, so no flag
			if (elapsedMs > limitMs + LOCKPICK_LATE_GRACE_MS)
			{
				Print("[RL_LockpickCharacter] PICKED refused, past the limit cid=" + GetCharacterId() + " elapsedMs=" + elapsedMs + " limitMs=" + limitMs);
				return;
			}

			action.ServerPicked(this, elapsedMs, pins, xp);
			return;
		}

		if (result == RL_ELockpickResult.FAILED)
			action.ServerFailed(this, elapsedMs, pins);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a session the client never answered (crash, lost RPC) lapses after its time limit
	protected bool HasOpenLockpickSession()
	{
		if (m_LockpickTargetId == Replication.INVALID_ID)
			return false;
		if (GetLockpickElapsedMs() <= m_iLockpickLimitMs + LOCKPICK_LATE_GRACE_MS)
			return true;

		ClearLockpickSession();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearLockpickSession()
	{
		m_LockpickTargetId = Replication.INVALID_ID;
		m_iLockpickActionId = -1;
		m_iLockpickPins = 0;
		m_iLockpickLimitMs = 0;
		m_iLockpickBadPin = -1;
		m_iLockpickXp = 0;
		m_LockpickStartedAt = null;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLockpickElapsedMs()
	{
		WorldTimestamp now = GetLockpickNow();
		if (!now || !m_LockpickStartedAt)
			return 0;
		return now.DiffMilliseconds(m_LockpickStartedAt);
	}

	//------------------------------------------------------------------------------------------------
	//! Cheapest guard: one start a second. Pressing the action twice is legitimate, so no log
	protected bool TakeLockpickAskSlot()
	{
		WorldTimestamp now = GetLockpickNow();
		if (!now)
			return false;
		if (m_LockpickLastAsk && now.DiffMilliseconds(m_LockpickLastAsk) < LOCKPICK_ASK_COOLDOWN_MS)
			return false;

		m_LockpickLastAsk = now;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected WorldTimestamp GetLockpickNow()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return null;
		return world.GetServerTimestamp();
	}
}
