//! RL_PullOutVehicle on furniture seats: same rules as vehicles (police, medics, civs for ziptied
//! occupants, enforced per occupant in RL_PullOutVehicle.PerformAction on the server), seat wording,
//! and never offered to the person sitting in it.
class RL_PullOutSeatAction : RL_PullOutVehicle
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Pull out of seat";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character || character.IsInVehicle()) return false;
		return super.CanBeShownScript(user);
	}
}
