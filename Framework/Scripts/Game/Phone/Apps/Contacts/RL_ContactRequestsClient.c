class RL_OutgoingContactRequest
{
	int m_iToken;
	int m_iRequestId;
	string m_sTargetId;
	string m_sLabel;
	int m_iType;
	int m_iCreatedAt;
}

class RL_IncomingContactRequest
{
	int m_iRequestId;
	string m_sRequesterId;
	int m_iType;
	int m_iExpiresAt;
}

// Client-only request state. The label typed for an outgoing request stays here and is only
// written to RL_LocalContacts when the server reports that the target accepted.
class RL_ContactRequestsClient
{
	protected static const int OUTGOING_TIMEOUT_SECONDS = 660;
	protected static const int MAX_OUTGOING = 5;

	protected static ref RL_ContactRequestsClient s_Instance;

	protected int m_iNextToken = 1;
	protected ref array<ref RL_OutgoingContactRequest> m_aOutgoing = {};
	protected ref array<ref RL_IncomingContactRequest> m_aIncoming = {};
	protected ref ScriptInvokerVoid m_OnIncomingChanged;

	static RL_ContactRequestsClient Get()
	{
		if (!s_Instance)
			s_Instance = new RL_ContactRequestsClient();
		return s_Instance;
	}

	ScriptInvokerVoid GetOnIncomingChanged()
	{
		if (!m_OnIncomingChanged)
			m_OnIncomingChanged = new ScriptInvokerVoid();
		return m_OnIncomingChanged;
	}

	//! Returns a token for the request, or 0 if too many are already waiting
	int AddOutgoing(string targetId, string label, int type)
	{
		PruneOutgoing();
		if (m_aOutgoing.Count() >= MAX_OUTGOING)
			return 0;

		RL_OutgoingContactRequest request = new RL_OutgoingContactRequest();
		request.m_iToken = m_iNextToken++;
		request.m_sTargetId = targetId;
		request.m_sLabel = label;
		request.m_iType = type;
		request.m_iCreatedAt = System.GetUnixTime();
		m_aOutgoing.Insert(request);
		return request.m_iToken;
	}

	void OnRequestSent(int token, int requestId, string targetId)
	{
		RL_OutgoingContactRequest request = FindOutgoingByToken(token);
		if (!request)
			return;

		// The server echoes the target it recorded; anything else is discarded
		if (request.m_sTargetId != targetId || requestId < 1)
		{
			m_aOutgoing.RemoveItem(request);
			return;
		}

		request.m_iRequestId = requestId;
		RL_Utils.Notify(string.Format("Asked %1 for their number", RL_LocalContacts.GetDisplayName(targetId)), "CONTACTS", 5, RL_NotificationType.PRIMARY);
	}

	void OnRequestFailed(int token, string reason)
	{
		RL_OutgoingContactRequest request = FindOutgoingByToken(token);
		if (request)
			m_aOutgoing.RemoveItem(request);

		if (!reason.IsEmpty())
			RL_Utils.Notify(reason, "CONTACTS", 5, RL_NotificationType.ERROR);
	}

	void OnRequestResult(int requestId, string targetId, bool accepted)
	{
		RL_OutgoingContactRequest request = FindOutgoingByRequestId(requestId);
		if (!request)
			return;

		m_aOutgoing.RemoveItem(request);
		if (request.m_sTargetId != targetId)
			return;

		if (!accepted)
		{
			RL_Utils.Notify(string.Format("%1 declined to share their number", RL_LocalContacts.GetDisplayName(targetId)), "CONTACTS", 5, RL_NotificationType.WARNING);
			return;
		}

		string reason;
		if (!RL_LocalContacts.Get().SetContact(targetId, request.m_sLabel, request.m_iType, reason))
		{
			RL_Utils.Notify(reason, "CONTACTS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_Utils.Notify(string.Format("Saved %1 to your contacts", request.m_sLabel), "CONTACTS", 5, RL_NotificationType.SUCCESS);
	}

	void OnRequestExpired(int requestId)
	{
		RL_OutgoingContactRequest request = FindOutgoingByRequestId(requestId);
		if (!request)
			return;

		m_aOutgoing.RemoveItem(request);
		RL_Utils.Notify(string.Format("Your request to %1 expired", RL_LocalContacts.GetDisplayName(request.m_sTargetId)), "CONTACTS", 5, RL_NotificationType.WARNING);
	}

	void AddIncoming(int requestId, string requesterId, int type, int expiresInSeconds)
	{
		RemoveIncoming(requestId, false);

		RL_IncomingContactRequest request = new RL_IncomingContactRequest();
		request.m_iRequestId = requestId;
		request.m_sRequesterId = requesterId;
		request.m_iType = type;
		request.m_iExpiresAt = System.GetUnixTime() + expiresInSeconds;
		m_aIncoming.Insert(request);

		string how = "in person";
		if (type == RL_EContactSource.TEXT)
			how = "by text";
		RL_Utils.Notify(string.Format("%1 asked for your number %2. Open Contacts to respond.", RL_LocalContacts.GetDisplayName(requesterId), how), "CONTACTS", 8, RL_NotificationType.PRIMARY);

		if (m_OnIncomingChanged)
			m_OnIncomingChanged.Invoke();
	}

	void RemoveIncoming(int requestId, bool notify = true)
	{
		for (int i = m_aIncoming.Count() - 1; i >= 0; i--)
		{
			if (m_aIncoming[i].m_iRequestId == requestId)
				m_aIncoming.Remove(i);
		}

		if (notify && m_OnIncomingChanged)
			m_OnIncomingChanged.Invoke();
	}

	//! Live incoming requests, oldest first
	void GetIncoming(notnull array<RL_IncomingContactRequest> requests)
	{
		requests.Clear();
		PruneIncoming();
		foreach (RL_IncomingContactRequest request : m_aIncoming)
		{
			requests.Insert(request);
		}
	}

	//! Most recent live request from this character, if any
	RL_IncomingContactRequest FindIncomingFrom(string requesterId)
	{
		PruneIncoming();
		for (int i = m_aIncoming.Count() - 1; i >= 0; i--)
		{
			if (m_aIncoming[i].m_sRequesterId == requesterId)
				return m_aIncoming[i];
		}
		return null;
	}

	protected void PruneIncoming()
	{
		int now = System.GetUnixTime();
		bool changed;
		for (int i = m_aIncoming.Count() - 1; i >= 0; i--)
		{
			if (m_aIncoming[i].m_iExpiresAt <= now)
			{
				m_aIncoming.Remove(i);
				changed = true;
			}
		}

		if (changed && m_OnIncomingChanged)
			m_OnIncomingChanged.Invoke();
	}

	protected void PruneOutgoing()
	{
		int now = System.GetUnixTime();
		for (int i = m_aOutgoing.Count() - 1; i >= 0; i--)
		{
			if (now - m_aOutgoing[i].m_iCreatedAt > OUTGOING_TIMEOUT_SECONDS)
				m_aOutgoing.Remove(i);
		}
	}

	protected RL_OutgoingContactRequest FindOutgoingByToken(int token)
	{
		foreach (RL_OutgoingContactRequest request : m_aOutgoing)
		{
			if (request.m_iToken == token)
				return request;
		}
		return null;
	}

	protected RL_OutgoingContactRequest FindOutgoingByRequestId(int requestId)
	{
		if (requestId < 1)
			return null;

		foreach (RL_OutgoingContactRequest request : m_aOutgoing)
		{
			if (request.m_iRequestId == requestId)
				return request;
		}
		return null;
	}
}
