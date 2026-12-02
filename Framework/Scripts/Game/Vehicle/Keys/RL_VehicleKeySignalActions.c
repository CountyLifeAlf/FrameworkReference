//! Hold-to-move signal controls (the Cascadia slide-outs) that only the owner and key holders may use.
//! These actions aren't local-only, so the server verifies CanBePerformed too (BaseUserAction docs), with the
//! keys it loaded from EPF.
class RL_VehicleKeySignalIncreaseAction : SCR_ScriptedSignalUserActionIncrease
{
	protected ref RL_VehicleKeyGate m_KeyGate = new RL_VehicleKeyGate();

	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		if (m_KeyGate.HasKeysCached(GetOwner(), user))
			return true;

		SetCannotPerformReason(RL_VehicleKeyGate.GetNoKeysReason());
		return false;
	}
}

class RL_VehicleKeySignalDecreaseAction : SCR_ScriptedSignalUserActionDecrease
{
	protected ref RL_VehicleKeyGate m_KeyGate = new RL_VehicleKeyGate();

	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		if (m_KeyGate.HasKeysCached(GetOwner(), user))
			return true;

		SetCannotPerformReason(RL_VehicleKeyGate.GetNoKeysReason());
		return false;
	}
}
