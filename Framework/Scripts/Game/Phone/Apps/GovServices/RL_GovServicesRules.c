//! Government Services phone app: the Code of Laws reader and requests that ping every on-duty Government employee
//! (IsGovernment) through the dispatch system (job type "gov"; no map marker). The request is built from dropdowns
//! like the arrest report builder; the server rebuilds the message from the indexes, so the client never sends text
//! other than the optional note.
class RL_GovServicesRules
{
	static const string DISPATCH_TYPE = "gov";
	static const string NOTIFY_TITLE = "GOVERNMENT SERVICES";
	static const int MAX_NOTE = 120;
	static const int REQUEST_COOLDOWN_MS = 120000;
	//! Seconds an unanswered request stays in the government Dispatch list.
	static const int AUTO_RESOLVE_S = 1800;

	// Dropdown tables. Index 0 is always the "Select..." placeholder; append only (indexes go over RPC).
	protected static const ref array<string> TYPES = {
		"Select...",
		"Mediate a sale",
		"Title transfer (house / vehicle)",
		"Request a judge",
		"Court hearing",
		"Request a prosecutor",
		"Request a public defender",
		"Notary / document signing",
		"General question"
	};
	//! Short dispatch category per type (shown in the government Dispatch list).
	protected static const ref array<string> CATEGORIES = {
		"", "Sale Mediation", "Title Transfer", "Judge", "Court Hearing", "Prosecutor", "Public Defender", "Notary", "General"
	};
	protected static const ref array<string> ABOUT = {
		"Select...", "A vehicle", "A house", "Items / goods", "A criminal case", "A civil dispute", "A business", "Something else"
	};
	protected static const ref array<string> WHEN = {
		"Select...", "Right now", "Within 15 minutes", "Within the hour", "Whenever someone is free"
	};
	protected static const ref array<string> WHERE = {
		"Select...", "Where I am now", "At the courthouse", "At the DMV / title office", "At the police station", "Somewhere else (see note)"
	};
	protected static const ref array<string> PEOPLE = {
		"Select...", "Just me", "2 people", "3 - 4 people", "5 or more"
	};

	//------------------------------------------------------------------------------------------------
	//! On-duty Government employees, as the event manager replicates it (same as the police / LVFR counts).
	static int GetOnlineCount()
	{
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if (!eventManager) return 0;
		return eventManager.GetGovernmentOnlineCount();
	}

	//------------------------------------------------------------------------------------------------
	static array<string> GetTypes() { return TYPES; }
	static array<string> GetAbout() { return ABOUT; }
	static array<string> GetWhen() { return WHEN; }
	static array<string> GetWhere() { return WHERE; }
	static array<string> GetPeople() { return PEOPLE; }

	//------------------------------------------------------------------------------------------------
	//! A real choice (not the placeholder) in table.
	static bool IsChoice(notnull array<string> table, int index)
	{
		return index > 0 && index < table.Count();
	}

	//------------------------------------------------------------------------------------------------
	static string Category(int type)
	{
		if (!IsChoice(TYPES, type)) return "General";
		return CATEGORIES[type];
	}

	//------------------------------------------------------------------------------------------------
	//! "Request a judge" -> "Judge request"; the notification and dispatch title.
	static string Title(int type)
	{
		return Category(type) + " request";
	}

	//------------------------------------------------------------------------------------------------
	//! Empty when the indexes and note can be sent, otherwise why not.
	static string GetProblem(int type, int about, int when, int where, int people, string note)
	{
		if (!IsChoice(TYPES, type)) return "Choose what you need.";
		if (!IsChoice(ABOUT, about)) return "Choose what it's about.";
		if (!IsChoice(WHEN, when)) return "Choose when you need someone.";
		if (!IsChoice(WHERE, where)) return "Choose where to meet.";
		if (!IsChoice(PEOPLE, people)) return "Choose how many people are involved.";

		string cleaned = RL_MarketplaceRules.Clean(note, 100000);
		if (cleaned.Length() > MAX_NOTE) return "The note is too long (" + cleaned.Length() + "/" + MAX_NOTE + ").";
		if (!cleaned.IsEmpty() && RL_ChatModeration.IsMessageBlocked(cleaned)) return "Your note has words that aren't allowed.";
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! The request as government employees read it; the app previews the same text. Unchosen parts show as [...].
	static string BuildMessage(int type, int about, int when, int where, int people, string note, string callerName, string callerId)
	{
		string text = Pick(TYPES, type, "[what you need]");
		text += "\nAbout: " + Pick(ABOUT, about, "[...]");
		text += "\nWhen: " + Pick(WHEN, when, "[...]");
		text += "\nWhere: " + Pick(WHERE, where, "[...]");
		text += "\nPeople: " + Pick(PEOPLE, people, "[...]");

		note = RL_MarketplaceRules.Clean(note, MAX_NOTE);
		if (!note.IsEmpty()) text += "\nNote: " + note;

		text += "\nFrom: " + callerName + " (Phone: " + callerId + ")";
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Pick(notnull array<string> table, int index, string placeholder)
	{
		if (!IsChoice(table, index)) return placeholder;
		return table[index];
	}
}
