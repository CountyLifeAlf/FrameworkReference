class RL_ContactRequest
{
	int m_iId;
	string m_sRequesterId;
	string m_sTargetId;
	int m_iType;
	int m_iExpiresAt;
}

// Server-only, persistent for the session. Holds character IDs only - never characters and never names.
// Every limit here is keyed by the requester's server-side character ID, so a modified client
// can't get around them by changing what it sends.
class RL_ContactRequestManager
{
	static const float PHYSICAL_MAX_DISTANCE = 3.0;
	protected static const float PHYSICAL_ACCEPT_DISTANCE = 5.0;
	protected static const int PHYSICAL_EXPIRY_MS = 60000;
	protected static const int TEXT_EXPIRY_MS = 600000;
	protected static const int SENDER_COOLDOWN_MS = 1250;
	protected static const int RESPOND_COOLDOWN_MS = 500;
	protected static const int BURST_WINDOW_MS = 300000;
	protected static const int BURST_MAX_REQUESTS = 10;
	protected static const int PAIR_COOLDOWN_MS = 120000;
	protected static const int MAX_PENDING_PER_REQUESTER = 3;
	protected static const int MAX_PENDING_PER_TARGET = 10;
	protected static const int ABUSE_LOG_INTERVAL_MS = 60000;
	protected static const int SWEEP_INTERVAL_MS = 10000;

	protected static ref RL_ContactRequestManager s_Instance;

	protected ref map<int, ref RL_ContactRequest> m_mRequests = new map<int, ref RL_ContactRequest>();
	protected ref map<string, int> m_mLastRequestTick = new map<string, int>();
	protected ref map<string, int> m_mLastRespondTick = new map<string, int>();
	protected ref map<string, ref array<int>> m_mRequestHistory = new map<string, ref array<int>>();
	protected ref map<string, int> m_mPairCooldownUntil = new map<string, int>();
	protected ref map<string, int> m_mLastAbuseLogTick = new map<string, int>();
	protected int m_iNextRequestId = 1;
	protected bool m_bSweepRunning;

	static RL_ContactRequestManager GetInstance()
	{
		if (!Replication.IsServer())
			return null;

		if (!s_Instance)
			s_Instance = new RL_ContactRequestManager();
		return s_Instance;
	}

	static int GetExpirySeconds(int type)
	{
		if (type == RL_EContactSource.PHYSICAL)
			return PHYSICAL_EXPIRY_MS / 1000;
		return TEXT_EXPIRY_MS / 1000;
	}

	//! Returns the new request ID, or 0 with a player-facing reason (empty when the request is silently dropped)
	int TryCreate(notnull SCR_ChimeraCharacter requester, string targetId, int type, out string reason)
	{
		reason = string.Empty;
		string requesterId = requester.GetCharacterId();

		if (type != RL_EContactSource.PHYSICAL && type != RL_EContactSource.TEXT)
		{
			LogAbuse(requester, "invalid type");
			return 0;
		}

		if (!RL_ContactNameUtils.IsValidCharacterId(targetId) || targetId == requesterId)
		{
			LogAbuse(requester, "invalid target id");
			return 0;
		}

		int now = System.GetTickCount();
		int lastTick;
		if (m_mLastRequestTick.Find(requesterId, lastTick) && now - lastTick < SENDER_COOLDOWN_MS)
		{
			reason = "Slow down";
			return 0;
		}
		m_mLastRequestTick.Set(requesterId, now);

		array<int> history = m_mRequestHistory.Get(requesterId);
		if (!history)
		{
			history = {};
			m_mRequestHistory.Insert(requesterId, history);
		}
		PruneHistory(history, now);
		if (history.Count() >= BURST_MAX_REQUESTS)
		{
			LogAbuse(requester, "burst limit");
			reason = "Too many contact requests, try again later";
			return 0;
		}
		history.Insert(now);

		int pairCooldownUntil;
		if (m_mPairCooldownUntil.Find(GetPairKey(requesterId, targetId), pairCooldownUntil) && pairCooldownUntil - now > 0)
		{
			reason = "Wait a bit before asking them again";
			return 0;
		}

		int requesterPending, targetPending;
		foreach (int id, RL_ContactRequest pending : m_mRequests)
		{
			if (pending.m_sRequesterId == requesterId && pending.m_sTargetId == targetId)
			{
				reason = "You already asked them, wait for a reply";
				return 0;
			}
			if (pending.m_sRequesterId == requesterId)
				requesterPending++;
			if (pending.m_sTargetId == targetId)
				targetPending++;
		}

		if (requesterPending >= MAX_PENDING_PER_REQUESTER)
		{
			reason = "You have too many requests waiting for a reply";
			return 0;
		}
		if (targetPending >= MAX_PENDING_PER_TARGET)
		{
			reason = "They have too many requests waiting, try later";
			return 0;
		}

		SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(targetId);
		if (!target || target.IsDeleted() || !target.IsValidCharacter())
		{
			reason = "That number isn't available";
			return 0;
		}

		if (type == RL_EContactSource.PHYSICAL)
		{
			if (!RL_MedicalUtils.IsAlive(requester) || !RL_MedicalUtils.IsAlive(target))
			{
				reason = "You can't do that right now";
				return 0;
			}
			if (!RL_Utils.WithinDistance(requester, target, PHYSICAL_MAX_DISTANCE))
			{
				reason = "Too far away";
				return 0;
			}
		}

		RL_ContactRequest request = new RL_ContactRequest();
		request.m_iId = m_iNextRequestId++;
		request.m_sRequesterId = requesterId;
		request.m_sTargetId = targetId;
		request.m_iType = type;
		if (type == RL_EContactSource.PHYSICAL)
			request.m_iExpiresAt = now + PHYSICAL_EXPIRY_MS;
		else
			request.m_iExpiresAt = now + TEXT_EXPIRY_MS;
		m_mRequests.Insert(request.m_iId, request);

		EnsureSweep();
		return request.m_iId;
	}

	//! Validates and consumes a response. requesterId/targetId are filled whenever a real request was consumed,
	//! including failures (expired, walked away), so the requester can be told it ended.
	bool TryRespond(notnull SCR_ChimeraCharacter responder, int requestId, bool accept, out string requesterId, out string targetId, out string reason)
	{
		requesterId = string.Empty;
		targetId = string.Empty;
		reason = string.Empty;
		string responderId = responder.GetCharacterId();

		int now = System.GetTickCount();
		int lastTick;
		if (m_mLastRespondTick.Find(responderId, lastTick) && now - lastTick < RESPOND_COOLDOWN_MS)
		{
			reason = "Slow down";
			return false;
		}
		m_mLastRespondTick.Set(responderId, now);

		RL_ContactRequest request = m_mRequests.Get(requestId);
		if (!request || request.m_sTargetId != responderId)
		{
			LogAbuse(responder, "response to unknown or foreign request");
			return false;
		}

		m_mRequests.Remove(requestId);
		requesterId = request.m_sRequesterId;
		targetId = request.m_sTargetId;

		if (request.m_iExpiresAt - now <= 0)
		{
			SetPairCooldown(request, now);
			reason = "That request expired";
			return false;
		}

		if (!accept)
		{
			SetPairCooldown(request, now);
			return true;
		}

		if (request.m_iType == RL_EContactSource.PHYSICAL)
		{
			SCR_ChimeraCharacter requester = RL_Utils.FindCharacterById(requesterId);
			if (!requester || !RL_Utils.WithinDistance(requester, responder, PHYSICAL_ACCEPT_DISTANCE))
			{
				reason = "They walked away";
				return false;
			}
		}

		return true;
	}

	protected void SetPairCooldown(notnull RL_ContactRequest request, int now)
	{
		m_mPairCooldownUntil.Set(GetPairKey(request.m_sRequesterId, request.m_sTargetId), now + PAIR_COOLDOWN_MS);
	}

	protected string GetPairKey(string requesterId, string targetId)
	{
		return requesterId + ">" + targetId;
	}

	protected void PruneHistory(notnull array<int> history, int now)
	{
		for (int i = history.Count() - 1; i >= 0; i--)
		{
			if (now - history[i] > BURST_WINDOW_MS)
				history.Remove(i);
		}
	}

	protected void LogAbuse(notnull SCR_ChimeraCharacter character, string what)
	{
		string characterId = character.GetCharacterId();
		int now = System.GetTickCount();
		int lastTick;
		if (m_mLastAbuseLogTick.Find(characterId, lastTick) && now - lastTick < ABUSE_LOG_INTERVAL_MS)
			return;
		m_mLastAbuseLogTick.Set(characterId, now);

		Print(string.Format("[RL_ContactRequestManager] Abuse cid=%1 reason=%2", characterId, what), LogLevel.WARNING);

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("reason", what);
		character.PlayerLog("Contact Request Abuse", jsonData.SaveToString());
	}

	protected void EnsureSweep()
	{
		if (m_bSweepRunning)
			return;

		m_bSweepRunning = true;
		GetGame().GetCallqueue().Remove(Sweep);
		GetGame().GetCallqueue().CallLater(Sweep, SWEEP_INTERVAL_MS, true);
	}

	protected void Sweep()
	{
		int now = System.GetTickCount();

		array<int> expiredIds = {};
		foreach (int id, RL_ContactRequest request : m_mRequests)
		{
			if (request.m_iExpiresAt - now <= 0)
				expiredIds.Insert(id);
		}

		foreach (int id : expiredIds)
		{
			RL_ContactRequest request = m_mRequests.Get(id);
			m_mRequests.Remove(id);
			if (!request)
				continue;

			SetPairCooldown(request, now);

			SCR_ChimeraCharacter requester = RL_Utils.FindCharacterById(request.m_sRequesterId);
			if (requester)
				requester.SendContactRequestExpired(id);

			SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(request.m_sTargetId);
			if (target)
				target.SendContactRequestWithdrawn(id);
		}

		PruneTickMap(m_mLastRequestTick, now, BURST_WINDOW_MS);
		PruneTickMap(m_mLastRespondTick, now, BURST_WINDOW_MS);
		PruneTickMap(m_mLastAbuseLogTick, now, ABUSE_LOG_INTERVAL_MS);

		array<string> emptyHistory = {};
		foreach (string characterId, array<int> history : m_mRequestHistory)
		{
			PruneHistory(history, now);
			if (history.IsEmpty())
				emptyHistory.Insert(characterId);
		}
		foreach (string characterId : emptyHistory)
		{
			m_mRequestHistory.Remove(characterId);
		}

		array<string> endedCooldowns = {};
		foreach (string pairKey, int until : m_mPairCooldownUntil)
		{
			if (until - now <= 0)
				endedCooldowns.Insert(pairKey);
		}
		foreach (string pairKey : endedCooldowns)
		{
			m_mPairCooldownUntil.Remove(pairKey);
		}

		if (m_mRequests.IsEmpty() && m_mRequestHistory.IsEmpty() && m_mPairCooldownUntil.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Sweep);
			m_bSweepRunning = false;
		}
	}

	protected void PruneTickMap(notnull map<string, int> ticks, int now, int maxAge)
	{
		array<string> old = {};
		foreach (string key, int tick : ticks)
		{
			if (now - tick > maxAge)
				old.Insert(key);
		}
		foreach (string key : old)
		{
			ticks.Remove(key);
		}
	}
}
