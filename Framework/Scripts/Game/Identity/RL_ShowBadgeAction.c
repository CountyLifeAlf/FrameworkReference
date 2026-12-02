//! On characters (Character_Base): an on-duty officer shows their police badge/ID (virtual, live data)
//! to the person they look at. Civilians use the physical card instead (RL_ShowIdentityAction).
class RL_ShowBadgeAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_Owner;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Owner = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Show Badge", pUserEntity);

		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter viewer = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!viewer || !officer || viewer == officer || !officer.IsPolice()) return;
		if (!RL_MedicalUtils.IsAlive(viewer) || !RL_Utils.WithinDistance(viewer, officer, 3)) return;

		RL_IdentityUtils.ShowBadgeToUser(officer, viewer);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Show Badge";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Owner || m_Owner.IsDeleted() || m_Owner == user) return false;
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(user);
		if (!officer || !officer.IsPolice()) return false;
		return RL_MedicalUtils.IsAlive(m_Owner);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
