class RL_CheckCasingAction : ScriptedUserAction
{
	protected RL_BulletCasingComponent m_casingComp;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_casingComp = RL_Comp<RL_BulletCasingComponent>.Find(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_casingComp) return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_casingComp) return false;
		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !m_casingComp) return;

		string calibre = RL_CalibreHelper.GetDisplayName(m_casingComp.GetCalibreType());
		int shotCount = m_casingComp.GetShotCount();
		int timestamp = m_casingComp.GetTimestamp();
		string timeStr = FormatElapsedTime(timestamp);

		string message;
		if (shotCount == 1)
			message = string.Format("Casing found: %1 - 1 round fired, casing is %2", calibre, timeStr);
		else
			message = string.Format("Casings found: %1 - %2 rounds fired, casings are %3", calibre, shotCount, timeStr);

		character.Notify(message, "FORENSICS", 15, RL_NotificationType.PRIMARY);
	}

	protected string FormatElapsedTime(int timestamp)
	{
		if (timestamp <= 0)
			return "cold";

		int now = System.GetUnixTime();
		int diff = now - timestamp;

		if (diff < 60)
			return "freshly hot";
		if (diff < 300)
			return "warm";

		return "cold";
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Examine Bullet Casings";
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
}
