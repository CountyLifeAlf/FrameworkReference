modded class SCR_ChimeraCharacter
{
	void OnUseRangefinder()
	{
		if (IsDeleted() || !RL_Utils.CanPerformAction(this))
			return;

		RL_RangefinderComponent rangefinder = RL_RangefinderComponent.FindOnCurrentWeapon(this);
		if (!rangefinder)
			return;

		// checked after the lookup so the key does not use up the anti-spam window on weapons without one
		if (IsSpamming())
			return;

		rangefinder.ShowRange(this);
	}
}
