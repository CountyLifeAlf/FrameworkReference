// Electronic Flight Board (pilot's guide) cockpit interactions. Both open RL_QuickReferenceMenu.OpenFlightBoard()
// for the pilot or co-pilot, on that player's machine only (no RPC, no server state).
//  - Helicopters: RL_FlightBoardAction on the dashboard-light context of the NarcosPrefabs helicopter prefabs.
//  - Planes: NarcosAircraft's RL_AircraftCockpitAction kind FLIGHT_BOARD on the throttle quadrant; NarcosAircraft
//    doesn't depend on NarcosLife, so this file fills in its hooks.

//! "Open Flight Board" for helicopters (any vehicle whose pilot seats are PilotCompartmentSlots).
class RL_FlightBoardAction : ScriptedUserAction
{
	protected IEntity m_Owner;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Owner = pOwnerEntity;
	}

	//------------------------------------------------------------------------------------------------
	//! Frame code: one cast chain, no queries.
	override bool CanBeShownScript(IEntity user)
	{
		return IsInCockpitSeat(user, m_Owner);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Open Flight Board";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (pUserEntity != SCR_PlayerController.GetLocalControlledEntity())
			return;
		RL_QuickReferenceMenu.OpenFlightBoard();
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! True when user sits in a pilot seat (pilot or co-pilot) of vehicle.
	static bool IsInCockpitSeat(IEntity user, IEntity vehicle)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character || !vehicle || !character.IsInVehicle())
			return false;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;
		PilotCompartmentSlot slot = PilotCompartmentSlot.Cast(access.GetCompartment());
		return slot && slot.GetVehicle() == vehicle;
	}
}

//! Planes (NarcosAircraft): the FLIGHT_BOARD cockpit action opens the guide.
modded class RL_AircraftCockpitAction
{
	//------------------------------------------------------------------------------------------------
	override protected bool HasFlightBoard()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OpenFlightBoard(IEntity user)
	{
		if (user != SCR_PlayerController.GetLocalControlledEntity())
			return;
		RL_QuickReferenceMenu.OpenFlightBoard();
	}
}
