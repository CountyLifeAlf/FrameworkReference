//! What a forged ID may say. Used by the forge dialog for feedback and again by the server, which
//! never trusts the dialog. Names follow character creation (two words, 2-32 chars, no profanity);
//! the DL number is 1-9 digits, or blank for a random fake one. The DOB is not chosen: cards derive it from the number.
class RL_IdForgeryRules
{
	static const string PERK_ID = "REBEL_CONTACT";
	static const int NAME_MIN = 2;
	static const int NAME_MAX = 32;
	//! 9 digits keeps ToInt inside int range
	static const int CARD_NUMBER_MAX = 9;
	// Markup, format specifiers, the licence separator and whitespace other than single spaces
	protected static const string FORBIDDEN_NAME_CHARS = "|<>%\\\"\n\r\t,/";
	protected static const string DIGITS = "0123456789";

	//------------------------------------------------------------------------------------------------
	static bool CanForge(SCR_ChimeraCharacter character)
	{
		return character && character.GetActivePerkTier(PERK_ID) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! One name part: trimmed, one word, NAME_MIN..NAME_MAX, first letter capitalised
	static bool ValidateNamePart(string input, string label, out string output, out string reason)
	{
		output = input.Trim();
		reason = string.Empty;
		int length = output.Length();
		if (length < NAME_MIN || length > NAME_MAX)
		{
			reason = string.Format("%1 must be %2-%3 characters", label, NAME_MIN, NAME_MAX);
			return false;
		}
		for (int i = 0; i < length; i++)
		{
			string ch = output.Get(i);
			if (ch == " " || FORBIDDEN_NAME_CHARS.IndexOf(ch) != -1)
			{
				reason = string.Format("%1 must be a single word without symbols", label);
				return false;
			}
		}
		string first = output.Substring(0, 1);
		first.ToUpper();
		output = first + output.Substring(1, length - 1);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidateName(string firstInput, string lastInput, out string firstName, out string lastName, out string reason)
	{
		if (!ValidateNamePart(firstInput, "First name", firstName, reason)) return false;
		if (!ValidateNamePart(lastInput, "Last name", lastName, reason)) return false;
		string filtered;
		if (SCR_ProfaneFilter.ReplaceProfanities(firstName + " " + lastName, filtered))
		{
			reason = "That name isn't allowed";
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Typed DL number: 1-CARD_NUMBER_MAX digits, leading zeros dropped. Blank -> random fake number.
	static bool ValidateCardNumber(string input, out string output, out string reason)
	{
		output = string.Empty;
		reason = string.Empty;
		string number = input.Trim();
		if (number.IsEmpty())
		{
			output = RL_IdCardUtils.RandomFakeCardNumber();
			return true;
		}
		if (number.Length() > CARD_NUMBER_MAX || !IsDigits(number) || number.ToInt() <= 0)
		{
			reason = string.Format("DL number must be 1-%1 digits (or blank)", CARD_NUMBER_MAX);
			return false;
		}
		output = number.ToInt().ToString();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Licence CSV -> CSV of known licence types, each once, in enum order. Unknown values are dropped.
	static string NormalizeLicenses(string input)
	{
		array<string> values = {};
		input.Split(",", values, true);
		array<int> wanted = {};
		foreach (string value : values)
		{
			if (value.Length() > 2 || !IsDigits(value)) continue;
			wanted.Insert(value.ToInt());
		}

		string output;
		array<int> allTypes = {};
		GetLicenseTypes(allTypes);
		foreach (int type : allTypes)
		{
			if (wanted.Find(type) == -1) continue;
			if (!output.IsEmpty()) output += ",";
			output += type.ToString();
		}
		return output;
	}

	//------------------------------------------------------------------------------------------------
	static void GetLicenseTypes(notnull array<int> types)
	{
		types.Clear();
		array<int> values = {};
		SCR_Enum.GetEnumValues(ELicenseType, values);
		foreach (int value : values)
		{
			if (value > 0) types.Insert(value);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsDigits(string text)
	{
		int length = text.Length();
		if (length == 0) return false;
		for (int i = 0; i < length; i++)
		{
			if (DIGITS.IndexOf(text.Get(i)) == -1) return false;
		}
		return true;
	}
}
