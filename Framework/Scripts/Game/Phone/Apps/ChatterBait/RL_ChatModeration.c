//! Outgoing chat rules, moved unchanged from the modded SCR_ChatPanel so the Chatter-Bait app can use them.
class RL_ChatModeration
{
	protected static ref array<string> s_aBlockedWords = {
		"BanWorld",
	};

	protected static ref array<string> s_aWordReplacements = {
		"admin", "federal agent",
		"moderator", "federal agent",
		" vdm", " reckless driving",
		"metagame", "psychic information",
		"failrp", "acting unusual",
		" rdm", " murder",
		"combat log", "vanished",
		"exploiting", "acting weird",
		"respawn", "catch a train",
		"dupe", "magic",
		"cheat", "acting sus",
		"roleplay", "act normal",
		"noob", "new citizen",
		"server", "town",
		" erp ", " sus ",
		"summit", "who",
		" elan", "who"
	};

	static bool ContainsBlockedWord(string message)
	{
		if (message.IsEmpty() || !s_aBlockedWords)
			return false;

		message.ToLower();
		foreach (string blockedWord : s_aBlockedWords)
		{
			if (message.Contains(blockedWord))
				return true;
		}

		return false;
	}

	static string ApplyWordReplacements(string message)
	{
		if (message.IsEmpty() || !s_aWordReplacements)
			return message;

		message.ToLower();
		for (int i = 0; i < s_aWordReplacements.Count() - 1; i += 2)
		{
			message.Replace(s_aWordReplacements[i], s_aWordReplacements[i + 1]);
		}

		return message;
	}

	static bool IsMessageBlocked(string message)
	{
		if (message.IsEmpty())
			return true;

		if (ContainsBlockedWord(message))
			return true;

		string filteredMessage;
		if (SCR_ProfaneFilter.ReplaceProfanities(message, filteredMessage))
			return true;

		return false;
	}
}
