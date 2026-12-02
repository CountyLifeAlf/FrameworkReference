// Cached access to the crime list / Code of Laws (RL_CrimeConfig). Loaded once per process; used by the arrest
// menu, law browser, warrants and the server-side charge checks.
class RL_CrimeLaws
{
	static const ResourceName CONFIG = "{D4CF1BBD194B8D4B}Configs/Crime/RL_CrimeConfig.conf";
	// Warrant issued when someone leaves jail early: Prison Escape in The First Degree.
	// Ids never change (generator keeps them, even when the statute moves to another section), so a constant is safe.
	static const int JAIL_ESCAPE_CRIME_ID = 267;

	protected static ref RL_CrimeConfig s_Config;
	protected static ref map<int, RL_CrimeData> s_mById;
	protected static ref array<RL_CrimeData> s_aStatutes;
	protected static ref array<string> s_aSearchTitles;
	protected static ref array<string> s_aSearchText;

	protected static bool Load()
	{
		if (s_Config)
			return true;

		s_Config = SCR_ConfigHelperT<RL_CrimeConfig>.GetConfigObject(CONFIG);
		if (!s_Config || !s_Config.GetCrimeList())
		{
			Print("[RL_CrimeLaws] Failed to load " + CONFIG, LogLevel.ERROR);
			s_Config = null;
			return false;
		}

		s_mById = new map<int, RL_CrimeData>();
		s_aStatutes = {};
		s_aSearchTitles = {};
		s_aSearchText = {};
		foreach (RL_CrimeData crime : s_Config.GetCrimeList())
		{
			if (!crime)
				continue;
			s_mById.Set(crime.GetCrimeId(), crime);
			if (!crime.IsStatute())
				continue;

			s_aStatutes.Insert(crime);
			string title = crime.GetTitle();
			title.ToLower();
			s_aSearchTitles.Insert(title);
			string text = crime.GetDefinition();
			text.ToLower();
			s_aSearchText.Insert(text);
		}
		return true;
	}

	static RL_CrimeConfig GetConfig()
	{
		if (!Load())
			return null;
		return s_Config;
	}

	// Any crime including Legacy ones (old warrants).
	static RL_CrimeData GetById(int id)
	{
		if (!Load())
			return null;
		return s_mById.Get(id);
	}

	// Current statutes in chapter order (no Legacy).
	static array<RL_CrimeData> GetStatutes()
	{
		if (!Load())
			return {};
		return s_aStatutes;
	}

	static array<RL_CrimeData> GetStatutesInChapter(int chapter)
	{
		array<RL_CrimeData> result = {};
		foreach (RL_CrimeData crime : GetStatutes())
		{
			if (crime.GetChapter() == chapter)
				result.Insert(crime);
		}
		return result;
	}

	static array<RL_CrimeData> GetLegacy()
	{
		array<RL_CrimeData> result = {};
		if (!Load())
			return result;
		foreach (RL_CrimeData crime : s_Config.GetCrimeList())
		{
			if (crime && crime.IsLegacy())
				result.Insert(crime);
		}
		return result;
	}

	static array<ref RL_LawChapter> GetChapters()
	{
		if (!Load() || !s_Config.GetChapters())
			return {};
		return s_Config.GetChapters();
	}

	static RL_LawChapter GetChapter(int number)
	{
		foreach (RL_LawChapter chapter : GetChapters())
		{
			if (chapter.GetNumber() == number)
				return chapter;
		}
		return null;
	}

	static array<ref RL_LawDefinition> GetDefinitions()
	{
		if (!Load() || !s_Config.GetDefinitions())
			return {};
		return s_Config.GetDefinitions();
	}

	static array<ref RL_LawBoardSection> GetBoard()
	{
		if (!Load() || !s_Config.GetBoard())
			return {};
		return s_Config.GetBoard();
	}

	// Ranked search over current statutes: code, title prefix, title words, then definition text.
	static array<RL_CrimeData> Search(string query, int maxResults = 6)
	{
		array<RL_CrimeData> result = {};
		if (!Load())
			return result;

		string q = query.Trim();
		q.ToLower();
		if (q.IsEmpty())
			return result;

		array<string> words = {};
		q.Split(" ", words, true);

		array<int> scores = {};
		array<RL_CrimeData> matches = {};
		foreach (int i, RL_CrimeData crime : s_aStatutes)
		{
			string title = s_aSearchTitles[i];
			int score = 0;
			if (crime.GetCode() == q)
				score = 100;
			else if (title.StartsWith(q))
				score = 80;
			else if (title.Contains(q))
				score = 60;
			else if (ContainsAll(title, words))
				score = 50;
			else if (s_aSearchText[i].Contains(q))
				score = 20;

			if (score == 0)
				continue;

			// Insertion sort keeps chapter order within equal scores.
			int at = matches.Count();
			while (at > 0 && scores[at - 1] < score)
				at--;
			scores.InsertAt(score, at);
			matches.InsertAt(crime, at);
		}

		for (int i = 0; i < matches.Count() && i < maxResults; i++)
		{
			result.Insert(matches[i]);
		}
		return result;
	}

	protected static bool ContainsAll(string text, array<string> words)
	{
		if (words.IsEmpty())
			return false;
		foreach (string word : words)
		{
			if (!text.Contains(word))
				return false;
		}
		return true;
	}

	// "Fleeing and eluding - Class 1 Felony - 10 MIN / 20 MAX[ - REQUIRES JUDGE]". The range follows the charge type;
	// typedTitle also names it ("Attempted Fleeing and eluding - ...").
	static string FormatSentenceLine(RL_CrimeData crime, RL_EChargeType chargeType = RL_EChargeType.GENERIC, bool typedTitle = false)
	{
		if (!crime)
			return "";
		if (!crime.IsStatute())
			return crime.GetTitle();

		string title = crime.GetTitle();
		if (typedTitle)
			title = RL_ChargeTypes.FormatTitle(crime, chargeType);
		string line = string.Format("%1 - %2 - %3", title, crime.GetClass(), FormatRange(crime, chargeType));
		string tag = GetJudgeTag(crime);
		if (!tag.IsEmpty())
			line += " - " + tag;
		return line;
	}

	// Warrant lists: "3-19 Prison Escape in The First Degree", or "Prison Break (legacy)" for old-code warrants.
	static string FormatWarrantCrime(int crimeId)
	{
		RL_CrimeData crime = GetById(crimeId);
		if (!crime)
			return string.Format("Crime #%1", crimeId);
		if (crime.IsStatute())
			return crime.GetCode() + "  " + crime.GetTitle();
		return crime.GetTitle() + " (legacy)";
	}

	static string FormatRange(RL_CrimeData crime, RL_EChargeType chargeType = RL_EChargeType.GENERIC)
	{
		if (crime.GetMaxMonths() < 1)
			return "FINE ONLY";
		return string.Format("%1 MIN / %2 MAX", RL_ChargeTypes.GetBaseMonths(crime, chargeType), RL_ChargeTypes.GetMaxMonths(crime, chargeType));
	}

	static string GetJudgeTag(RL_CrimeData crime)
	{
		switch (crime.GetJudgeRule())
		{
			case RL_ECrimeJudgeRule.REQUIRES: return "REQUIRES JUDGE";
			case RL_ECrimeJudgeRule.ONLY: return "JUDGE ONLY";
			case RL_ECrimeJudgeRule.FOR_MAX: return "JUDGE FOR MAX";
		}
		return "";
	}

	static bool NeedsJudge(RL_CrimeData crime)
	{
		RL_ECrimeJudgeRule rule = crime.GetJudgeRule();
		return rule == RL_ECrimeJudgeRule.REQUIRES || rule == RL_ECrimeJudgeRule.ONLY;
	}
}

// Who may ticket/jail and up to what. Built from RL_CrimeConfig.m_aChargePermissions; the highest cap wins
// when several rules match.
class RL_ChargePermission
{
	int m_iMaxJailMonths;
	bool m_bJudgeAuthority;
	string m_sReportTitle;
}

class RL_ChargeRules
{
	static const int MAX_NOTES_LENGTH = 2000;
	static const float CHARGE_COOLDOWN_SECONDS = 3.0;

	// Null = this character may not charge anyone.
	static RL_ChargePermission GetPermission(SCR_ChimeraCharacter character)
	{
		if (!character)
			return null;
		return GetPermissionFor(character.GetCurrentFaction(), character.GetCurrentFactionRank(), character.GetCurrentFactionDept(), character.GetCurrentFactionType());
	}

	static RL_ChargePermission GetPermissionFor(string faction, int rank, int dept, int type)
	{
		if (faction.IsEmpty())
			return null;

		RL_CrimeConfig config = RL_CrimeLaws.GetConfig();
		if (!config || !config.GetChargePermissions())
			return null;

		RL_ChargePermission best;
		foreach (RL_ChargePermissionRule rule : config.GetChargePermissions())
		{
			if (!rule || !rule.Matches(faction, rank, dept, type))
				continue;

			if (!best)
				best = new RL_ChargePermission();

			if (rule.GetMaxJailMonths() > best.m_iMaxJailMonths)
				best.m_iMaxJailMonths = rule.GetMaxJailMonths();
			if (rule.HasJudgeAuthority())
				best.m_bJudgeAuthority = true;
			if (best.m_sReportTitle.IsEmpty())
				best.m_sReportTitle = rule.GetReportTitle();
		}
		return best;
	}

	static bool CanCharge(SCR_ChimeraCharacter character)
	{
		return GetPermission(character) != null;
	}

	// "" when the charge is allowed, otherwise the reason shown to the officer. Shared by the menu and the
	// server RPCs; the server result is the one that counts.
	static string Validate(SCR_ChimeraCharacter officer, RL_CrimeData crime, int ticketAmount, int jailMonths, string notes)
	{
		RL_ChargePermission permission = GetPermission(officer);
		if (!permission)
			return "You are not authorised to charge.";

		if (!crime || !crime.IsStatute())
			return "Select a charge from the Code of Laws.";

		if (RL_CrimeLaws.NeedsJudge(crime) && !permission.m_bJudgeAuthority)
			return string.Format("%1 requires a Justice.", crime.GetTitle());

		if (ticketAmount < 0 || jailMonths < 0)
			return "Ticket and jail time cannot be negative.";

		if (ticketAmount < 1 && jailMonths < 1)
			return "Ticket or jail must be greater than 0.";

		if (jailMonths > permission.m_iMaxJailMonths)
			return string.Format("Your limit is %1 months - a Justice is needed above that.", permission.m_iMaxJailMonths);

		int maxTicket = GetMaxTicket(crime);
		if (ticketAmount > maxTicket)
		{
			if (maxTicket < 1)
				return string.Format("%1 has no fine.", crime.GetTitle());
			return string.Format("Ticket cannot be more than $%1 for %2.", RL_Utils.FormatMoney(maxTicket, false), crime.GetTitle());
		}

		if (notes.Length() > MAX_NOTES_LENGTH)
			return string.Format("The arrest report is too long (max %1 characters).", MAX_NOTES_LENGTH);

		return "";
	}

	// Aggravating circumstances can double a fine, so allow up to twice the listed amount.
	static int GetMaxTicket(RL_CrimeData crime)
	{
		return crime.GetFine() * 2;
	}
}

// Charge types from the Code of Laws "Charge Types" board. The arrest RPC sends the value, so only append.
enum RL_EChargeType
{
	GENERIC,
	ATTEMPTED,
	ACCESSORY,
	CONSPIRACY,
	SOLICITATION
}

// Each charge type is a percentage of the statute's base, max and plea months (Generic and Accessory are the full
// punishment). The fine is not scaled. Results round to the nearest month, halves up, like the portal's plea months.
class RL_ChargeTypes
{
	static bool IsValid(int chargeType)
	{
		return chargeType >= RL_EChargeType.GENERIC && chargeType <= RL_EChargeType.SOLICITATION;
	}

	static string GetName(RL_EChargeType chargeType)
	{
		switch (chargeType)
		{
			case RL_EChargeType.ATTEMPTED: return "Attempted";
			case RL_EChargeType.ACCESSORY: return "Accessory";
			case RL_EChargeType.CONSPIRACY: return "Conspiracy";
			case RL_EChargeType.SOLICITATION: return "Solicitation";
		}
		return "Generic";
	}

	static int GetBasePercent(RL_EChargeType chargeType)
	{
		switch (chargeType)
		{
			case RL_EChargeType.ATTEMPTED: return 60;
			case RL_EChargeType.CONSPIRACY: return 50;
			case RL_EChargeType.SOLICITATION: return 70;
		}
		return 100;
	}

	static int GetMaxPercent(RL_EChargeType chargeType)
	{
		switch (chargeType)
		{
			case RL_EChargeType.ATTEMPTED: return 80;
			case RL_EChargeType.CONSPIRACY: return 60;
			case RL_EChargeType.SOLICITATION: return 80;
		}
		return 100;
	}

	static int GetPleaPercent(RL_EChargeType chargeType)
	{
		switch (chargeType)
		{
			case RL_EChargeType.ATTEMPTED: return 40;
			case RL_EChargeType.CONSPIRACY: return 30;
			case RL_EChargeType.SOLICITATION: return 50;
		}
		return 100;
	}

	static bool IsFullPunishment(RL_EChargeType chargeType)
	{
		return GetBasePercent(chargeType) == 100 && GetMaxPercent(chargeType) == 100 && GetPleaPercent(chargeType) == 100;
	}

	// 0 stays 0 and -1 (no plea) stays -1.
	static int Scale(int months, int percent)
	{
		if (months <= 0)
			return months;
		return (months * percent + 50) / 100;
	}

	static int GetBaseMonths(RL_CrimeData crime, RL_EChargeType chargeType)
	{
		return Scale(crime.GetBaseMonths(), GetBasePercent(chargeType));
	}

	static int GetMaxMonths(RL_CrimeData crime, RL_EChargeType chargeType)
	{
		return Scale(crime.GetMaxMonths(), GetMaxPercent(chargeType));
	}

	static int GetPleaMonths(RL_CrimeData crime, RL_EChargeType chargeType)
	{
		return Scale(crime.GetPleaMonths(), GetPleaPercent(chargeType));
	}

	// The charge as it is filed: "Attempted Robbery", "Conspiracy to Commit Robbery". Generic keeps the statute title.
	static string FormatTitle(RL_CrimeData crime, RL_EChargeType chargeType)
	{
		string title = crime.GetTitle();
		switch (chargeType)
		{
			case RL_EChargeType.ATTEMPTED: return "Attempted " + title;
			case RL_EChargeType.ACCESSORY: return "Accessory to " + title;
			case RL_EChargeType.CONSPIRACY: return "Conspiracy to Commit " + title;
			case RL_EChargeType.SOLICITATION: return "Solicitation to Commit " + title;
		}
		return title;
	}

	// "Attempted: 60% of base, 80% of max, 40% of plea" / "Accessory: full punishment"
	static string FormatRule(RL_EChargeType chargeType)
	{
		if (IsFullPunishment(chargeType))
			return GetName(chargeType) + ": full punishment";
		return GetName(chargeType) + ": " + GetBasePercent(chargeType) + "% of base, " + GetMaxPercent(chargeType) + "% of max, "
			+ GetPleaPercent(chargeType) + "% of plea";
	}

	// Dropdown items in enum order, so the item index is the charge type.
	static void FillSelector(SCR_ComboBoxComponent selector, RL_EChargeType selected = RL_EChargeType.GENERIC)
	{
		if (!selector)
			return;
		selector.ClearAll();
		for (int i = RL_EChargeType.GENERIC; i <= RL_EChargeType.SOLICITATION; i++)
		{
			selector.AddItem(GetName(i));
		}
		selector.SetCurrentItem(selected);
	}
}
