// "Has it changed?" for the list RPCs (MDT board, dispatch, warrants, BOLOs). The client keeps the last copy of each
// list it received and sends that copy's hash with every request; when the server's fresh payload has the same hash
// it answers with a tiny "unchanged" RPC and the client redraws from its copy. A 15 s refresh or a reopened app then
// costs a few bytes instead of the whole list, and big lists are only sent when they actually change.
// Hash 0 always means "I have nothing", so a first open or a failed load always gets the full list.
class RL_ListCache
{
	// client: last payload per list key ("dispatch", "bolos", "warrants", "mdt.board", "mdt.dispatch", "mdt.ok")
	protected static ref map<string, string> s_mPayload = new map<string, string>();
	// server: "<characterId>:<list>" -> hash of the payload that client holds ("mdt", "dispatch", "warrants", "bolos")
	protected static ref map<string, int> s_mServerKnown = new map<string, int>();

	//------------------------------------------------------------------------------------------------
	// Shared
	//------------------------------------------------------------------------------------------------
	static int HashOf(string payload)
	{
		if (payload.IsEmpty())
			return 0;
		int hash = payload.Hash();
		if (hash == 0)
			hash = 1;
		return hash;
	}

	//! The MDT snapshot is three parts; both sides hash them joined the same way.
	static string MdtPayload(string board, bool dispatchOk, string dispatch)
	{
		return string.Format("%1|%2|%3", board, dispatchOk, dispatch);
	}

	//------------------------------------------------------------------------------------------------
	// Client
	//------------------------------------------------------------------------------------------------
	static void Store(string key, string payload)
	{
		s_mPayload.Set(key, payload);
	}

	static string Get(string key)
	{
		string payload;
		s_mPayload.Find(key, payload);
		return payload;
	}

	static void Forget(string key)
	{
		s_mPayload.Remove(key);
	}

	static int KnownHash(string key)
	{
		return HashOf(Get(key));
	}

	static int KnownMdtHash()
	{
		string board = Get("mdt.board");
		if (board.IsEmpty())
			return 0;
		return HashOf(MdtPayload(board, Get("mdt.ok") == "1", Get("mdt.dispatch")));
	}

	static void StoreMdt(string board, bool dispatchOk, string dispatch)
	{
		Store("mdt.board", board);
		Store("mdt.dispatch", dispatch);
		if (dispatchOk)
			Store("mdt.ok", "1");
		else
			Store("mdt.ok", "0");
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	protected static string ServerKey(notnull SCR_ChimeraCharacter character, string list)
	{
		return character.GetCharacterId() + ":" + list;
	}

	//! What the client says it holds; called from the request RPC before any rate limit, so a deferred run uses it too.
	static void ServerSetKnown(notnull SCR_ChimeraCharacter character, string list, int hash)
	{
		s_mServerKnown.Set(ServerKey(character, list), hash);
	}

	//! True when the client already holds exactly this payload (send "unchanged"). Either way the client holds it
	//! after this reply, so that is recorded.
	static bool ServerUnchanged(notnull SCR_ChimeraCharacter character, string list, string payload)
	{
		string key = ServerKey(character, list);
		int hash = HashOf(payload);
		int known;
		bool same = hash != 0 && s_mServerKnown.Find(key, known) && known == hash;
		s_mServerKnown.Set(key, hash);
		return same;
	}
}
