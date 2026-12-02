//! How hard a lock is to pick. Set per prefab on the pick action (RL_LockpickTargetAction, Difficulty) and sent to the
//! minigame as an int: append only.
enum RL_ELockDifficulty
{
	VERY_EASY,
	EASY,
	MEDIUM,
	HARD,
	VERY_HARD,
	MASTER
}

//! The numbers behind lock picking, in one place so they can be tuned together.
//! A lock has one of six difficulties and a picker one of six ranks. Opening locks earns Lockpicking XP
//! (RL_SkillsCategory.LOCKPICKING); once the skill level reaches the next rank's requirement the player claims the
//! rank with Level Up on the phone's Skills page. A rank is a tier of the LOCKSMITH perk chain (PerkList.conf holds
//! the rank names and the level each one needs), so it loads with the account and replicates like any perk.
//! Rank N is trained for difficulty N.
//! A lock at the picker's rank has PINS pins and SECONDS seconds. Hard has Medium's pins and Master Locksmith has Very
//! Hard's, each with less time: 8 pins in 33 s was more than a person could do (Blake 11-14, as a Master Locksmith on
//! a Master Locksmith lock). Every tier the lock is above the picker adds a pin and takes time (HARDER_PINS,
//! HARDER_SECONDS), so a lock far above them is many pins and no time; every tier it is below takes a pin off and
//! gives time back (EASIER_PINS_PER_TIER, EASIER_SECONDS_PER_TIER).
//! Every table is indexed by RL_ELockDifficulty or by rank, 0 to TOP.
sealed class RL_LockpickRules
{
	static const string RANK_PERK = "LOCKSMITH";	// the rank chain in PerkList.conf: tier N is rank N
	static const int USE_KIND_DEFAULT = -1;	// the prefab's Difficulty when it leaves the choice to the lock type
	static const int TOP = 5;				// highest difficulty and highest rank
	static const int MIN_PINS = 3;
	static const int MAX_PINS = 10;			// RL_LockpickMinigameUI can draw 12
	static const int MIN_SECONDS = 10;
	static const int MAX_SECONDS = 120;
	static const int VALUE_VERY_HARD = 1000000;	// a house or vehicle bought for this much has a Very Hard lock
	static const int VALUE_MASTER = 3000000;	// and for this much a Master Locksmith lock

	protected static const int EASIER_PINS_PER_TIER = 1;
	protected static const int EASIER_SECONDS_PER_TIER = 4;
	protected static const float HARDER_XP_BONUS_PER_TIER = 0.25;	// XP for opening a lock above your rank
	protected static const float EASIER_XP_CUT_PER_TIER = 0.25;		// XP lost for each tier the lock is below your rank
	protected static const float EASIER_XP_FLOOR = 0.25;			// a lock never pays less than this share of its XP
	protected static const float BAD_PIN_RANK_STEP = 0.02;			// each rank takes this off the bad pin risk
	protected static const float BAD_PIN_HARDER_STEP = 0.05;		// each tier above the picker adds this

	protected static const ref array<string> DIFFICULTY_NAMES = {"Very Easy", "Easy", "Medium", "Hard", "Very Hard", "Master Locksmith"};
	protected static const ref array<int> PINS = {3, 4, 5, 5, 6, 6};				// lock at the picker's rank
	protected static const ref array<int> SECONDS = {20, 22, 25, 23, 30, 27};
	protected static const ref array<int> HARDER_PINS = {0, 1, 2, 3, 4, 5};			// by tiers above the picker
	protected static const ref array<int> HARDER_SECONDS = {0, 4, 8, 12, 16, 20};
	protected static const ref array<int> PICK_XP = {100, 175, 275, 400, 550, 750};	// Lockpicking XP for opening one

	//------------------------------------------------------------------------------------------------
	static int ClampTier(int tier)
	{
		return Math.ClampInt(tier, 0, TOP);
	}

	//------------------------------------------------------------------------------------------------
	static string GetDifficultyName(int difficulty)
	{
		return DIFFICULTY_NAMES[ClampTier(difficulty)];
	}

	//------------------------------------------------------------------------------------------------
	//! The lock a price buys (Blake 11-16): Master Locksmith from VALUE_MASTER, Very Hard from VALUE_VERY_HARD, and
	//! under that the difficulty given
	static RL_ELockDifficulty GetValueDifficulty(int price, RL_ELockDifficulty below)
	{
		if (price >= VALUE_MASTER)
			return RL_ELockDifficulty.MASTER;
		if (price >= VALUE_VERY_HARD)
			return RL_ELockDifficulty.VERY_HARD;
		return below;
	}

	//------------------------------------------------------------------------------------------------
	static string GetRankName(int rank)
	{
		RL_PerkDefinition ranks = RL_PerksRegistry.GetInstance().GetById(RANK_PERK);
		if (!ranks)
			return "Rank " + ClampTier(rank);
		return ranks.GetRankName(ClampTier(rank));
	}

	//------------------------------------------------------------------------------------------------
	//! The rank the character has claimed: 0 (Novice) to TOP. Client and server: perk tiers replicate
	static int GetClaimedRank(SCR_ChimeraCharacter character)
	{
		if (!character)
			return 0;
		return ClampTier(character.GetPerkTier(RANK_PERK));
	}

	//------------------------------------------------------------------------------------------------
	//! Has the character the Lockpicking level for the next rank, so Level Up on the Skills page would work?
	static bool CanLevelUp(SCR_ChimeraCharacter character)
	{
		RL_PerkDefinition ranks = RL_PerksRegistry.GetInstance().GetById(RANK_PERK);
		if (!ranks || !character)
			return false;

		int rank = character.GetPerkTier(RANK_PERK);
		if (rank >= ranks.TierCount())
			return false;
		return RL_PerksUtils.AreRequirementsMet(ranks, character, rank + 1);
	}

	//------------------------------------------------------------------------------------------------
	static int GetPins(int difficulty, int rank)
	{
		difficulty = ClampTier(difficulty);
		int gap = difficulty - ClampTier(rank);
		int pins = PINS[difficulty];
		if (gap > 0)
			pins += HARDER_PINS[gap];
		else
			pins += gap * EASIER_PINS_PER_TIER;
		return Math.ClampInt(pins, MIN_PINS, MAX_PINS);
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds before the pick breaks, before perks
	static int GetSeconds(int difficulty, int rank)
	{
		difficulty = ClampTier(difficulty);
		int gap = difficulty - ClampTier(rank);
		int seconds = SECONDS[difficulty];
		if (gap > 0)
			seconds -= HARDER_SECONDS[gap];
		else
			seconds -= gap * EASIER_SECONDS_PER_TIER;
		return Math.ClampInt(seconds, MIN_SECONDS, MAX_SECONDS);
	}

	//------------------------------------------------------------------------------------------------
	//! Lockpicking XP for opening a lock: more for a harder lock, more again when it is above the picker's rank, and
	//! less when it is below it (Blake 11-14), so a Master Locksmith doesn't level on Very Easy locks
	static int GetPickXp(int difficulty, int rank)
	{
		difficulty = ClampTier(difficulty);
		int gap = difficulty - ClampTier(rank);
		float xp = PICK_XP[difficulty];
		if (gap > 0)
			xp = xp * (1 + gap * HARDER_XP_BONUS_PER_TIER);
		else if (gap < 0)
			xp = xp * Math.Max(EASIER_XP_FLOOR, 1 + gap * EASIER_XP_CUT_PER_TIER);
		return Math.Round(xp);
	}

	//------------------------------------------------------------------------------------------------
	//! What the picker's rank and the lock's difficulty add to the bad pin risk (0 to 1; negative: less risk)
	static float GetBadPinShift(int difficulty, int rank)
	{
		rank = ClampTier(rank);
		int gap = ClampTier(difficulty) - rank;
		float shift = -rank * BAD_PIN_RANK_STEP;
		if (gap > 0)
			shift += gap * BAD_PIN_HARDER_STEP;
		return shift;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the character's Lockpicking XP, loaded or paid since (SCR_ChimeraCharacter.GetKnownSkillXp)
	static int GetKnownXp(SCR_ChimeraCharacter character)
	{
		if (!character)
			return 0;
		return character.GetKnownSkillXp(RL_SkillsCategory.LOCKPICKING);
	}
}
