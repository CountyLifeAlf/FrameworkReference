// Only value identifiers cross asynchronous boundaries; never retain an entity or UI.
class RL_StingrayRequestContext : Managed
{
	string m_characterId;
	int m_sessionId;
	int m_playerId;
	int m_requestId;
	int m_targetCharacterId;
}

class RL_StingrayDbHelper : RL_DbHelper
{
	protected static ref RL_StingrayDbHelper m_selfRef;
	protected static const int SCAN_DELAY_MS = 3100;

	static RL_StingrayDbHelper GetInstance()
	{
		if (!m_selfRef) m_selfRef = new RL_StingrayDbHelper();
		return m_selfRef;
	}

	protected RL_StingrayRequestContext CreateContext(SCR_ChimeraCharacter character, int requestId)
	{
		if (!Replication.IsServer() || !GetGame() || !character || character.IsDeleted()) return null;
		PlayerManager manager = GetGame().GetPlayerManager();
		if (!manager) return null;
		int playerId = manager.GetPlayerIdFromControlledEntity(character);
		if (playerId <= 0 || !character.IsValidCharacter()) return null;
		RL_StingrayRequestContext context = new RL_StingrayRequestContext();
		context.m_characterId = character.GetCharacterId();
		context.m_sessionId = character.GetStingraySessionId();
		context.m_playerId = playerId;
		context.m_requestId = requestId;
		return context;
	}

	protected SCR_ChimeraCharacter ResolveCharacter(RL_StingrayRequestContext context)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld() || !context) return null;
		if (context.m_characterId.IsEmpty() || context.m_sessionId <= 0 || context.m_playerId <= 0) return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_characterId);
		if (!character || character.IsDeleted()) return null;
		if (!character.MatchesStingraySession(context.m_sessionId, context.m_playerId)) return null;
		return character;
	}

	void LoadWarrants(SCR_ChimeraCharacter character, int requestId)
	{
		RL_StingrayRequestContext context = CreateContext(character, requestId);
		if (!context) return;
		if (!m_restContext)
		{
			OnWarrantsResult(false, "", context);
			return;
		}
		RL_RestCallbackAndContext callback = new RL_RestCallbackAndContext();
		callback.SetCallback(this, "OnWarrantsResult", context);
		callback.SetRequestPath("getallwarrants");
		m_restContext.GET(callback, callback.GetRequestPath());
	}

	void OnWarrantsResult(bool success, string data, Managed callbackContext)
	{
		RL_StingrayRequestContext context = RL_StingrayRequestContext.Cast(callbackContext);
		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character) return;
		character.SendStingrayWarrantsResult(context.m_requestId, success, data);
	}

	void QueueScan(SCR_ChimeraCharacter character, int targetCharacterId, int requestId)
	{
		RL_StingrayRequestContext context = CreateContext(character, requestId);
		if (!context) return;
		context.m_targetCharacterId = targetCharacterId;
		GetGame().GetCallqueue().CallLater(OnScanComplete, SCAN_DELAY_MS, false, context);
	}

	void OnScanComplete(RL_StingrayRequestContext context)
	{
		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (!character) return;
		character.CompleteStingrayScan(context.m_targetCharacterId, context.m_requestId);
	}
}
