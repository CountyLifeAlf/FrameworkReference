class RL_CheckEvidenceAction : ScriptedUserAction
{
	protected RL_EvidenceComponent m_evidenceComp;

	protected static const float DETECTION_CHANCE_CID = 0.9;
	protected static const float DETECTION_CHANCE_DEFAULT = 0.65;
	protected static const float DETECTION_CHANCE_DOC = 0.4;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_evidenceComp = RL_Comp<RL_EvidenceComponent>.Find(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_evidenceComp || !user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !character.IsPolice()) return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_evidenceComp || !user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !character.IsPolice())
		{
			SetCannotPerformReason("Only law enforcement can check for evidence.");
			return false;
		}

		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !character.IsPolice() || !m_evidenceComp) return;

		if (!m_evidenceComp.HasEvidence())
		{
			character.Notify("No evidence found at this location.", "EVIDENCE", 5, RL_NotificationType.ERROR);
			return;
		}

		int timestamp = m_evidenceComp.GetEvidenceTimestamp();
		string timeStr = FormatEvidenceTime(timestamp);
		string message = m_evidenceComp.GetEvidenceMessage();

		if (m_evidenceComp.IsEvidenceUncovered())
		{
			character.Notify(string.Format("Evidence uncovered: %1 (%2)", message, timeStr), "EVIDENCE", 15);
			return;
		}

		float detectionChance = GetDetectionChance(character);

		if (Math.RandomFloat(0, 1) < detectionChance)
		{
			character.Notify(string.Format("Evidence: %1 (%2)", message, timeStr), "EVIDENCE", 15);
		}
		else
		{
			character.Notify("Signs of criminal activity found, but you couldn't gather useful details.", "EVIDENCE", 10, RL_NotificationType.WARNING);
		}

		m_evidenceComp.ConsumeEvidence();
	}

	protected float GetDetectionChance(SCR_ChimeraCharacter character)
	{
		int dept = character.GetPoliceDept();

		switch (dept)
		{
			case EPoliceDept.CID:
				return DETECTION_CHANCE_CID;
			case EPoliceDept.DOC:
				return DETECTION_CHANCE_DOC;
		}

		return DETECTION_CHANCE_DEFAULT;
	}

	protected string FormatEvidenceTime(int timestamp)
	{
		if (timestamp <= 0)
			return "unknown time";

		int now = System.GetUnixTime();
		int diff = now - timestamp;

		if (diff < 60)
			return "moments ago";
		if (diff < 3600)
			return string.Format("%1 minutes ago", (diff / 60));

		return string.Format("%1 hours ago", (diff / 3600));
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Check for Evidence";
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
};
