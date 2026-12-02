//! Money amounts typed into the ATM, gang ATM and phone bank text fields
class RL_AmountText
{
	//------------------------------------------------------------------------------------------------
	//! The first run of digits, at most 9 of them; 0 when there are none or the text starts with a minus.
	//! Reforger 1.9.0.37 string.ToInt raised "Wrong parameter value" on ATM field text (2026-11-05), so only a
	//! non-empty digit string ever reaches ToInt.
	static int Parse(string text)
	{
		string digits = "";
		int len = text.Length();
		for (int i = 0; i < len; i++)
		{
			string c = text.Get(i);
			if ("0123456789".Contains(c))
			{
				if (digits.Length() >= 9)
					break;

				digits += c;
				continue;
			}

			if (!digits.IsEmpty())
				break;

			if (c == "-")
				return 0;
		}

		if (digits.IsEmpty())
			return 0;

		return digits.ToInt();
	}
}
