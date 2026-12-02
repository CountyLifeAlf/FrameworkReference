enum RL_EContactSource
{
	MANUAL = 0,
	PHYSICAL = 1,
	TEXT = 2
}

// Validation shared by the contact name prompt, renames and loading saved contacts.
// Contact names never leave the local client, so this is the only gate they pass through.
class RL_ContactNameUtils
{
	static const int MAX_NAME_LENGTH = 32;
	static const int MAX_ID_LENGTH = 16;
	protected static const string DIGITS = "0123456789";
	// Separator used in the saved file, nametag/text markup and format specifiers
	protected static const string STRIPPED_CHARS = "|<>%\\\"\n\r\t";

	static bool IsValidCharacterId(string characterId)
	{
		int length = characterId.Length();
		if (length < 1 || length > MAX_ID_LENGTH)
			return false;

		for (int i = 0; i < length; i++)
		{
			if (DIGITS.IndexOf(characterId.Get(i)) == -1)
				return false;
		}

		return true;
	}

	static bool IsValidSource(int source)
	{
		return source == RL_EContactSource.MANUAL || source == RL_EContactSource.PHYSICAL || source == RL_EContactSource.TEXT;
	}

	static bool Validate(string input, out string output, out string reason)
	{
		output = string.Empty;
		reason = string.Empty;

		string name = string.Empty;
		int inputLength = input.Length();
		for (int i = 0; i < inputLength; i++)
		{
			string ch = input.Get(i);
			if (STRIPPED_CHARS.IndexOf(ch) != -1)
				continue;
			name += ch;
		}
		name = name.Trim();

		if (name.IsEmpty())
		{
			reason = "Enter a name";
			return false;
		}

		if (name.Length() > MAX_NAME_LENGTH)
		{
			reason = string.Format("Name must be %1 characters or less", MAX_NAME_LENGTH);
			return false;
		}

		string filtered;
		if (SCR_ProfaneFilter.ReplaceProfanities(name, filtered))
		{
			reason = "That name isn't allowed";
			return false;
		}

		output = name;
		return true;
	}
}
