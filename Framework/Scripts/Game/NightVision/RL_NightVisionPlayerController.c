modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	override protected void UpdateLocalPlayerController()
	{
		super.UpdateLocalPlayerController();

		if (RL_Utils.IsDedicatedServer() || !m_bIsLocalPlayerController)
			return;

		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
			return;

		// Remove first so a repeated call cannot register a listener twice (two actions per press)
		inputManager.RemoveActionListener("RL_ToggleNightVision", EActionTrigger.DOWN, OnToggleNightVision);
		inputManager.AddActionListener("RL_ToggleNightVision", EActionTrigger.DOWN, OnToggleNightVision);
		inputManager.RemoveActionListener("RL_NightVisionGainUp", EActionTrigger.DOWN, OnNightVisionGainUp);
		inputManager.AddActionListener("RL_NightVisionGainUp", EActionTrigger.DOWN, OnNightVisionGainUp);
		inputManager.RemoveActionListener("RL_NightVisionGainDown", EActionTrigger.DOWN, OnNightVisionGainDown);
		inputManager.AddActionListener("RL_NightVisionGainDown", EActionTrigger.DOWN, OnNightVisionGainDown);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnToggleNightVision()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted())
			return;

		character.ToggleNightVision();
	}

	//------------------------------------------------------------------------------------------------
	//! Gain only acts while the local player's goggles are down (the view is active); local and visual only
	protected void OnNightVisionGainUp()
	{
		RL_NightVisionView.StepGain(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnNightVisionGainDown()
	{
		RL_NightVisionView.StepGain(-1);
	}
}
