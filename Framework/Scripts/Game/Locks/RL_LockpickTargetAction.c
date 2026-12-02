//! What a pick session is opening, sent to the minigame for its title. Sent as an int: append only.
enum RL_ELockpickKind
{
	DOOR,
	VEHICLE,
	STORAGE,
	HANDCUFFS
}

//! Shared lock picking for doors, vehicles, storage and handcuffs. Choosing the action asks the server for a pick
//! session (SCR_ChimeraCharacter.LockpickAskStart, RL_LockpickCharacter.c); the server checks the target and the picker
//! (ServerCanPick), claims the target and opens RL_LockpickMinigameUI on the picker's client, then applies the answer
//! through ServerPicked or ServerFailed. Subclasses say what the lock is (CanPickTarget) and what opening or breaking
//! it does (OnPicked, OnFailed).
//! Difficulty (Blake 11-14): every lock has one of six difficulties (RL_ELockDifficulty), picked on the prefab's pick
//! action or left to the lock type's default (GetDefaultDifficulty). The picker has one of six Lockpicking ranks,
//! claimed with Level Up on the Skills page as their Lockpicking XP grows. Pins and time come from the two together
//! (RL_LockpickRules): a lock at the picker's rank is fair, one far above it is many pins and no time, one below it
//! has fewer pins and more time. The ranks replaced the Picklock perk (11-14).
//! Bad pin: the server rolls m_fBadPinChance per attempt, less 2 points a rank, plus 5 points for every tier the lock
//! is above the picker, never under BAD_PIN_FLOOR. A bad pin snaps the pick
//! off in the lock the first time it's lifted, so that attempt fails whatever the player does.
//! Named so it compiles after RL_LockpickCharacter.c, whose modded layer it calls.
class RL_LockpickTargetAction : RL_ProgressBarAction
{
	protected static const float DEFAULT_PICK_DISTANCE = 5;
	protected static const float BAD_PIN_FLOOR = 0.03;
	protected static const float BAD_PIN_CEILING = 0.6;
	protected static const int XP_COOLDOWN_MS = 600000;	// a lock gives Lockpicking XP once in this long

	[Attribute(defvalue: "-1", uiwidget: UIWidgets.ComboBox, category: "Lockpicking", desc: "How hard this lock is to pick. It sets the pins and the time together with the picker's Lockpicking rank: far above their rank it is nearly impossible, below it is quick. Default: doors, crates and trunks Medium, vehicles and handcuffs Easy. A door of a house with the Alarm System upgrade is always Master Locksmith", enums: { ParamEnum("Default for this lock type", "-1"), ParamEnum("Very Easy", "0"), ParamEnum("Easy", "1"), ParamEnum("Medium", "2"), ParamEnum("Hard", "3"), ParamEnum("Very Hard", "4"), ParamEnum("Master Locksmith", "5") })]
	protected int m_iDifficulty;

	[Attribute(defvalue: "2", category: "Lockpicking", desc: "Times the pick can be bent by forcing a wrong pin (1 to 5); the last bend snaps it, which breaks the lockpick and sets off any alarm")]
	protected int m_iPickLives;

	[Attribute(defvalue: "0.2", category: "Lockpicking", desc: "Chance (0 to 1) an attempt has a bad pin that snaps the pick off in the lock when it's lifted. Each Lockpicking rank takes off 0.02, and each tier the lock is above the picker adds 0.05; never below 0.03 unless this is 0")]
	protected float m_fBadPinChance;

	[Attribute(defvalue: "{5C4A0FDD6DD35009}Prefabs/Items/Lockpick.et", category: "Lockpicking", desc: "Lockpick prefab one attempt uses up, whether the lock opens or the pick breaks")]
	protected ResourceName m_sLockpickPrefab;

	// Server: one picker per lock. The claim lapses by itself, so a picker who disconnects never blocks the lock
	protected string m_sClaimCid = string.Empty;
	protected WorldTimestamp m_ClaimEnd;
	protected WorldTimestamp m_XpPaidAt;	// server: when this lock last gave Lockpicking XP

	// GetActionNameScript is frame code: the prompt's name is rebuilt only when the difficulty changes
	protected string m_sPickName;
	protected int m_iPickNameDifficulty = -1;

	//------------------------------------------------------------------------------------------------
	//! The pick action on this entity, found by the ID the client sent
	static RL_LockpickTargetAction FindOnEntity(IEntity target, int actionId)
	{
		if (!target || target.IsDeleted())
			return null;

		ActionsManagerComponent manager = RL_Comp<ActionsManagerComponent>.Find(target);
		if (!manager)
			return null;

		return RL_LockpickTargetAction.Cast(manager.FindAction(actionId));
	}

	//------------------------------------------------------------------------------------------------
	RL_ELockpickKind GetLockKind() { return RL_ELockpickKind.DOOR; }
	int GetPickLives() { return Math.ClampInt(m_iPickLives, 1, 5); }

	//------------------------------------------------------------------------------------------------
	//! The difficulty of this kind of lock when its prefab leaves Difficulty on "Default for this lock type" (subclasses)
	protected RL_ELockDifficulty GetDefaultDifficulty()
	{
		return RL_ELockDifficulty.MEDIUM;
	}

	//------------------------------------------------------------------------------------------------
	//! Client and server: how hard the lock is right now. Subclasses raise it (a house with an alarm). The prompt's
	//! name asks every frame, so keep it to cached reads
	RL_ELockDifficulty GetDifficulty()
	{
		if (m_iDifficulty <= RL_LockpickRules.USE_KIND_DEFAULT)
			return GetDefaultDifficulty();

		RL_ELockDifficulty difficulty = RL_LockpickRules.ClampTier(m_iDifficulty);
		return difficulty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: pins for a picker of this rank (SCR_ChimeraCharacter.GetLockpickRank)
	int GetPins(int rank)
	{
		return RL_LockpickRules.GetPins(GetDifficulty(), rank);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: Lockpicking XP for a picker of this rank opening the lock
	int GetPickXp(int rank)
	{
		return RL_LockpickRules.GetPickXp(GetDifficulty(), rank);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the chance this attempt has a bad pin, for a picker of this rank
	float GetBadPinChance(SCR_ChimeraCharacter picker, int rank)
	{
		if (m_fBadPinChance <= 0)
			return 0;

		float chance = m_fBadPinChance + RL_LockpickRules.GetBadPinShift(GetDifficulty(), rank);
		return Math.Clamp(chance, Math.Min(BAD_PIN_FLOOR, m_fBadPinChance), BAD_PIN_CEILING);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the line under the minigame's title, so the picker sees what their rank did to this lock
	string GetOddsText(SCR_ChimeraCharacter picker, int rank)
	{
		int difficulty = GetDifficulty();
		rank = RL_LockpickRules.ClampTier(rank);
		string rankName = RL_LockpickRules.GetRankName(rank);
		string text = "Matches your skill (" + rankName + ")";
		if (difficulty != rank)
		{
			if (difficulty > rank)
				text = "Above your skill (" + rankName + ")";
			else
				text = "Below your skill (" + rankName + ")";

			// Against the same lock picked at its own rank
			int pinShift = RL_LockpickRules.GetPins(difficulty, rank) - RL_LockpickRules.GetPins(difficulty, difficulty);
			int secondShift = RL_LockpickRules.GetSeconds(difficulty, rank) - RL_LockpickRules.GetSeconds(difficulty, difficulty);
			string shift = string.Empty;
			if (pinShift != 0)
				shift = "pins " + FormatSigned(pinShift);
			if (secondShift != 0)
			{
				if (!shift.IsEmpty())
					shift = shift + ", ";
				shift = shift + "time " + FormatSigned(secondShift) + "s";
			}
			if (!shift.IsEmpty())
				text = text + ": " + shift;
		}

		int risk = Math.Round(GetBadPinChance(picker, rank) * 100);
		return text + "   Bad pin risk " + risk + "%";
	}

	//------------------------------------------------------------------------------------------------
	protected string FormatSigned(int value)
	{
		if (value > 0)
			return "+" + value;
		return value.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: seconds before the pick breaks, for a picker of this rank
	int GetTimeLimitSeconds(SCR_ChimeraCharacter picker, int rank)
	{
		return RL_LockpickRules.GetSeconds(GetDifficulty(), rank);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the prompt's name with the lock's difficulty, "Pick Lock (Hard)"
	protected string GetPickName(string label)
	{
		int difficulty = GetDifficulty();
		if (difficulty != m_iPickNameDifficulty)
		{
			m_iPickNameDifficulty = difficulty;
			m_sPickName = label + " (" + RL_LockpickRules.GetDifficultyName(difficulty) + ")";
		}
		return m_sPickName;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: claim the lock for this picker for holdMs
	bool TryClaim(string characterId, int holdMs)
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return false;

		WorldTimestamp now = world.GetServerTimestamp();
		bool heldByOther = !m_sClaimCid.IsEmpty() && m_sClaimCid != characterId;
		if (heldByOther && m_ClaimEnd && now.Less(m_ClaimEnd))
			return false;

		m_sClaimCid = characterId;
		m_ClaimEnd = now.PlusMilliseconds(holdMs);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void ReleaseClaim(string characterId)
	{
		if (m_sClaimCid != characterId)
			return;

		m_sClaimCid = string.Empty;
		m_ClaimEnd = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the minigame replaces the progress bar. Asks the server for a pick session, which answers with the
	//! minigame; returning null ends the progress loop in SCR_ChimeraCharacter.CustomDoPerformObjectAction.
	override Widget StartProgressBar(SCR_ChimeraCharacter character)
	{
		if (!character)
			return null;

		IEntity target = GetOwner();
		if (target && !target.IsDeleted())
			character.LockpickAskStart(EPF_NetworkUtils.GetRplId(target), GetActionID());

		// The interaction handler started this action (DoStartObjectAction) and the pick session replaces the perform,
		// so nothing else would ever end it: the engine keeps a started action in progress, for every player, until
		// it is performed or cancelled. End it here. The server's claim (TryClaim) is what keeps a second picker out.
		character.DoCancelObjectAction(this);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The pick session does the work: a client that skips StartProgressBar and performs the action gets nothing
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction(GetLogType(), pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: may this character pick this lock now? reason is for the picker when they can't (empty: say nothing)
	bool ServerCanPick(SCR_ChimeraCharacter character, out string reason)
	{
		reason = string.Empty;
		IEntity target = GetOwner();
		if (!target || target.IsDeleted() || !character || character.IsDeleted() || character == target)
			return false;

		if (!RL_Utils.WithinDistance(character, target, GetPickDistance()))
		{
			reason = "You're too far from the lock";
			return false;
		}

		if (!RL_Utils.CanPerformAction(character) || character.IsInVehicle())
			return false;

		if (RL_Comp<RL_TractorBeam>.Find(target))
		{
			reason = "There is no lock to pick!";
			return false;
		}

		if (!CanPickTarget(character, reason))
			return false;

		if (!HasLockpickInInventory(character))
		{
			reason = "You need a lockpick to pick this lock";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: is the target still locked and pickable by this character (subclasses)
	protected bool CanPickTarget(SCR_ChimeraCharacter character, out string reason)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetPickDistance()
	{
		return DEFAULT_PICK_DISTANCE;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open straight away, without the minigame
	bool SkipsMinigame(SCR_ChimeraCharacter character)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every pin set, in a time the session allowed (RL_LockpickCharacter.RpcAsk_LockpickFinish). pins and xp
	//! are the session's: the lock as the picker saw it and the Lockpicking XP it is worth to them (0: opened without
	//! the minigame)
	void ServerPicked(SCR_ChimeraCharacter character, float elapsedMs, int pins = 0, int xp = 0)
	{
		string reason;
		if (!ServerCanPick(character, reason))
		{
			if (!reason.IsEmpty())
				character.Notify(reason, "LOCKPICKING", 5, RL_NotificationType.ERROR);
			return;
		}

		bool alarm = OnPicked(character);

		// A lockpick is single use: opening the lock uses it up as well. A lock opened without the minigame (pins 0,
		// SkipsMinigame) used no lockpick
		if (pins > 0)
			ConsumeLockpick(character);

		int paidXp = PayPickXp(character, xp);
		LogPick(character, "picked", alarm, elapsedMs, pins, paidXp);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the pick broke (out of lives, out of time, or the picker quit after forcing a pin)
	void ServerFailed(SCR_ChimeraCharacter character, float elapsedMs, int pins = 0)
	{
		if (!character || character.IsDeleted())
			return;

		ConsumeLockpick(character);
		character.Notify("Your lockpick broke!", "LOCKPICKING", 5, RL_NotificationType.ERROR);
		bool alarm = OnFailed(character);
		LogPick(character, "failed", alarm, elapsedMs, pins, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the XP for opening this lock, at most once per XP_COOLDOWN_MS a lock (TakeXpTurn), so two players can't
	//! lock and pick the same car over and over for it. All of it waits: the Lockpicking XP here and whatever the lock
	//! type adds (OnXpPaid). A lock opened without the minigame (xp 0) pays nothing. Returns the Lockpicking XP given
	protected int PayPickXp(SCR_ChimeraCharacter character, int xp)
	{
		if (xp <= 0)
			return 0;

		if (!TakeXpTurn())
		{
			character.Notify("No XP: this lock was picked in the last 10 minutes", "LOCKPICKING", 5, RL_NotificationType.WARNING);
			return 0;
		}

		character.ServerAddLockpickXp(xp);
		OnXpPaid(character);
		return xp;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: may this lock give XP now? Takes the turn when it may: the next one comes XP_COOLDOWN_MS later
	protected bool TakeXpTurn()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return false;

		WorldTimestamp now = world.GetServerTimestamp();
		if (m_XpPaidAt && now.DiffMilliseconds(m_XpPaidAt) < XP_COOLDOWN_MS)
			return false;

		m_XpPaidAt = now;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: XP this lock type gives on top of the Lockpicking XP, under the same cooldown (subclasses)
	protected void OnXpPaid(SCR_ChimeraCharacter character)
	{
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open the lock. Returns true when an alarm went off
	protected bool OnPicked(SCR_ChimeraCharacter character)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the pick broke. Returns true when an alarm went off
	protected bool OnFailed(SCR_ChimeraCharacter character)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetLogType()
	{
		return "Lockpick";
	}

	//------------------------------------------------------------------------------------------------
	//! Extra fields for the player log (subclasses): what names the lock, under the keys the other player logs use
	//! (garageId, prefab, ownerCid, houseId)
	protected void WriteLogDetails(JsonSaveContext jsonData)
	{
	}

	//------------------------------------------------------------------------------------------------
	//! The lock's prefab under "prefab", the key the Retrieved Vehicle log uses
	protected void WriteLogPrefab(JsonSaveContext jsonData)
	{
		IEntity target = GetOwner();
		if (!target)
			return;

		EntityPrefabData prefabData = target.GetPrefabData();
		if (prefabData)
			jsonData.WriteValue("prefab", prefabData.GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	protected void LogPick(SCR_ChimeraCharacter character, string result, bool alarm, float elapsedMs, int pins, int xp)
	{
		string cid = character.GetCharacterId();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("cid", cid);
		jsonData.WriteValue("result", result);
		jsonData.WriteValue("alarm", alarm);
		jsonData.WriteValue("difficulty", RL_LockpickRules.GetDifficultyName(GetDifficulty()));
		jsonData.WriteValue("rank", RL_LockpickRules.GetRankName(character.GetLockpickRank()));
		jsonData.WriteValue("pins", pins);
		jsonData.WriteValue("xp", xp);
		jsonData.WriteValue("seconds", Math.Round(elapsedMs / 100) / 10);
		WriteLogDetails(jsonData);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper)
			characterHelper.PlayerLog(cid, GetLogType(), jsonData.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasLockpickInInventory(SCR_ChimeraCharacter character)
	{
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return false;

		return RL_InventoryUtils.GetAmount(inventoryManager, m_sLockpickPrefab) > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void ConsumeLockpick(SCR_ChimeraCharacter character)
	{
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return;

		RL_InventoryUtils.RemoveAmount(inventoryManager, m_sLockpickPrefab, 1);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}
