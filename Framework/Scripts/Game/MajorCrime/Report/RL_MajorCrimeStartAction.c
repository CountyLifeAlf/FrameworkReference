//! Base for user actions that start a major crime. The initiator fills in the report form before anything
//! spawns or is consumed; the crime then starts on Send or Refuse (see RL_MajorCrimeReportHelper).
class RL_MajorCrimeStartAction : ScriptedUserAction
{
	//! Major crime this action starts; NONE skips the report form
	RL_MajorCrimeType GetMajorCrimeType() { return RL_MajorCrimeType.NONE; }

	//! RL_MajorSubCrime flag when this action can join a major crime already running (NONE = it never joins)
	int GetMajorSubCrime() { return RL_MajorSubCrime.NONE; }

	//! Title shown on the form and in the police dispatch
	string GetMajorCrimeName() { return RL_MajorCrimeManagerComponent.GetCrimeTypeName(GetMajorCrimeType()); }

	//! Same rules as CanBePerformedScript; re-run on the server when the report is submitted
	bool CanBeginMajorCrime(IEntity owner, IEntity user, out string reason)
	{
		return true;
	}

	//! Server: starts the crime (spawns the tool etc). report is null when no form was needed. Returns true if it started.
	protected bool BeginMajorCrime(IEntity owner, IEntity user, RL_MajorCrimeReport report)
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pOwnerEntity || !pUserEntity || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		if (RL_MajorCrimeReportHelper.GetInstance().RequestReport(this, pOwnerEntity, character))
			return;

		BeginMajorCrime(pOwnerEntity, pUserEntity, null);
	}

	//! Server: called by RL_MajorCrimeReportHelper after the initiator pressed Send or Refuse
	void BeginAfterReport(IEntity owner, SCR_ChimeraCharacter character, RL_MajorCrimeReport report)
	{
		if (!Replication.IsServer()) return;

		string reason;
		if (!CanBeginMajorCrime(owner, character, reason))
		{
			if (!reason.IsEmpty())
				character.Notify(reason, "MAJOR CRIME", 5, RL_NotificationType.WARNING);
			return;
		}

		RL_MajorCrimeType crimeType = GetMajorCrimeType();
		report.m_sCrimeName = GetMajorCrimeName();
		report.m_vLocation = owner.GetOrigin();

		RL_MajorCrimeReportHelper helper = RL_MajorCrimeReportHelper.GetInstance();
		helper.HoldReport(crimeType, report);

		if (!BeginMajorCrime(owner, character, report))
			helper.DiscardReport(crimeType);
	}
}
