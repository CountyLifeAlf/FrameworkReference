//! Aircraft tracking hooks (2026-11-11). Every vehicle carries RL_VehicleManagerComponent (Vehicle_Base), so it
//! registers the aircraft with RL_AircraftMarkerManager on the server and removes it when the aircraft is deleted.
modded class RL_VehicleManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (GetGame().InPlayMode() && Replication.IsServer() && RL_AircraftMarkerManager.IsAircraft(owner))
			RL_AircraftMarkerManager.Register(owner);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		RL_AircraftMarkerManager.Unregister(owner);
		super.OnDelete(owner);
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameModeStart()
	{
		super.OnGameModeStart();
		RL_AircraftMarkerManager.EnsureStarted();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);

		RL_AircraftMarkerManager manager = RL_AircraftMarkerManager.GetInstance();
		if (manager)
			manager.OnPlayerConnected(playerId);
	}
}
