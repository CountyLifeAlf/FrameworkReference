modded class SCR_ChimeraCharacter
{ 
	protected static const float VEHICLE_SEARCH_RADIUS = 5.0;
	protected static const float EXIT_SIDE_OFFSET = 1.5;
	protected static const float EXIT_WALL_CHECK_DISTANCE = 2;
	protected static const float EXIT_HEIGHT_OFFSET = 0.1;
	protected static const float EXIT_WALL_CHECK_HEIGHT_HIGH = 1.0;
	protected static const float EXIT_WALL_CHECK_HEIGHT_LOW = 0.4;
	protected static const int EXIT_WATCH_DELAY_MS = 3000;
	protected static const int MAX_DOORS_CHECKED = 8;
	
	void GetOutVehicle()
	{
		Rpc(RpcDo_GetOutVehicle);
		if (IsRestrained()) GetGame().GetCallqueue().CallLater(RestrainAgain, 1500, false);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetOutVehicle()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		CompartmentAccessComponent accessComp = GetCompartmentAccessComponent();
		if(!accessComp || !accessComp.IsInCompartment() || accessComp.IsGettingOut()) return;
		
		// Furniture seats (pulled out, seat released by the server): stand on top of the seat
		if (RL_SeatUtils.StandUpOnSeat(this, accessComp))
			return;
		
		if (TryExitToVehicleSide(accessComp))
			return;
		
		if (accessComp.GetOutVehicle(EGetOutType.TELEPORT, -1, false, false))
			return;
		
		vector fallbackPos[4]; 
		accessComp.FindSuitableTeleportLocation(fallbackPos); 
		accessComp.GetOutVehicle_NoDoor(fallbackPos, false, true);
	}
	
	//! Owner client: the player's own exit (Get Out action/keybind) was refused by the engine. Without a
	//! fallback the prompt stays and every press does nothing until the player relogs (seen on the LVFR
	//! firetruck driver, 2026-10-10). Never runs while an exit is already in progress: the teleport
	//! helpers crash the client in that half-exited state.
	bool ExitVehicleFallback(CompartmentAccessComponent accessComp, int doorIndex, string source)
	{
		if (!accessComp || !accessComp.IsInCompartment() || accessComp.IsGettingIn() || accessComp.IsGettingOut()) return false;

		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(this);
		string method;
		if (doorIndex != -1 && accessComp.GetOutVehicle(EGetOutType.TELEPORT, doorIndex, ECloseDoorAfterActions.INVALID, false, true))
			method = "door exit point";
		else if (accessComp.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false, true))
			method = "any door exit point";
		else if (TryExitToVehicleSide(accessComp))
			method = "vehicle side";
		else if (accessComp.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false))
			method = "engine free space";

		PrintFormat("[VehicleExit] %1 exit refused by the engine (vehicle=%2 door=%3); fallback: %4", source, vehicle, doorIndex, method);
		return !method.IsEmpty();
	}

	//! Owner client: call after the engine accepted an exit. Exits that go through a door (the LVFR water-cannon
	//! turret borrows the cab doors) can stall half way if the vehicle is bumped while the door opens: the door
	//! stays open and claimed by this character, IsGettingOut is false, and every further exit is refused or
	//! ignored until relog - and the turret stays unusable for everyone after that. Reproduced with bots
	//! 2026-10-10 (~1 in 60 exits while the truck was being pushed). The only recovery that worked:
	//! interrupt the action queue, close the doors this character holds, then teleport out.
	void WatchVehicleExit(BaseCompartmentSlot slot)
	{
		GetGame().GetCallqueue().Remove(CheckVehicleExit);
		if (slot) GetGame().GetCallqueue().CallLater(CheckVehicleExit, EXIT_WATCH_DELAY_MS, false, slot, false);
	}

	//! Must look stalled on two checks EXIT_WATCH_DELAY_MS apart, so a slow door animation is never interrupted.
	protected void CheckVehicleExit(BaseCompartmentSlot slot, bool confirmed)
	{
		if (IsDeleted() || !slot) return;
		CompartmentAccessComponent accessComp = GetCompartmentAccessComponent();
		if (!accessComp || !accessComp.IsInCompartment() || accessComp.GetCompartment() != slot) return;	// out (or moved seat): fine
		if (accessComp.IsGettingOut() || accessComp.IsGettingIn()) return;	// still animating: never touch that state
		CharacterControllerComponent controller = GetCharacterController();
		if (controller && (controller.IsDead() || controller.IsUnconscious())) return;
		if (!confirmed)
		{
			GetGame().GetCallqueue().CallLater(CheckVehicleExit, EXIT_WATCH_DELAY_MS, false, slot, true);
			return;
		}

		IEntity slotOwner = slot.GetOwner();
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(this);
		accessComp.InterruptVehicleActionQueue(true, true, true);
		int released = ReleaseHeldDoors(accessComp, slotOwner);
		if (vehicle && vehicle != slotOwner) released += ReleaseHeldDoors(accessComp, vehicle);
		PrintFormat("[VehicleExit] exit was accepted but never happened (vehicle=%1); released %2 held door(s), retrying", vehicle, released);
		GetGame().GetCallqueue().CallLater(RetryStalledVehicleExit, 1000, false, slot);
	}

	protected void RetryStalledVehicleExit(BaseCompartmentSlot slot)
	{
		if (IsDeleted() || !slot) return;
		CompartmentAccessComponent accessComp = GetCompartmentAccessComponent();
		if (!accessComp || accessComp.GetCompartment() != slot) return;
		ExitVehicleFallback(accessComp, -1, "stalled exit");
	}

	protected int ReleaseHeldDoors(CompartmentAccessComponent accessComp, IEntity entity)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(entity.FindComponent(BaseCompartmentManagerComponent));
		if (!manager) return 0;
		int released;
		for (int i = 0; i < MAX_DOORS_CHECKED; i++)
		{
			if (!manager.GetDoorInfo(i) && !manager.GetDoorReference(i)) continue;
			if (manager.GetDoorUser(i) != this) continue;
			accessComp.CloseDoor(entity, ECharacterDoorAnimType.NO_CHARACTER_ANIM, i);
			released++;
		}
		return released;
	}

	protected bool TryExitToVehicleSide(CompartmentAccessComponent accessComp)
	{
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(this);
		if (!vehicle || vehicle.IsDeleted())
			return false;
		
		vector exitTransform[4];
		if (!CalculateVehicleSideExitPosition(vehicle, exitTransform))
			return false;
		
		return accessComp.GetOutVehicle_NoDoor(exitTransform, false, true);
	}
	
	protected bool CalculateVehicleSideExitPosition(IEntity vehicle, out vector exitTransform[4])
	{
		vector vehicleTransform[4];
		vehicle.GetTransform(vehicleTransform);
		vector vehiclePos = vehicleTransform[3];
		vector vehicleRight = vehicleTransform[0];
		vector vehicleForward = vehicleTransform[2];
		vector toChar = GetOrigin() - vehiclePos;
		
		float forwardOffset = vector.Dot(toChar, vehicleForward);
		bool preferRightSide = vector.Dot(toChar, vehicleRight) >= 0;
		
		if (TryExitOnSide(vehiclePos, vehicleRight, vehicleForward, forwardOffset, preferRightSide, vehicle, exitTransform))
			return true;
		
		return TryExitOnSide(vehiclePos, vehicleRight, vehicleForward, forwardOffset, !preferRightSide, vehicle, exitTransform);
	}
	
	protected bool TryExitOnSide(vector vehiclePos, vector vehicleRight, vector vehicleForward, float forwardOffset, bool rightSide, IEntity vehicle, out vector exitTransform[4])
	{
		vector sideDir;
		if (rightSide)
			sideDir = vehicleRight;
		else
			sideDir = -vehicleRight;
		vector exitPos = vehiclePos + (sideDir * EXIT_SIDE_OFFSET) + (vehicleForward * forwardOffset);
		exitPos[1] = vehiclePos[1] + EXIT_HEIGHT_OFFSET;
		
		vector wallTraceBase = vehiclePos + (vehicleForward * forwardOffset);
		
		if (IsExitBlockedByWall(wallTraceBase, sideDir, vehicle))
			return false;
		
		Math3D.MatrixIdentity4(exitTransform);
		exitTransform[0] = vehicleForward;
		exitTransform[1] = "0 1 0";
		exitTransform[2] = sideDir;
		exitTransform[3] = exitPos;
		
		return true;
	}
	
	protected bool IsExitBlockedByWall(vector basePos, vector direction, IEntity excludeEntity)
	{
		return IsWallBlocking(basePos, direction, excludeEntity, EXIT_WALL_CHECK_HEIGHT_HIGH) 
			|| IsWallBlocking(basePos, direction, excludeEntity, EXIT_WALL_CHECK_HEIGHT_LOW);
	}
	
	protected bool IsWallBlocking(vector basePos, vector direction, IEntity excludeEntity, float height)
	{
		vector start = basePos;
		start[1] = start[1] + height;
		TraceParam trace = new TraceParam();
		trace.Start = start;
		trace.End = start + (direction * EXIT_WALL_CHECK_DISTANCE);
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.Exclude = excludeEntity;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		
		return GetWorld().TraceMove(trace, null) < 1.0;
	} 
	
	void PutCharacterInVehicle(RplId vehicleRplId, RplId targetCharacterRplId)
	{
		Rpc(RpcAsk_PutCharacterInVehicle, vehicleRplId, targetCharacterRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PutCharacterInVehicle(RplId vehicleRplId, RplId targetCharacterRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PutCharacterInVehicle", this);
		if (IsDeleted()) return;
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted())
		{
			Print("Cancel PutCharacterInVehicle. Vehicle not found", LogLevel.ERROR);
			return;
		}
		
		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetCharacterRplId);
		if (!targetEntity)
		{
			Print("Cancel PutCharacterInVehicle. Target character not found", LogLevel.ERROR);
			return;
		}
		
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(targetEntity);
		if (!targetCharacter)
		{
			Print("Cancel PutCharacterInVehicle. Target is not a character", LogLevel.ERROR);
			return;
		}
		
		// Verify distance between target and vehicle
		//Print("[RL_VehicleCharacter] RpcAsk_PutCharacterInVehicle GetOrigin");
		float distance = vector.Distance(targetEntity.GetOrigin(), vehicle.GetOrigin());
		if (distance > VEHICLE_SEARCH_RADIUS)
		{
			Print("Cancel PutCharacterInVehicle. Vehicle too far from target", LogLevel.ERROR);
			return;
		}
		
		// Verify user permissions
		if (IsPolice() && targetCharacter.IsHandcuffed())
		{
			// Police can put handcuffed people in vehicles
		}
		else if (targetCharacter.IsZiptied())
		{
			// Anyone can put ziptied people in vehicles
		}
		else
		{
			Print("Cancel PutCharacterInVehicle. Invalid permissions", LogLevel.ERROR);
			return;
		}
		
		// Stop escort if active
		if (targetCharacter.GetEscortState())
		{
			targetCharacter.ForceStopEscortAction();
		}

		targetCharacter.CancelGestures(false);
		
		// Put character in vehicle
		SCR_CompartmentAccessComponent compartmentAccess = RL_Comp<SCR_CompartmentAccessComponent>.Find(targetEntity);
		if (!compartmentAccess) return;
		// Passing null makes move in vehicle use any slot, but try to find a prisoner slot first
		BaseCompartmentSlot prisonerSlot = FindPrisonerCompartment(vehicle);
		compartmentAccess.MoveInVehicle(vehicle, ECompartmentType.CARGO, false, prisonerSlot);
	}
	
	protected BaseCompartmentSlot FindPrisonerCompartment(IEntity vehicle)
	{
		if (!vehicle || vehicle.IsDeleted()) return null;
		
		BaseCompartmentManagerComponent compMgr = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!compMgr) return null;
		
		array<BaseCompartmentSlot> compartments = {};
		compMgr.GetCompartments(compartments);
		
		foreach (BaseCompartmentSlot slot : compartments)
		{
			if (!slot || slot.IsOccupied()) continue;
			
			string uniqueName = slot.GetCompartmentUniqueName();
			if (!uniqueName || uniqueName.IsEmpty()) continue;
			
			uniqueName.ToLower();
			if (uniqueName.Contains("prisoner")) return slot;
		}
		
		return null;
	}
}