//! NARCOS_TeleportGetOutAction (NarcosVehicles: passenger van, BearCat benches and water-cannon turret,
//! firetruck benches) tried the door exit and then "any door" and silently stopped if the engine
//! refused both, leaving the player seated with a prompt that does nothing. Same attempts first,
//! then the shared fallback chain.
modded class NARCOS_TeleportGetOutAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsUnconscious()) return;

		if (!GetCompartmentSlot()) return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess) return;

		// Unchanged first attempt: teleport to this door's exit point.
		BaseCompartmentSlot slot = compartmentAccess.GetCompartment();
		int doorIndex = GetRelevantDoorIndex(pUserEntity);
		if (compartmentAccess.GetOutVehicle(EGetOutType.TELEPORT, doorIndex, ECloseDoorAfterActions.RETURN_TO_PREVIOUS_STATE, false, true)
			|| character.ExitVehicleFallback(compartmentAccess, doorIndex, "NARCOS_TeleportGetOutAction"))
			character.WatchVehicleExit(slot);
	}
}
