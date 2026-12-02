//! Halloween haunted house event settings. Loaded by RL_HauntedHouseHelper from the
//! config referenced on the doorbell's RL_HauntedDoorbellComponent. Edit the .conf, not this file.
[BaseContainerProps(configRoot: true)]
class RL_HauntedHouseConfig
{
	[Attribute("0", UIWidgets.CheckBox, "Master switch. While off, nobody can knock and admins cannot open the house. Requires a restart to change.")]
	bool m_bEnabled;

	[Attribute("0", UIWidgets.CheckBox, "Open the house when the server starts. Otherwise a level 3+ admin opens it at the door.")]
	bool m_bOpenOnStartup;

	[Attribute("1", UIWidgets.CheckBox, "Each account may knock once per server restart. Untick only for testing.")]
	bool m_bOncePerRestart;

	[Attribute("1", UIWidgets.CheckBox, "Each account may escape the maze (and get the reward) once per server restart, even with the knock limit off. Untick only for testing.")]
	bool m_bOneEscapePerRestart;

	[Attribute("10", UIWidgets.Slider, "Chance (percent) that knocking kills the player", "0 100 1")]
	int m_iKillChancePercent;

	[Attribute("20", UIWidgets.Slider, "Chance (percent) that knocking knocks the player out (dehydration-style blackout + ragdoll). The rest of the 100 sends them into the maze.", "0 100 1")]
	int m_iKnockoutChancePercent;

	[Attribute("1600", UIWidgets.EditBox, "Delay (ms) after the knock sound starts before the voice answers. Keep it at least as long as the knock sound.")]
	int m_iKnockSoundMs;

	[Attribute("3000", UIWidgets.EditBox, "Delay (ms) between the voice starting and the kill/knockout/teleport")]
	int m_iOutcomeDelayMs;

	[Attribute("10000", UIWidgets.EditBox, "How long (ms) the door stays busy after a knock so knocks and voices do not overlap")]
	int m_iDoorbellBusyMs;

	[Attribute("4", UIWidgets.EditBox, "Max distance (m) between the player and the doorbell/door, checked on the server")]
	float m_fInteractDistance;

	[Attribute("600", UIWidgets.EditBox, "Maze time limit in seconds")]
	int m_iMazeDurationSeconds;

	[Attribute("60", UIWidgets.EditBox, "Warn the player when this many seconds remain (0 = no warning)")]
	int m_iWarningSecondsRemaining;

	[Attribute("1500", UIWidgets.EditBox, "Delay (ms) after a teleport before the server checks the player arrived")]
	int m_iArrivalCheckDelayMs;

	[Attribute("6", UIWidgets.EditBox, "Max distance (m) from the destination that counts as arrived")]
	float m_fArrivalTolerance;

	[Attribute("3", UIWidgets.EditBox, "Teleport attempts before the step is treated as failed")]
	int m_iTeleportAttempts;

	[Attribute("10", UIWidgets.EditBox, "Hard cap on the total number of items granted per escape (paired items included)")]
	int m_iMaxRewardItems;

	[Attribute("SOUND_HAUNTED_KNOCK", UIWidgets.EditBox, "commonSounds event played at the door when the player knocks")]
	string m_sKnockSound;

	[Attribute("SOUND_HAUNTED_ENTRY", UIWidgets.EditBox, "commonSounds event played at the doorbell when the player is let in")]
	string m_sEntryVoice;

	[Attribute("SOUND_HAUNTED_LETHAL", UIWidgets.EditBox, "commonSounds event played at the doorbell when the player is killed")]
	string m_sLethalVoice;

	[Attribute("SOUND_HAUNTED_LETHAL", UIWidgets.EditBox, "commonSounds event played at the doorbell when the player is knocked out")]
	string m_sKnockoutVoice;

	[Attribute("SOUND_HAUNTED_TELEPORT", UIWidgets.EditBox, "commonSounds event played for the player after each teleport")]
	string m_sTeleportSound;

	[Attribute("SOUND_HAUNTED_MAZEMUSIC", UIWidgets.EditBox, "Looping commonSounds event played for the player while in the maze")]
	string m_sMazeMusic;

	[Attribute("SOUND_HAUNTED_MAZEFAIL", UIWidgets.EditBox, "commonSounds event played for the player after a timeout or give-up")]
	string m_sMazeFailVoice;

	[Attribute("SOUND_HAUNTED_MAZECOMPLETE", UIWidgets.EditBox, "commonSounds event played for the player after escaping")]
	string m_sMazeCompleteVoice;

	[Attribute("2000", UIWidgets.EditBox, "Delay (ms) after the escape arrival is confirmed before the completion voice plays, so the teleport sound finishes first")]
	int m_iCompleteVoiceDelayMs;

	[Attribute(desc: "Reward pools. Each pool rolls its chance once per escape, then picks items from its entries by weight.")]
	ref array<ref RL_HauntedLootPool> m_aLootPools;

	//! Returns an empty string when valid, otherwise the first problem found.
	string Validate()
	{
		if (m_iKillChancePercent < 0 || m_iKnockoutChancePercent < 0) return "chances must not be negative";
		if (m_iKillChancePercent + m_iKnockoutChancePercent > 100) return "kill + knockout chance must not exceed 100";
		if (m_iKnockSoundMs < 0 || m_iOutcomeDelayMs < 0 || m_iDoorbellBusyMs < 0 || m_iCompleteVoiceDelayMs < 0) return "delays must not be negative";
		if (m_fInteractDistance <= 0) return "interact distance must be positive";
		if (m_iMazeDurationSeconds <= 0) return "maze duration must be positive";
		if (m_iWarningSecondsRemaining < 0 || m_iWarningSecondsRemaining >= m_iMazeDurationSeconds) return "warning must be 0 or less than the maze duration";
		if (m_iArrivalCheckDelayMs <= 0 || m_fArrivalTolerance <= 0 || m_iTeleportAttempts <= 0) return "teleport settings must be positive";
		if (m_iMaxRewardItems <= 0) return "max reward items must be positive";
		if (!m_aLootPools || m_aLootPools.IsEmpty()) return "no loot pools";

		foreach (int i, RL_HauntedLootPool pool : m_aLootPools)
		{
			if (!pool) return "loot pool " + i + " is empty";
			string poolError = pool.Validate();
			if (!poolError.IsEmpty()) return "loot pool '" + pool.m_sName + "': " + poolError;
		}
		return string.Empty;
	}
}

[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sName")]
class RL_HauntedLootPool
{
	[Attribute("Pool", UIWidgets.EditBox, "Name used in logs")]
	string m_sName;

	[Attribute("100", UIWidgets.Slider, "Chance (percent) this pool awards anything on an escape", "0 100 1")]
	int m_iChancePercent;

	[Attribute("1", UIWidgets.EditBox, "How many different entries to pick when the pool hits")]
	int m_iPicks;

	[Attribute(desc: "Entries picked by weight. Weight 2 is twice as likely as weight 1.")]
	ref array<ref RL_HauntedLootEntry> m_aEntries;

	string Validate()
	{
		if (m_iChancePercent < 0 || m_iChancePercent > 100) return "chance must be 0-100";
		if (m_iPicks < 1) return "picks must be at least 1";
		if (!m_aEntries || m_aEntries.IsEmpty()) return "no entries";

		foreach (int i, RL_HauntedLootEntry entry : m_aEntries)
		{
			if (!entry) return "entry " + i + " is empty";
			string entryError = entry.Validate();
			if (!entryError.IsEmpty()) return "entry " + i + ": " + entryError;
		}
		return string.Empty;
	}
}

[BaseContainerProps(), SCR_BaseContainerResourceTitleField("m_Prefab")]
class RL_HauntedLootEntry
{
	[Attribute(desc: "Item prefab", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_Prefab;

	[Attribute("1", UIWidgets.EditBox, "Relative weight inside the pool")]
	int m_iWeight;

	[Attribute("1", UIWidgets.EditBox, "Minimum quantity")]
	int m_iMinCount;

	[Attribute("1", UIWidgets.EditBox, "Maximum quantity")]
	int m_iMaxCount;

	[Attribute(desc: "Optional paired prefab (e.g. magazine for a gun)", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et")]
	ResourceName m_PairedPrefab;

	[Attribute("0", UIWidgets.EditBox, "Minimum paired quantity per main item")]
	int m_iPairedMinCount;

	[Attribute("0", UIWidgets.EditBox, "Maximum paired quantity per main item")]
	int m_iPairedMaxCount;

	string Validate()
	{
		if (m_Prefab.IsEmpty()) return "no prefab";
		Resource resource = Resource.Load(m_Prefab);
		if (!resource || !resource.IsValid()) return "prefab does not load: " + m_Prefab;
		if (m_iWeight < 1) return "weight must be at least 1";
		if (m_iMinCount < 1 || m_iMaxCount < m_iMinCount) return "count range invalid";

		if (m_PairedPrefab.IsEmpty()) return string.Empty;
		Resource paired = Resource.Load(m_PairedPrefab);
		if (!paired || !paired.IsValid()) return "paired prefab does not load: " + m_PairedPrefab;
		if (m_iPairedMinCount < 0 || m_iPairedMaxCount < m_iPairedMinCount) return "paired count range invalid";
		return string.Empty;
	}
}
