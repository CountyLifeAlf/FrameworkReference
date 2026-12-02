//! The vanilla tool strip on the left of the map (ruler, compass, watch, pencil, ...) stays hidden: the map legend
//! (RL_MapLegendComponent) takes that spot, and its header has the center-on-me button the strip used to hold.
//! The tools keep their own shortcuts (compass K, watch O, protractor B, pencil N and their D-pad binds).
modded class SCR_MapToolMenuUI
{
	//------------------------------------------------------------------------------------------------
	override protected void SetUIVisible(bool state)
	{
		super.SetUIVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! D-pad left would focus buttons nobody can see
	override void SetToolMenuFocused(bool state)
	{
		if (state)
			return;
		super.SetToolMenuFocused(state);
	}
}
