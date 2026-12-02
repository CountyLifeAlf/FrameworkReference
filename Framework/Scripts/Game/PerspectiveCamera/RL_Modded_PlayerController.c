modded class SCR_PlayerController
{
	protected RL_CameraStateComponent m_pStateComponent;

	void ToggleCustomCamera()
	{
		return;
		IEntity player = GetControlledEntity();
		if (!player)
			return;

		m_pStateComponent = RL_Comp<RL_CameraStateComponent>.Find(player);
		if (!m_pStateComponent)
			return;

		bool newState = !m_pStateComponent.IsCustomCameraActive();
		m_pStateComponent.SetCustomCameraActive(newState);

		SCR_CharacterCameraHandlerComponent camHandler = RL_Comp<SCR_CharacterCameraHandlerComponent>.Find(player);
		if (!camHandler)
			return;

		bool currentView = camHandler.IsInThirdPerson();
		camHandler.SetThirdPerson(!currentView);

		GetGame().GetCallqueue().CallLaterByName(this, "RestoreCameraState", 10, false, camHandler, currentView);
	}

	void RestoreCameraState(SCR_CharacterCameraHandlerComponent camHandler, bool viewState)
	{
		return;
		if (!camHandler)
			return;

		camHandler.SetThirdPerson(viewState);
	}
}
