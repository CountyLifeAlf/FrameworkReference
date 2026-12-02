//! Server-only. A start that is waiting for the initiator's report form; IDs only, never entity references.
class RL_MajorCrimePendingStart
{
	int m_iRequestId;
	int m_iPlayerId;
	string m_sCharacterId;
	EntityID m_TargetId;
	int m_iActionId;
	int m_iExpiresAt;
}

//! Server-only, persistent. Holds pending report forms until Send/Refuse, then holds each report until its
//! major crime goes public (StartMajorCrime) so a silent start stays silent.
class RL_MajorCrimeReportHelper
{
	protected static ref RL_MajorCrimeReportHelper s_Instance;

	static const int REQUEST_TIMEOUT_SECONDS = 90;
	protected static const int REPORT_HOLD_SECONDS = 900;
	protected static const int DISPATCH_AUTO_RESOLVE_SECONDS = 1200;
	protected static const float MAX_SUBMIT_DISTANCE = 8;

	protected ref map<int, ref RL_MajorCrimePendingStart> m_mPending = new map<int, ref RL_MajorCrimePendingStart>();
	protected ref map<int, ref RL_MajorCrimeReport> m_mHeldReports = new map<int, ref RL_MajorCrimeReport>();
	protected int m_iNextRequestId = 1;

	static RL_MajorCrimeReportHelper GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_MajorCrimeReportHelper();
		return s_Instance;
	}

	//! Returns true when the start was handled here (form shown, or refused with a reason).
	//! Returns false when the action should start straight away (not a major crime, or joining one already running).
	bool RequestReport(notnull RL_MajorCrimeStartAction action, notnull IEntity owner, notnull SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer()) return false;

		RL_MajorCrimeType crimeType = action.GetMajorCrimeType();
		if (crimeType == RL_MajorCrimeType.NONE) return false;

		string reason;
		if (!action.CanBeginMajorCrime(owner, character, reason))
		{
			if (!reason.IsEmpty())
				character.Notify(reason, "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return true;
		}

		// Joining a crime already running (e.g. evidence locker during a prison break): no form
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_MajorCrimeManagerComponent.GetInstance();
		if (action.GetMajorSubCrime() != RL_MajorSubCrime.NONE && majorCrimeManager && majorCrimeManager.GetActiveCrimeType() == crimeType)
			return false;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager) return false;
		int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
		if (playerId <= 0) return false;

		PruneExpired();
		RemovePendingForCharacter(character.GetCharacterId());

		RL_MajorCrimePendingStart pending = new RL_MajorCrimePendingStart();
		pending.m_iRequestId = m_iNextRequestId++;
		pending.m_iPlayerId = playerId;
		pending.m_sCharacterId = character.GetCharacterId();
		pending.m_TargetId = owner.GetID();
		pending.m_iActionId = action.GetActionID();
		pending.m_iExpiresAt = System.GetUnixTime() + REQUEST_TIMEOUT_SECONDS;
		m_mPending.Set(pending.m_iRequestId, pending);

		character.OpenMajorCrimeReport(pending.m_iRequestId, action.GetMajorCrimeName());
		return true;
	}

	void Submit(notnull SCR_ChimeraCharacter character, int requestId, bool refused, int suspects, int externals, bool negotiations, int hostages)
	{
		if (!Replication.IsServer()) return;

		RL_MajorCrimePendingStart pending = m_mPending.Get(requestId);
		if (!pending)
		{
			character.Notify("This report has expired, start again", "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return;
		}
		if (pending.m_sCharacterId != character.GetCharacterId()) return;

		m_mPending.Remove(requestId);

		if (System.GetUnixTime() > pending.m_iExpiresAt)
		{
			character.Notify("This report has expired, start again", "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return;
		}

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager || playerManager.GetPlayerIdFromControlledEntity(character) != pending.m_iPlayerId) return;
		if (character.IsIncapacitated()) return;

		IEntity owner = GetGame().GetWorld().FindEntityByID(pending.m_TargetId);
		if (!owner || owner.IsDeleted()) return;

		ActionsManagerComponent actionsManager = SCR_Global.FindActionsManagerComponent(owner);
		if (!actionsManager) return;
		RL_MajorCrimeStartAction action = RL_MajorCrimeStartAction.Cast(actionsManager.FindAction(pending.m_iActionId));
		if (!action) return;

		if (vector.Distance(character.GetOrigin(), owner.GetOrigin()) > MAX_SUBMIT_DISTANCE)
		{
			character.Notify("You moved too far away", "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return;
		}

		RL_MajorCrimeReport report = RL_MajorCrimeReport.Create(refused, suspects, externals, negotiations, hostages);
		if (!report)
		{
			character.Notify("Invalid report", "MAJOR CRIME", 5, RL_NotificationType.ERROR);
			return;
		}

		action.BeginAfterReport(owner, character, report);
	}

	//! Kept until the crime goes public; replaces any older report for the same crime type
	void HoldReport(RL_MajorCrimeType crimeType, notnull RL_MajorCrimeReport report)
	{
		report.m_iHeldUntil = System.GetUnixTime() + REPORT_HOLD_SECONDS;
		m_mHeldReports.Set(crimeType, report);
	}

	void DiscardReport(RL_MajorCrimeType crimeType)
	{
		m_mHeldReports.Remove(crimeType);
	}

	void DiscardAllReports()
	{
		m_mHeldReports.Clear();
	}

	//! Called when the major crime goes public; sends the held report to police like a 911 call
	void ReleaseReport(RL_MajorCrimeType crimeType)
	{
		if (!Replication.IsServer()) return;

		RL_MajorCrimeReport report = m_mHeldReports.Get(crimeType);
		if (!report) return;
		m_mHeldReports.Remove(crimeType);

		if (System.GetUnixTime() > report.m_iHeldUntil) return;

		RL_Utils.NotifyAllPolice(report.BuildDispatchMessage(), "Major Crime Report", "911 Call", report.m_vLocation, -1, "Anonymous Caller", DISPATCH_AUTO_RESOLVE_SECONDS, 0);
	}

	protected void RemovePendingForCharacter(string characterId)
	{
		array<int> toRemove = {};
		foreach (int requestId, RL_MajorCrimePendingStart pending : m_mPending)
		{
			if (pending.m_sCharacterId == characterId)
				toRemove.Insert(requestId);
		}
		foreach (int requestId : toRemove)
		{
			m_mPending.Remove(requestId);
		}
	}

	protected void PruneExpired()
	{
		int now = System.GetUnixTime();
		array<int> toRemove = {};
		foreach (int requestId, RL_MajorCrimePendingStart pending : m_mPending)
		{
			if (now > pending.m_iExpiresAt)
				toRemove.Insert(requestId);
		}
		foreach (int requestId : toRemove)
		{
			m_mPending.Remove(requestId);
		}
	}
}
