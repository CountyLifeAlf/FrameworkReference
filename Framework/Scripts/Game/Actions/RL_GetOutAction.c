modded class SCR_GetOutAction : SCR_CompartmentUserAction
{

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("SCR_GetOutAction", pUserEntity);
		
		if (!pOwnerEntity)
		{
			Print("[SCR_GetOutAction] No Owner Entity Returning");
			return;
		}
		
		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character)
		{
			Print("[SCR_GetOutAction] No Character Returning");
			return;
		}
		
		/*CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsUnconscious())
		{
			Print("[SCR_GetOutAction] Character Is Unconscious Returning");
			return;
		}*/

		
		BaseCompartmentSlot targetCompartment = GetCompartmentSlot();
		if (!targetCompartment)
		{
			Print("[SCR_GetOutAction] No Target Compartment Returning");
			return;
		}
		
		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess)
		{
			Print("[SCR_GetOutAction] No Compartment Access Component Returning");
			return;
		}
		
		SCR_ChimeraCharacter scrCharacter = SCR_ChimeraCharacter.Cast(character);
		BaseCompartmentSlot slot = compartmentAccess.GetCompartment();
		// Furniture seats: stand up on top of the seat, not at the prefab's exit point beside it
		if (RL_SeatUtils.StandUpOnSeat(character, compartmentAccess))
		{
			if (scrCharacter) scrCharacter.WatchVehicleExit(slot);
			return;
		}

		int doorIndex = GetRelevantDoorIndex(pUserEntity);
		if (!compartmentAccess.GetOutVehicle(EGetOutType.ANIMATED, doorIndex, ECloseDoorAfterActions.RETURN_TO_PREVIOUS_STATE, false))
		{
			// Animated exit refused (blocked door path, door in use, seat/turret setup): fall back instead of
			// leaving the player stuck. (The old FindSuitableTeleportLocation fallback stays removed.)
			if (scrCharacter && scrCharacter.ExitVehicleFallback(compartmentAccess, doorIndex, "SCR_GetOutAction"))
				scrCharacter.WatchVehicleExit(slot);
			return;
		}

		// Accepted is not the same as done: re-check in a few seconds (see WatchVehicleExit)
		if (scrCharacter) scrCharacter.WatchVehicleExit(slot);
		super.PerformAction(pOwnerEntity, pUserEntity);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character)
		{
			//Print("[SCR_GetOutAction] No Character Returning");
			return false;
		}
		
		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsUnconscious())
		{
			//Print("[SCR_GetOutAction] Character Is Unconscious Returning");
			return false;
		}

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess)
		{
			//Print("[SCR_GetOutAction] No Compartment Access Component Returning");
			return false;
		}
		
		if (!compartmentAccess.IsInCompartment())
		{
			//Print("[SCR_GetOutAction] Not In Compartment Returning");
			return false;
		}
		
		if (compartmentAccess.IsGettingIn() || compartmentAccess.IsGettingOut())
		{
			//Print("[SCR_GetOutAction] Already Getting In Or Out Returning");
			return false;
		}
		
		BaseCompartmentSlot compartment = compartmentAccess.GetCompartment();
		if (!compartment)
		{
			//Print("[SCR_GetOutAction] No Compartment Returning");
			return false;
		}

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		IEntity eOwnerRoot = eOwner.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted()) return false;

		// Do not allow plain GetOut with speeds higher than 15 km/phys
		Vehicle vehicle = Vehicle.Cast(eOwnerRoot);
		
		if (vehicle)
		{
			Physics phys = vehicle.GetPhysics();
			
			if (phys) 
			{
				vector velocity = phys.GetVelocity();

				if ((velocity.LengthSq()) > MAX_GETOUT_SPEED_METER_PER_SEC_SQ)
				{
					//Print("[SCR_GetOutAction] Vehicle Speed Too High Returning");
					return false;
				}
			}

			// Disallow GetOut when flying is above 3 meters
			HelicopterControllerComponent helicopterController = HelicopterControllerComponent.Cast(vehicle.GetVehicleController());
			if (helicopterController)
			{
				VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(helicopterController.GetBaseSimulation());
				if (simulation && simulation.GetAltitudeAGL() > MAX_GETOUT_ALTITUDE_AGL_METERS)
				{
					//Print("[SCR_GetOutAction] Helicopter Altitude Too High Returning");
					return false;
				}
			}
		}
		
		BaseCompartmentSlot thisCompartment = GetCompartmentSlot();
		return thisCompartment == compartment;
	}	
	
	
};
