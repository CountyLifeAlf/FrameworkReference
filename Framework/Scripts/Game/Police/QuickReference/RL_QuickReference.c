// Cached access to the Quick Reference Guide (RL_QuickReferenceConfig). Loaded once per process, client only.
// Entries are addressed by their flat index (category order), which is what menu rows store.
// Two guides share this format and reader: the LVSO guide (MDT) and the Electronic Flight Board pilot's guide (phone
// app "Flight Board"). Use() picks the one every call below reads; only the active guide stays cached. The menu
// switches back to LVSO when it closes, so the MDT tile always reads the LVSO guide.
enum RL_EQrGuide
{
	LVSO,
	FLIGHT_BOARD
}

class RL_QrHit
{
	int m_iEntry;
	int m_iLookup;	// table row inside the entry, -1 for the entry itself

	void RL_QrHit(int entry, int lookup)
	{
		m_iEntry = entry;
		m_iLookup = lookup;
	}
}

class RL_QuickReference
{
	static const ResourceName CONFIG = "{E97D198BBD250F5C}Configs/QuickReference/RL_QuickReference.conf";
	static const ResourceName FLIGHT_BOARD_CONFIG = "{FB450559BA4AB300}Configs/FlightBoard/RL_FlightBoardGuide.conf";
	static const string LINK_LAWS = "laws";
	protected static const int SEARCH_LOOKUPS = 12;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string AMBER = "<color rgba=\"229,165,75,255\">";	// Flight Board accent
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";
	protected static const string MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";

	protected static ref RL_QuickReferenceConfig s_Config;
	protected static ref array<RL_QrEntry> s_aEntries;
	protected static ref array<int> s_aEntryCategory;
	protected static ref array<string> s_aSearchTitles;
	protected static ref array<string> s_aSearchAliases;
	protected static ref array<string> s_aSearchBodies;
	protected static RL_EQrGuide s_eGuide = RL_EQrGuide.LVSO;
	protected static RL_EQrGuide s_eLoadedGuide = RL_EQrGuide.LVSO;

	//------------------------------------------------------------------------------------------------
	//! Selects the guide the calls below read. Switching drops the cached guide; the next call loads the new one.
	static void Use(RL_EQrGuide guide)
	{
		s_eGuide = guide;
	}

	static RL_EQrGuide GetGuide()
	{
		return s_eGuide;
	}

	static ResourceName GetConfigOf(RL_EQrGuide guide)
	{
		if (guide == RL_EQrGuide.FLIGHT_BOARD)
			return FLIGHT_BOARD_CONFIG;
		return CONFIG;
	}

	protected static bool Load()
	{
		if (s_Config && s_eLoadedGuide == s_eGuide)
			return true;

		ResourceName config = GetConfigOf(s_eGuide);
		s_Config = SCR_ConfigHelperT<RL_QuickReferenceConfig>.GetConfigObject(config);
		s_eLoadedGuide = s_eGuide;
		if (!s_Config || !s_Config.GetCategories())
		{
			Print("[RL_QuickReference] Failed to load " + config, LogLevel.ERROR);
			s_Config = null;
			return false;
		}

		s_aEntries = {};
		s_aEntryCategory = {};
		s_aSearchTitles = {};
		s_aSearchAliases = {};
		s_aSearchBodies = {};
		foreach (int c, RL_QrCategory category : s_Config.GetCategories())
		{
			if (!category || !category.GetEntries())
				continue;
			foreach (RL_QrEntry entry : category.GetEntries())
			{
				if (!entry)
					continue;
				s_aEntries.Insert(entry);
				s_aEntryCategory.Insert(c);
				s_aSearchTitles.Insert(Lower(entry.GetTitle()));
				s_aSearchAliases.Insert(Lower(Join(entry.GetAliases(), " | ")));
				s_aSearchBodies.Insert(Lower(StripTokens(Join(entry.GetBody(), " "))));
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static array<ref RL_QrCategory> GetCategories()
	{
		if (!Load())
			return {};
		return s_Config.GetCategories();
	}

	static RL_QrCategory GetCategory(int index)
	{
		array<ref RL_QrCategory> categories = GetCategories();
		if (index < 0 || index >= categories.Count())
			return null;
		return categories[index];
	}

	static int GetEntryCount()
	{
		if (!Load())
			return 0;
		return s_aEntries.Count();
	}

	static RL_QrEntry GetEntry(int index)
	{
		if (!Load() || index < 0 || index >= s_aEntries.Count())
			return null;
		return s_aEntries[index];
	}

	static int GetEntryCategory(int index)
	{
		if (!Load() || index < 0 || index >= s_aEntryCategory.Count())
			return -1;
		return s_aEntryCategory[index];
	}

	// Flat indexes of a category's entries, in order.
	static array<int> GetEntriesIn(int category)
	{
		array<int> result = {};
		if (!Load())
			return result;
		foreach (int i, int entryCategory : s_aEntryCategory)
		{
			if (entryCategory == category)
				result.Insert(i);
		}
		return result;
	}

	static array<int> GetQuickCards()
	{
		array<int> result = {};
		if (!Load())
			return result;
		foreach (int i, RL_QrEntry entry : s_aEntries)
		{
			if (!entry.GetQuick().IsEmpty())
				result.Insert(i);
		}
		return result;
	}

	// Newest first; equal dates keep guide order.
	static array<int> GetRecent(int count)
	{
		array<int> order = {};
		if (!Load())
			return order;
		for (int i = 0; i < s_aEntries.Count(); i++)
		{
			order.Insert(i);
		}
		for (int i = 1; i < order.Count(); i++)
		{
			int value = order[i];
			int date = DateKey(s_aEntries[value].GetUpdated());
			int j = i - 1;
			while (j >= 0 && DateKey(s_aEntries[order[j]].GetUpdated()) < date)
			{
				order[j + 1] = order[j];
				j--;
			}
			order[j + 1] = value;
		}
		array<int> result = {};
		for (int i = 0; i < Math.Min(count, order.Count()); i++)
		{
			result.Insert(order[i]);
		}
		return result;
	}

	static string GetUpdated()
	{
		if (!Load())
			return "";
		return s_Config.GetUpdated();
	}

	//------------------------------------------------------------------------------------------------
	// Search: table rows whose first cell starts with the query (10-80, AMBER, Code Red), then titles,
	// then aliases, then body text.
	static array<ref RL_QrHit> Search(string text, int limit)
	{
		array<ref RL_QrHit> hits = {};
		string query = text.Trim();
		query.ToLower();
		if (query.IsEmpty() || !Load())
			return hits;

		if (query.Length() >= 2)
		{
			foreach (int i, RL_QrEntry entry : s_aEntries)
			{
				array<string> keys = entry.GetLookupKeys();
				if (!keys)
					continue;
				foreach (int k, string key : keys)
				{
					if (hits.Count() >= SEARCH_LOOKUPS)
						break;
					if (Lower(key).IndexOf(query) == 0)
						hits.Insert(new RL_QrHit(i, k));
				}
			}
		}

		array<int> added = {};
		AddMatches(hits, added, s_aSearchTitles, query, limit);
		AddMatches(hits, added, s_aSearchAliases, query, limit);
		AddMatches(hits, added, s_aSearchBodies, query, limit);
		return hits;
	}

	protected static void AddMatches(array<ref RL_QrHit> hits, array<int> added, array<string> haystacks, string query, int limit)
	{
		foreach (int i, string haystack : haystacks)
		{
			if (hits.Count() >= limit)
				return;
			if (added.Find(i) >= 0 || !haystack.Contains(query))
				continue;
			added.Insert(i);
			hits.Insert(new RL_QrHit(i, -1));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Formatting
	//------------------------------------------------------------------------------------------------
	// Stored text -> rich text.
	static string Render(string stored)
	{
		string text = stored;
		if (s_eGuide == RL_EQrGuide.FLIGHT_BOARD)
			text.Replace("[g]", AMBER);
		else
			text.Replace("[g]", GOLD);
		text.Replace("[m]", MUTED);
		text.Replace("[/]", END);
		text.Replace("[q]", "\"");
		return text;
	}

	// Stored text -> plain text (titles, rows).
	static string Plain(string stored)
	{
		string text = StripTokens(stored);
		text.Replace("[q]", "\"");
		return text;
	}

	static string RenderBody(RL_QrEntry entry)
	{
		if (!entry)
			return "";
		return Render(Join(entry.GetBody(), "\n"));
	}

	// "2026-10-13" -> "Oct 13, 2026"
	static string FormatDate(string iso)
	{
		if (iso.Length() < 10)
			return iso;
		int month = iso.Substring(5, 2).ToInt();
		if (month < 1 || month > 12)
			return iso;
		return string.Format("%1 %2, %3", MonthName(month), iso.Substring(8, 2).ToInt(), iso.Substring(0, 4));
	}

	// "2026-10-13" -> "Oct 13"
	static string FormatShortDate(string iso)
	{
		if (iso.Length() < 10)
			return iso;
		int month = iso.Substring(5, 2).ToInt();
		if (month < 1 || month > 12)
			return iso;
		return string.Format("%1 %2", MonthName(month), iso.Substring(8, 2).ToInt());
	}

	protected static string MonthName(int month)
	{
		return MONTHS.Substring((month - 1) * 3, 3);
	}

	// "2026-10-13" -> 20261013, so dates compare as numbers.
	protected static int DateKey(string iso)
	{
		string digits = iso;
		digits.Replace("-", "");
		return digits.ToInt();
	}

	protected static string StripTokens(string text)
	{
		string result = text;
		result.Replace("[g]", "");
		result.Replace("[m]", "");
		result.Replace("[/]", "");
		return result;
	}

	protected static string Lower(string text)
	{
		string result = text;
		result.ToLower();
		return result;
	}

	protected static string Join(array<string> lines, string separator)
	{
		string result;
		if (!lines)
			return result;
		foreach (int i, string line : lines)
		{
			if (i > 0)
				result += separator;
			result += line;
		}
		return result;
	}
}
