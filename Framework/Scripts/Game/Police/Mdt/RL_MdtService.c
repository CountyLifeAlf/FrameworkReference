// LVSO MDT: Watch Command Board state and rules.
// Server only, persistent, in memory: this server's watch commanders, last roll call, asset counters and open
// incidents (with their incident commander, attending officers and details). Nothing is saved, so a restart clears the
// board (the server also resolves every dispatch call on start). The alert level stays on
// RL_AlertLevelManagerComponent. Board data reaches police in one owner RPC together with the dispatch list
// (RL_MdtCharacter); every write is checked here, the menu only greys out buttons.
// Append only: the value travels in RpcAsk_MdtAction, which rejects anything above the last entry.
enum RL_EMdtAction
{
	ASSUME_LVSO,
	RELINQUISH_LVSO,
	ASSUME_DOC,
	RELINQUISH_DOC,
	ASSET_ADD,
	ASSET_SUB,
	INCIDENT_ADD,
	INCIDENT_CLOSE,			// "Disband Incident" on the incident page
	DOC_TOGGLE,
	ROLL_CALL,
	INCIDENT_ATTEND,
	INCIDENT_LEAVE,
	INCIDENT_COMMAND,		// assume, or take over as the LVSO watch commander
	INCIDENT_RELINQUISH,
	INCIDENT_NOTE			// last
}

// Members are read by name on the client (JsonSaveContext / JsonLoadContext), keep them in step.
class RL_MdtWatch
{
	string m_sCharacterId;
	string m_sName;
	int m_iRank;
	int m_iType;
	int m_iSince;

	bool IsHeld()
	{
		return !m_sCharacterId.IsEmpty();
	}

	void Set(SCR_ChimeraCharacter character, int now)
	{
		m_sCharacterId = character.GetCharacterId();
		m_sName = character.GetCharacterName();
		m_iRank = RL_MdtService.OfficerRank(character);
		m_iType = RL_MdtService.OfficerType(character);
		m_iSince = now;
	}

	void Clear()
	{
		m_sCharacterId = "";
		m_sName = "";
		m_iRank = 0;
		m_iType = 0;
		m_iSince = 0;
	}
}

// Last roll call on this server: who logged it (rank and type as the MDT showed them) and when.
class RL_MdtRollCall
{
	string m_sName;
	int m_iRank;
	int m_iType;
	int m_iAt;

	void Set(SCR_ChimeraCharacter character, int now)
	{
		m_sName = character.GetCharacterName();
		m_iRank = RL_MdtService.OfficerRank(character);
		m_iType = RL_MdtService.OfficerType(character);
		m_iAt = now;
	}
}

// An officer attending an incident, as they were when they joined it.
class RL_MdtAttendee
{
	string m_sCharacterId;
	string m_sName;
	string m_sCallsign;
	int m_iRank;
	int m_iType;
	int m_iSince;

	void Set(SCR_ChimeraCharacter character, int now)
	{
		m_sCharacterId = character.GetCharacterId();
		m_sName = character.GetCharacterName();
		m_sCallsign = character.GetMapPrefix();
		m_iRank = RL_MdtService.OfficerRank(character);
		m_iType = RL_MdtService.OfficerType(character);
		m_iSince = now;
	}
}

// One line the incident commander added to the incident's details.
class RL_MdtNote
{
	string m_sText;
	string m_sBy;
	int m_iAt;
}

class RL_MdtIncident
{
	int m_iId;
	string m_sTitle;
	string m_sFrequency;	// radio frequency officers work the incident on, as typed (e.g. "450.5"); may be empty
	string m_sBy;
	int m_iCreatedAt;
	ref RL_MdtWatch m_Commander = new RL_MdtWatch();
	ref array<ref RL_MdtAttendee> m_aAttendees = {};
	ref array<ref RL_MdtNote> m_aNotes = {};

	int FindAttendee(string characterId)
	{
		if (characterId.IsEmpty())
			return -1;
		foreach (int i, RL_MdtAttendee attendee : m_aAttendees)
		{
			if (attendee.m_sCharacterId == characterId)
				return i;
		}
		return -1;
	}

	bool IsCommander(string characterId)
	{
		return !characterId.IsEmpty() && m_Commander.m_sCharacterId == characterId;
	}
}

class RL_MdtOfficer
{
	int m_iDept;
	int m_iRank;
	int m_iType;
	string m_sName;
	string m_sCallsign;
	bool m_bTraining;   // police training status: listed, but not counted as available
}

// One police call as the MDT rail and tile need it (the Dispatches page loads the full record itself).
// Accessor names match RL_DispatchData.
class RL_MdtCall
{
	int m_iId;
	string m_sCategory;
	string m_sTitle;
	float m_fX;
	float m_fZ;
	bool m_bResponding;
	string m_sResponder;
	int m_iCreatedAt;

	int GetId() { return m_iId; }
	string GetCategory() { return m_sCategory; }
	string GetTitle() { return m_sTitle; }
	bool IsResponding() { return m_bResponding; }
	bool IsActive() { return !m_bResponding; }
	string GetResponderName() { return m_sResponder; }
	string GetTimeAgo() { return RL_MdtService.Ago(m_iCreatedAt); }

	vector GetLocationVector()
	{
		if (m_fX == 0 && m_fZ == 0)
			return vector.Zero;
		return Vector(m_fX, 0, m_fZ);
	}
}

class RL_MdtBoard
{
	ref RL_MdtWatch m_Lvso = new RL_MdtWatch();
	ref RL_MdtWatch m_Doc = new RL_MdtWatch();
	ref RL_MdtRollCall m_RollCall = new RL_MdtRollCall();
	ref array<int> m_aAssets = {0, 0, 0};
	ref array<ref RL_MdtIncident> m_aIncidents = {};
	ref array<ref RL_MdtOfficer> m_aOfficers = {};
	bool m_bDocOpen;          // Corrections open / closed, set by the Corrections watch commander
	int m_iBolos = -1;        // active BOLOs on this server, -1 = could not load
	int m_iBolosUrgent;       // of those, CRITICAL or HIGH risk
}

class RL_MdtService
{
	static const int ASSET_COUNT = 3;
	static const int ASSET_MAX = 99;
	static const int MAX_INCIDENTS = 10;
	static const int TITLE_MAX = 48;
	static const int FREQUENCY_MAX = 10;
	static const int MAX_NOTES = 12;            // details lines per incident
	static const int NOTE_MAX = 160;
	static const int LVSO_WATCH_MIN_RANK = 4;   // Corporal
	static const int BOARD_EDIT_MIN_RANK = 2;   // Deputy, or whoever holds a watch
	static const int ALERT_MIN_RANK = 6;        // same rule as RL_AlertLevelCharacter (LT)
	static const int RANK_DROP_MAX = 3;         // ranks an officer can lower their MDT rank by (phone settings)

	// The MDT's ranks, lowest first, as rank id * 10 + whitelist type (GetPoliceRankName), in chain-of-command order.
	// Lowering the MDT rank steps down this list: Captain, LT, MSGT, SGT. Built on first use: static initialiser lists
	// push this module's init function over its instruction cap.
	protected static ref array<int> s_aRankLadder;
	protected static const int DISPATCH_CACHE_MS = 5000;
	protected static const int DISPATCH_STALE_MS = 10000;

	static const ResourceName INSIGNIA = "{A8D786E86F985780}UI/Imagesets/LVSO/lvsoInsignia.imageset";

	protected static ref RL_MdtService s_Instance;

	protected ref RL_MdtBoard m_Board = new RL_MdtBoard();
	protected int m_iNextIncidentId = 1;

	// One dispatch list request serves everyone who refreshed while it was in flight or within DISPATCH_CACHE_MS.
	protected ref array<string> m_aWaiting = {};
	protected bool m_bListing;
	protected int m_iListingTick;
	protected int m_iCacheTick;
	protected bool m_bCacheOk;
	protected string m_sCache;

	static RL_MdtService GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_MdtService();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	// Rules (the menu uses the same checks to grey out buttons)
	//------------------------------------------------------------------------------------------------
	static bool CanUseMdt(SCR_ChimeraCharacter character)
	{
		return character != null && character.IsPolice();
	}

	// The rank and type the MDT uses everywhere: the whitelisted rank as the MDT reads it, lowered by the officer's phone
	// setting (overlapping whitelists can bump an officer above their real rank). Server, and the officer's own game.
	static int OfficerRank(notnull SCR_ChimeraCharacter character)
	{
		int title = LoweredTitle(character.GetPoliceRank(), character.GetPoliceType(), character.GetMdtRankDrop());
		if (title < 0)
			return character.GetPoliceRank();
		return title / 10;
	}

	static int OfficerType(notnull SCR_ChimeraCharacter character)
	{
		int title = LoweredTitle(character.GetPoliceRank(), character.GetPoliceType(), character.GetMdtRankDrop());
		if (title < 0)
			return character.GetPoliceType();
		return title % 10;
	}

	protected static array<int> RankLadder()
	{
		if (!s_aRankLadder)
			s_aRankLadder = {10, 20, 30, 40, 50, 60, 61, 70, 81, 82, 83, 90, 92, 91};
		return s_aRankLadder;
	}

	// Position on the rank ladder, -1 when not police. A type without a title of its own (8:0, CRT 9) reads as the base title.
	static int LadderIndex(int rank, int type)
	{
		array<int> ladder = RankLadder();
		int index = ladder.Find(rank * 10 + type);
		if (index >= 0)
			return index;
		foreach (int i, int entry : ladder)
		{
			if (entry / 10 == rank)
				return i;
		}
		return -1;
	}

	// Rank ladder entry the given number of titles below the whitelisted one, never below Probie.
	// -1 when nothing is lowered (drop 0, or not police).
	static int LoweredTitle(int rank, int type, int drop)
	{
		int index = LadderIndex(rank, type);
		drop = Math.ClampInt(drop, 0, RANK_DROP_MAX);
		if (index < 0 || drop == 0)
			return -1;
		return RankLadder()[Math.ClampInt(index - drop, 0, index)];
	}

	static bool CanHoldLvsoWatch(SCR_ChimeraCharacter character)
	{
		return CanUseMdt(character) && OfficerRank(character) >= LVSO_WATCH_MIN_RANK;
	}

	// DOC, U.S. Marshals or County Command / DPS whitelist.
	static bool CanHoldDocWatch(SCR_ChimeraCharacter character)
	{
		if (!CanUseMdt(character))
			return false;
		int dept = character.GetPoliceDept();
		return dept == EPoliceDept.DOC || dept == EPoliceDept.USMS || dept == EPoliceDept.COMMAND;
	}

	static bool CanEditBoard(SCR_ChimeraCharacter character, RL_MdtBoard board)
	{
		if (!CanUseMdt(character))
			return false;
		if (OfficerRank(character) >= BOARD_EDIT_MIN_RANK)
			return true;
		string id = character.GetCharacterId();
		return board != null && (board.m_Lvso.m_sCharacterId == id || board.m_Doc.m_sCharacterId == id);
	}

	static bool CanSetAlertLevel(SCR_ChimeraCharacter character)
	{
		return CanUseMdt(character) && OfficerRank(character) >= ALERT_MIN_RANK;
	}

	// The LVSO watch commander, or anyone who could hold that watch (Corporal and above).
	static bool CanLogRollCall(SCR_ChimeraCharacter character, RL_MdtBoard board)
	{
		if (!CanUseMdt(character))
			return false;
		if (board && board.m_Lvso.m_sCharacterId == character.GetCharacterId())
			return true;
		return CanHoldLvsoWatch(character);
	}

	// A vacant incident: whoever can edit the board. A held one: only the LVSO watch commander can take it over.
	static bool CanTakeIncident(SCR_ChimeraCharacter character, RL_MdtBoard board, RL_MdtIncident incident)
	{
		if (!incident || !CanEditBoard(character, board))
			return false;
		string id = character.GetCharacterId();
		if (incident.IsCommander(id))
			return false;
		if (!incident.m_Commander.IsHeld())
			return true;
		return board && board.m_Lvso.m_sCharacterId == id;
	}

	// Disband (close): the incident commander or a watch commander (LVSO or Corrections). So the board cannot fill up
	// with dead incidents, whoever can edit the board may also disband one that has no incident commander while nobody
	// holds LVSO watch command.
	static bool CanCloseIncident(SCR_ChimeraCharacter character, RL_MdtBoard board, RL_MdtIncident incident)
	{
		if (!incident || !CanUseMdt(character))
			return false;
		string id = character.GetCharacterId();
		if (incident.IsCommander(id))
			return true;
		if (board && (board.m_Lvso.m_sCharacterId == id || board.m_Doc.m_sCharacterId == id))
			return true;
		bool lvsoHeld = board && board.m_Lvso.IsHeld();
		return !incident.m_Commander.IsHeld() && !lvsoHeld && CanEditBoard(character, board);
	}

	// The incident this officer commands, or null.
	static RL_MdtIncident CommandedIncident(RL_MdtBoard board, string characterId)
	{
		if (!board || characterId.IsEmpty())
			return null;
		foreach (RL_MdtIncident incident : board.m_aIncidents)
		{
			if (incident.IsCommander(characterId))
				return incident;
		}
		return null;
	}

	static RL_MdtIncident FindIncident(RL_MdtBoard board, int id)
	{
		if (!board)
			return null;
		foreach (RL_MdtIncident incident : board.m_aIncidents)
		{
			if (incident.m_iId == id)
				return incident;
		}
		return null;
	}

	// Server only: Corrections OPEN (true) or CLOSED (false), as set by the Corrections watch commander on the MDT.
	// Closed when nobody holds the Corrections watch.
	static bool IsCorrectionsOpen()
	{
		if (!Replication.IsServer() || !s_Instance)
			return false;
		s_Instance.ValidateWatches();
		return s_Instance.m_Board.m_bDocOpen;
	}

	//------------------------------------------------------------------------------------------------
	// Refresh: board + dispatch list for the requester
	//------------------------------------------------------------------------------------------------
	void Refresh(notnull SCR_ChimeraCharacter requester)
	{
		int now = System.GetTickCount();
		if (m_iCacheTick != 0 && now - m_iCacheTick < DISPATCH_CACHE_MS)
		{
			requester.ServerSendMdtSnapshot(BuildBoardJson(), true, m_bCacheOk, m_sCache);
			return;
		}

		string id = requester.GetCharacterId();
		if (m_aWaiting.Find(id) < 0)
			m_aWaiting.Insert(id);

		if (m_bListing && now - m_iListingTick < DISPATCH_STALE_MS)
			return;
		m_bListing = true;
		m_iListingTick = now;
		RL_DispatchDbHelper.GetInstance().GetActiveEmergencies(this, "OnDispatchListed");
	}

	// Dispatch list first, then the BOLO count; both are shared by everyone waiting.
	void OnDispatchListed(bool success, string data)
	{
		m_bCacheOk = success;
		m_sCache = "";
		if (success)
			m_bCacheOk = CompactCalls(data, m_sCache);
		RL_BoloDbHelper.GetInstance().GetActiveBolos(this, "OnBolosListed");
	}

	void OnBolosListed(bool success, string data)
	{
		CountBolos(success, data);
		m_bListing = false;
		m_iCacheTick = System.GetTickCount();
		string dispatch = m_sCache;
		bool dispatchOk = m_bCacheOk;

		if (m_aWaiting.IsEmpty())
			return;

		string board = BuildBoardJson();
		foreach (string id : m_aWaiting)
		{
			SCR_ChimeraCharacter requester = RL_Utils.FindCharacterById(id);
			if (!requester || requester.IsDeleted() || !CanUseMdt(requester))
				continue;
			requester.ServerSendMdtSnapshot(board, true, dispatchOk, dispatch);
		}
		m_aWaiting.Clear();
	}

	// The backend list holds every call type with the caller's message and ids; the MDT only shows police calls,
	// so it gets those (newest RL_DispatchService.LIST_MAX), with only the fields it draws (about a fifth of the
	// size). Built once per shared fetch.
	protected static bool CompactCalls(string data, out string compact)
	{
		array<ref RL_DispatchData> calls = {};
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(data) || !load.ReadValue("data", calls))
			return false;

		array<ref RL_MdtCall> police = {};
		foreach (RL_DispatchData call : calls)
		{
			if (!call || call.GetType() != "police")
				continue;
			if (police.Count() >= RL_DispatchService.LIST_MAX)
				break;	// newest first, same cap as the phone dispatch list
			RL_MdtCall entry = new RL_MdtCall();
			entry.m_iId = call.GetId();
			entry.m_sCategory = call.GetCategory();
			entry.m_sTitle = call.GetTitle();
			vector position = call.GetLocationVector();
			entry.m_fX = Math.Round(position[0]);
			entry.m_fZ = Math.Round(position[2]);
			entry.m_bResponding = call.IsResponding();
			if (entry.m_bResponding)
				entry.m_sResponder = call.GetResponderName();
			entry.m_iCreatedAt = call.GetCreatedAt();
			police.Insert(entry);
		}

		JsonSaveContext save = new JsonSaveContext();
		save.WriteValue("calls", police);
		compact = save.SaveToString();
		return true;
	}

	protected void CountBolos(bool success, string data)
	{
		m_Board.m_iBolos = -1;
		m_Board.m_iBolosUrgent = 0;
		if (!success)
			return;
		array<ref RL_BoloData> bolos = {};
		JsonLoadContext ctx = new JsonLoadContext();
		if (!ctx.LoadFromString(data) || !ctx.ReadValue("data", bolos))
			return;
		m_Board.m_iBolos = bolos.Count();
		foreach (RL_BoloData bolo : bolos)
		{
			string risk = bolo.GetRiskLevel();
			if (risk == "CRITICAL" || risk == "HIGH")
				m_Board.m_iBolosUrgent++;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Writes
	//------------------------------------------------------------------------------------------------
	// Per-officer cooldowns, server side (the MDT greys the same buttons out). Watch assume and relinquish share one.
	static int ActionCooldownMs(RL_EMdtAction action)
	{
		switch (action)
		{
			case RL_EMdtAction.DOC_TOGGLE: return 5000;
			case RL_EMdtAction.ASSUME_LVSO:
			case RL_EMdtAction.RELINQUISH_LVSO:
			case RL_EMdtAction.ASSUME_DOC:
			case RL_EMdtAction.RELINQUISH_DOC: return 3000;
			case RL_EMdtAction.INCIDENT_ADD: return 3000;
			case RL_EMdtAction.INCIDENT_CLOSE: return 1000;
			case RL_EMdtAction.ROLL_CALL: return ACTION_COOLDOWN_MAX_MS;
			case RL_EMdtAction.INCIDENT_ATTEND:
			case RL_EMdtAction.INCIDENT_LEAVE: return 2000;
			case RL_EMdtAction.INCIDENT_COMMAND:
			case RL_EMdtAction.INCIDENT_RELINQUISH: return 3000;
			case RL_EMdtAction.INCIDENT_NOTE: return 2000;
		}
		return 0;   // assets: the 0.4 s RPC limit only
	}

	static int ActionCooldownGroup(RL_EMdtAction action)
	{
		if (action == RL_EMdtAction.RELINQUISH_LVSO || action == RL_EMdtAction.ASSUME_DOC || action == RL_EMdtAction.RELINQUISH_DOC)
			return RL_EMdtAction.ASSUME_LVSO;
		if (action == RL_EMdtAction.INCIDENT_LEAVE)
			return RL_EMdtAction.INCIDENT_ATTEND;
		if (action == RL_EMdtAction.INCIDENT_RELINQUISH)
			return RL_EMdtAction.INCIDENT_COMMAND;
		return action;
	}

	// The longest cooldown above; ticks older than this can go.
	protected static const int ACTION_COOLDOWN_MAX_MS = 10000;
	protected static const int ACTION_TICKS_PRUNE_AT = 256;

	// "characterId:group" -> tick of the last accepted action. Bounded: past ACTION_TICKS_PRUNE_AT entries, ticks
	// older than the longest cooldown are dropped.
	protected ref map<string, int> m_mActionTicks = new map<string, int>();

	// "" when the officer may act now, otherwise the message to show.
	protected string CooldownProblem(SCR_ChimeraCharacter actor, RL_EMdtAction action)
	{
		int cooldown = ActionCooldownMs(action);
		if (cooldown <= 0)
			return "";
		string key = actor.GetCharacterId() + ":" + ActionCooldownGroup(action).ToString();
		int now = System.GetTickCount();
		int last;
		if (m_mActionTicks.Find(key, last) && now - last >= 0 && now - last < cooldown)
			return string.Format("Wait %1 s before doing that again.", Math.Ceil((cooldown - (now - last)) / 1000.0));
		if (m_mActionTicks.Count() >= ACTION_TICKS_PRUNE_AT)
			PruneActionTicks(now);
		m_mActionTicks.Set(key, now);
		return "";
	}

	protected void PruneActionTicks(int now)
	{
		array<string> stale = {};
		for (int i = 0; i < m_mActionTicks.Count(); i++)
		{
			int age = now - m_mActionTicks.GetElement(i);
			if (age < 0 || age >= ACTION_COOLDOWN_MAX_MS)
				stale.Insert(m_mActionTicks.GetKey(i));
		}
		foreach (string key : stale)
		{
			m_mActionTicks.Remove(key);
		}
	}

	void HandleAction(notnull SCR_ChimeraCharacter actor, RL_EMdtAction action, int param, string title, string details)
	{
		if (!CanUseMdt(actor))
			return;

		ValidateWatches();
		ValidateIncidents();
		string error = CooldownProblem(actor, action);
		if (error.IsEmpty())
			error = Apply(actor, action, param, title, details);
		if (!error.IsEmpty())
			actor.Notify(error, "MDT", 5, RL_NotificationType.ERROR);

		// The actor sees the result at once; everyone else on their next 15 s refresh.
		actor.ServerSendMdtSnapshot(BuildBoardJson(), false, false, "");
	}

	// Returns an error for the actor, or "" when the change was made.
	protected string Apply(SCR_ChimeraCharacter actor, RL_EMdtAction action, int param, string title, string details)
	{
		int now = System.GetUnixTime();
		switch (action)
		{
			case RL_EMdtAction.ASSUME_LVSO:
			{
				if (!CanHoldLvsoWatch(actor))
					return "LVSO watch command needs Corporal or above.";
				TakeWatch(m_Board.m_Lvso, actor, now, "LVSO");
				return "";
			}
			case RL_EMdtAction.ASSUME_DOC:
			{
				if (!CanHoldDocWatch(actor))
					return "Corrections watch command needs a DOC, USMS or County Command whitelist.";
				TakeWatch(m_Board.m_Doc, actor, now, "Corrections");
				return "";
			}
			case RL_EMdtAction.RELINQUISH_LVSO:
			{
				if (m_Board.m_Lvso.m_sCharacterId != actor.GetCharacterId())
					return "You do not hold LVSO watch command.";
				m_Board.m_Lvso.Clear();
				return "";
			}
			case RL_EMdtAction.RELINQUISH_DOC:
			{
				if (m_Board.m_Doc.m_sCharacterId != actor.GetCharacterId())
					return "You do not hold Corrections watch command.";
				m_Board.m_Doc.Clear();
				m_Board.m_bDocOpen = false;
				return "";
			}
			case RL_EMdtAction.DOC_TOGGLE:
			{
				if (m_Board.m_Doc.m_sCharacterId != actor.GetCharacterId())
					return "Only the Corrections watch commander can open or close Corrections.";
				m_Board.m_bDocOpen = !m_Board.m_bDocOpen;
				return "";
			}
			case RL_EMdtAction.ASSET_ADD:
			case RL_EMdtAction.ASSET_SUB:
			{
				if (!CanEditBoard(actor, m_Board))
					return "Only the watch commander or a Deputy and above can change assets.";
				if (param < 0 || param >= ASSET_COUNT)
					return "";
				int delta = 1;
				if (action == RL_EMdtAction.ASSET_SUB)
					delta = -1;
				m_Board.m_aAssets[param] = Math.ClampInt(m_Board.m_aAssets[param] + delta, 0, ASSET_MAX);
				return "";
			}
			case RL_EMdtAction.INCIDENT_ADD:
			{
				if (!CanEditBoard(actor, m_Board))
					return "Only the watch commander or a Deputy and above can add incidents.";
				if (m_Board.m_aIncidents.Count() >= MAX_INCIDENTS)
					return string.Format("The board holds %1 open incidents. Disband one first.", MAX_INCIDENTS);
				string cleanTitle = Clean(title, TITLE_MAX);
				if (cleanTitle.IsEmpty())
					return "Give the incident a title.";

				RL_MdtIncident incident = new RL_MdtIncident();
				incident.m_iId = m_iNextIncidentId;
				m_iNextIncidentId++;
				incident.m_sTitle = cleanTitle;
				incident.m_sFrequency = Clean(details, FREQUENCY_MAX);	// the RPC's second text is the frequency here
				incident.m_sBy = actor.GetCharacterName();
				incident.m_iCreatedAt = now;
				m_Board.m_aIncidents.Insert(incident);
				return "";
			}
			case RL_EMdtAction.ROLL_CALL:
			{
				if (!CanLogRollCall(actor, m_Board))
					return "Roll call is logged by the LVSO watch commander or a Corporal and above.";
				m_Board.m_RollCall.Set(actor, now);
				return "";
			}
			case RL_EMdtAction.INCIDENT_CLOSE:
			case RL_EMdtAction.INCIDENT_ATTEND:
			case RL_EMdtAction.INCIDENT_LEAVE:
			case RL_EMdtAction.INCIDENT_COMMAND:
			case RL_EMdtAction.INCIDENT_RELINQUISH:
			case RL_EMdtAction.INCIDENT_NOTE:
				return ApplyIncident(actor, action, param, title, now);
		}
		return "";
	}

	// param is the incident id; title carries the text of a details line.
	protected string ApplyIncident(SCR_ChimeraCharacter actor, RL_EMdtAction action, int param, string text, int now)
	{
		RL_MdtIncident incident = FindIncident(m_Board, param);
		if (!incident)
			return "That incident has been closed.";
		string id = actor.GetCharacterId();

		switch (action)
		{
			case RL_EMdtAction.INCIDENT_CLOSE:
			{
				if (!CanCloseIncident(actor, m_Board, incident))
					return "Only the incident commander or a watch commander can disband this incident.";
				string closed = string.Format("Incident #%1 \"%2\" was disbanded by %3.", incident.m_iId, incident.m_sTitle, actor.GetCharacterName());
				foreach (RL_MdtAttendee attendee : incident.m_aAttendees)
				{
					if (attendee.m_sCharacterId == id)
						continue;
					SCR_ChimeraCharacter officer = RL_Utils.FindCharacterById(attendee.m_sCharacterId);
					if (officer && !officer.IsDeleted())
						officer.Notify(closed, "MDT", 8, RL_NotificationType.PRIMARY);
				}
				m_Board.m_aIncidents.RemoveItem(incident);
				return "";
			}
			case RL_EMdtAction.INCIDENT_ATTEND:
			{
				if (incident.FindAttendee(id) >= 0)
					return "";
				RL_MdtIncident commanded = CommandedIncident(m_Board, id);
				if (commanded)
					return string.Format("You command incident #%1. Relinquish it before attending another.", commanded.m_iId);
				Attend(incident, actor, now);
				return "";
			}
			case RL_EMdtAction.INCIDENT_LEAVE:
			{
				int at = incident.FindAttendee(id);
				if (at < 0)
					return "";
				if (incident.IsCommander(id))
					incident.m_Commander.Clear();   // leaving gives up command
				incident.m_aAttendees.Remove(at);
				return "";
			}
			case RL_EMdtAction.INCIDENT_COMMAND:
			{
				if (incident.IsCommander(id))
					return "";
				if (!CanTakeIncident(actor, m_Board, incident))
				{
					if (incident.m_Commander.IsHeld())
						return "Only the LVSO watch commander can take over an incident that has a commander.";
					return "Incident command needs Deputy or above.";
				}
				RL_MdtIncident other = CommandedIncident(m_Board, id);
				if (other)
					return string.Format("You already command incident #%1. Relinquish it first.", other.m_iId);

				if (incident.m_Commander.IsHeld())
				{
					SCR_ChimeraCharacter previous = RL_Utils.FindCharacterById(incident.m_Commander.m_sCharacterId);
					if (previous && !previous.IsDeleted())
						previous.Notify(string.Format("%1 has taken command of incident #%2.", actor.GetCharacterName(), incident.m_iId), "MDT", 8, RL_NotificationType.WARNING);
				}
				incident.m_Commander.Set(actor, now);
				Attend(incident, actor, now);
				return "";
			}
			case RL_EMdtAction.INCIDENT_RELINQUISH:
			{
				if (!incident.IsCommander(id))
					return "You do not command this incident.";
				incident.m_Commander.Clear();   // stays attending
				return "";
			}
			case RL_EMdtAction.INCIDENT_NOTE:
			{
				if (!incident.IsCommander(id))
					return "Only the incident commander can add details.";
				string cleanText = Clean(text, NOTE_MAX);
				if (cleanText.IsEmpty())
					return "Write the detail first.";
				if (incident.m_aNotes.Count() >= MAX_NOTES)
					return string.Format("An incident holds %1 details lines.", MAX_NOTES);
				RL_MdtNote note = new RL_MdtNote();
				note.m_sText = cleanText;
				note.m_sBy = actor.GetCharacterName();
				note.m_iAt = now;
				incident.m_aNotes.Insert(note);
				return "";
			}
		}
		return "";
	}

	// An officer attends one incident at a time: joining this one leaves any other.
	protected void Attend(RL_MdtIncident incident, SCR_ChimeraCharacter actor, int now)
	{
		string id = actor.GetCharacterId();
		foreach (RL_MdtIncident other : m_Board.m_aIncidents)
		{
			if (other == incident)
				continue;
			int at = other.FindAttendee(id);
			if (at >= 0)
				other.m_aAttendees.Remove(at);
		}
		if (incident.FindAttendee(id) >= 0)
			return;
		RL_MdtAttendee attendee = new RL_MdtAttendee();
		attendee.Set(actor, now);
		incident.m_aAttendees.Insert(attendee);
	}

	protected void TakeWatch(RL_MdtWatch watch, SCR_ChimeraCharacter actor, int now, string label)
	{
		if (watch.m_sCharacterId == actor.GetCharacterId())
			return;

		if (watch.IsHeld())
		{
			SCR_ChimeraCharacter previous = RL_Utils.FindCharacterById(watch.m_sCharacterId);
			if (previous && !previous.IsDeleted())
				previous.Notify(string.Format("%1 has taken %2 watch command.", actor.GetCharacterName(), label), "MDT", 8, RL_NotificationType.WARNING);
		}
		watch.Set(actor, now);
	}

	protected static string Clean(string text, int maxLength)
	{
		string cleaned = text;
		cleaned.Replace("\n", " ");
		cleaned.Replace("\r", " ");
		cleaned = cleaned.Trim();
		if (cleaned.Length() > maxLength)
			cleaned = cleaned.Substring(0, maxLength);
		return cleaned;
	}

	//------------------------------------------------------------------------------------------------
	// Board snapshot
	//------------------------------------------------------------------------------------------------
	// A watch empties when its holder is no longer online as police.
	protected void ValidateWatches()
	{
		ValidateWatch(m_Board.m_Lvso);
		ValidateWatch(m_Board.m_Doc);
		// Corrections closes when nobody holds its watch.
		if (!m_Board.m_Doc.IsHeld())
			m_Board.m_bDocOpen = false;

		// Every read and write of OPEN validates first, so clients (charge menu hint) follow here.
		RL_AlertLevelManagerComponent alertManager = RL_AlertLevelManagerComponent.GetInstance();
		if (alertManager)
			alertManager.SetCorrectionsOpen(m_Board.m_bDocOpen);
	}

	protected static void ValidateWatch(RL_MdtWatch watch)
	{
		if (!watch.IsHeld())
			return;
		SCR_ChimeraCharacter holder = RL_Utils.FindCharacterById(watch.m_sCharacterId);
		if (!holder || holder.IsDeleted() || !holder.IsPolice())
			watch.Clear();
	}

	// Officers who went off duty or offline leave their incident; its command goes vacant the same way.
	// Keeps every attendee list at most the on-duty police count (one incident per officer).
	protected void ValidateIncidents()
	{
		foreach (RL_MdtIncident incident : m_Board.m_aIncidents)
		{
			ValidateWatch(incident.m_Commander);
			for (int i = incident.m_aAttendees.Count() - 1; i >= 0; i--)
			{
				SCR_ChimeraCharacter officer = RL_Utils.FindCharacterById(incident.m_aAttendees[i].m_sCharacterId);
				if (!officer || officer.IsDeleted() || !officer.IsPolice())
					incident.m_aAttendees.Remove(i);
			}
		}
	}

	protected string BuildBoardJson()
	{
		ValidateWatches();
		ValidateIncidents();
		FillOfficers(m_Board.m_aOfficers);

		JsonSaveContext ctx = new JsonSaveContext();
		ctx.WriteValue("board", m_Board);
		return ctx.SaveToString();
	}

	// On-duty police, division then rank (high first) then name.
	protected void FillOfficers(array<ref RL_MdtOfficer> officers)
	{
		officers.Clear();
		array<ref RL_MdtOfficer> collected = {};
		CollectOfficers(collected);
		foreach (RL_MdtOfficer officer : collected)
		{
			int dept = officer.m_iDept;
			if (dept == EPoliceDept.RESERVED_7 || dept == EPoliceDept.RESERVED_8)
				continue;
			int at = officers.Count();
			while (at > 0 && Before(officer, officers[at - 1]))
				at--;
			officers.InsertAt(officer, at);
		}
	}

	// Online police characters; trainees are listed and flagged (they are not counted as available).
	protected void CollectOfficers(array<ref RL_MdtOfficer> officers)
	{
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters)
		{
			if (!character || character.IsDeleted() || !character.IsValidCharacter() || !character.IsPolice())
				continue;

			RL_MdtOfficer officer = new RL_MdtOfficer();
			officer.m_iDept = character.GetPoliceDept();
			officer.m_iRank = OfficerRank(character);
			officer.m_iType = OfficerType(character);
			officer.m_sName = character.GetCharacterName();
			officer.m_sCallsign = character.GetMapPrefix();
			officer.m_bTraining = character.IsPoliceTraining();
			officers.Insert(officer);
		}
	}

	protected static bool Before(RL_MdtOfficer a, RL_MdtOfficer b)
	{
		if (DivisionOrder(a.m_iDept) != DivisionOrder(b.m_iDept))
			return DivisionOrder(a.m_iDept) < DivisionOrder(b.m_iDept);
		if (a.m_iRank != b.m_iRank)
			return a.m_iRank > b.m_iRank;
		return a.m_sName.Compare(b.m_sName) < 0;
	}

	//------------------------------------------------------------------------------------------------
	// Display (client)
	//------------------------------------------------------------------------------------------------
	// Board order: Patrol, FTO, CID, SERT, USMS, DOC, County Command; anything unknown last.
	static int DivisionOrder(int dept)
	{
		if (dept >= EPoliceDept.PATROL && dept <= EPoliceDept.DOC)
			return dept;
		if (dept == EPoliceDept.COMMAND)
			return 7;
		return 8;
	}

	static string DivisionName(int dept)
	{
		switch (dept)
		{
			case EPoliceDept.PATROL: return "BUREAU OF PATROL";
			case EPoliceDept.FTO: return "FIELD TRAINING OFFICE";
			case EPoliceDept.CID: return "CID / INTERNAL AFFAIRS";
			case EPoliceDept.SERT: return "SERT";
			case EPoliceDept.USMS: return "U.S. MARSHALS SERVICE";
			case EPoliceDept.DOC: return "DEPARTMENT OF CORRECTIONS";
			case EPoliceDept.COMMAND: return "COUNTY COMMAND / DPS";
		}
		return "UNASSIGNED";
	}

	// Image names in INSIGNIA.
	static string DivisionLogo(int dept)
	{
		switch (dept)
		{
			case EPoliceDept.PATROL: return "LVSO";
			case EPoliceDept.FTO: return "LVSO_FTO";
			case EPoliceDept.CID: return "LVSO_CID";
			case EPoliceDept.SERT: return "LVSO_SERT";
			case EPoliceDept.USMS: return "USMS";
			case EPoliceDept.DOC: return "LVSO_DOC";
			case EPoliceDept.COMMAND: return "LVSO_DPS";
		}
		return "LVSO";
	}

	// Ranks 6, 8 and 9 pick their title by whitelist type, as GetPoliceRankName does
	// (6: 0 MSGT, 1 LT; 8: 1 Major, 2 Chief Deputy, 3 Undersheriff; 9: 0 Sheriff, 1 Commissioner, 2 Deputy Commissioner).
	static string RankIcon(int rank, int type)
	{
		if (rank == EPoliceRank.LT && type != 1)
			return "RANK_MASTER_SERGEANT";
		if (rank == EPoliceRank.CHIEF_DEPUTY && type != 2 && type != 3)
			return "RANK_MAJOR";
		if (rank == EPoliceRank.CHIEF_DEPUTY && type == 3)
			return "RANK_UNDERSHERIFF";
		if (rank == EPoliceRank.SHERIFF && (type == 1 || type == 2))
			return "RANK_COMMISSIONER";

		switch (rank)
		{
			case EPoliceRank.PROBIE: return "RANK_PROBIE";
			case EPoliceRank.DEPUTY: return "RANK_DEPUTY";
			case EPoliceRank.SNR_DEPUTY: return "RANK_SNR_DEPUTY";
			case EPoliceRank.CPL: return "RANK_CORPORAL";
			case EPoliceRank.SGT: return "RANK_SERGEANT";
			case EPoliceRank.LT: return "RANK_LIEUTENANT";
			case EPoliceRank.CAPT: return "RANK_CAPTAIN";
			case EPoliceRank.CHIEF_DEPUTY: return "RANK_CHIEF_DEPUTY";
			case EPoliceRank.SHERIFF: return "RANK_SHERIFF";
		}
		return "";
	}

	static string RankLabel(int rank, int type)
	{
		return GetPoliceRankName(rank, type).param1;
	}

	// Short titles for the phone's MDT rank picker, whose value box fits about 16 characters.
	static string RankShort(int rank, int type)
	{
		int index = LadderIndex(rank, type);
		if (index < 0)
			return "";
		switch (RankLadder()[index])
		{
			case 10: return "PROB DEP";
			case 20: return "DEP";
			case 30: return "SNR DEP";
			case 40: return "CPL";
			case 50: return "SGT";
			case 60: return "MSGT";
			case 61: return "LT";
			case 70: return "CAPT";
			case 81: return "MAJ";
			case 82: return "CHIEF DEP";
			case 83: return "U/SHERIFF";
			case 90: return "SHERIFF";
			case 92: return "DEP COMM";
			case 91: return "COMM";
		}
		return "";
	}

	static string RankAndName(int rank, int type, string name)
	{
		string label = RankLabel(rank, type);
		if (label.IsEmpty())
			return name;
		return label + " " + name;
	}

	// "14:32", UTC like the HUD clock.
	static string ClockUtc(int unixTime)
	{
		if (unixTime <= 0)
			return "";
		int minutes = (unixTime % 86400) / 60;
		return TwoDigits(minutes / 60) + ":" + TwoDigits(minutes % 60);
	}

	protected static string TwoDigits(int value)
	{
		if (value < 10)
			return "0" + value.ToString();
		return value.ToString();
	}

	// "SGT John Doe": the short rank title when there is one.
	static string ShortRankAndName(int rank, int type, string name)
	{
		string title = RankShort(rank, type);
		if (title.IsEmpty())
			return name;
		return title + " " + name;
	}

	static string Ago(int unixTime)
	{
		if (unixTime <= 0)
			return "";
		int seconds = Math.Max(RL_Utils.GetSyncedUnixTime() - unixTime, 0);
		if (seconds < 60)
			return "just now";
		int minutes = seconds / 60;
		if (minutes < 60)
			return string.Format("%1m ago", minutes);
		return string.Format("%1h %2m ago", minutes / 60, minutes % 60);
	}
}
