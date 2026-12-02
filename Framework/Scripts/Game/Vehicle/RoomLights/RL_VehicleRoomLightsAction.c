//! Narcos: the one room lights action (RL_VehicleRoomLightsComponent on the same vehicle). Each press steps
//! off -> white -> red (tactical) -> off; the prompt names the mode the press selects. Runs on the server for whoever
//! pressed it (not local-only, not broadcast); the mode replicates through the component.
[BaseContainerProps()]
class RL_VehicleRoomLightsAction : ScriptedUserAction
{
	protected RL_VehicleRoomLightsComponent m_RoomLights;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_RoomLights = RL_VehicleRoomLightsComponent.Cast(pOwnerEntity.FindComponent(RL_VehicleRoomLightsComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (m_RoomLights && Replication.IsServer())
			m_RoomLights.RL_CycleMode_S();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_RoomLights)
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		return !character || !SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return m_RoomLights != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_RoomLights)
			return false;

		int next = m_RoomLights.RL_GetNextMode();
		if (next == RL_VehicleRoomLightsComponent.RL_MODE_WHITE)
			outName = "Room lights: white";
		else if (next == RL_VehicleRoomLightsComponent.RL_MODE_RED)
			outName = "Room lights: red (tactical)";
		else
			outName = "Room lights: off";

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
