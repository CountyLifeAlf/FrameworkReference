//! Water-cannon turret seat (Fennek_turretswat.et on the LVFR firetruck; Fennek_turretbearcat.et inherits it).
//! The seat used to borrow its carrier's cab doors: get-in played the BTR climb animation from a cab door up to
//! the roof, and get-out teleported to a cab-door exit point. A blocked, bumped or claimed door left the player
//! refused, or half in and half out until relog (see SCR_ChimeraCharacter.WatchVehicleExit). These two actions
//! never touch a door: get-in teleports straight into the seat, get-out teleports to clear ground beside the carrier.

class RL_TurretGetInAction : SCR_GetInUserAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("RL_TurretGetInAction", pUserEntity);
		if (!pOwnerEntity || !pUserEntity) return;

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character || SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character)) return;

		BaseCompartmentSlot slot = GetCompartmentSlot();
		if (!slot || slot.GetOccupant()) return;
		if (slot.IsReserved() && !slot.IsReservedBy(pUserEntity)) return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess || compartmentAccess.IsInCompartment() || compartmentAccess.IsGettingIn() || compartmentAccess.IsGettingOut()) return;

		// Intentionally no super.PerformAction(): the parent issues the animated, door-based get-in.
		// forceTeleport ignores the door index, so no door is opened or claimed.
		if (!compartmentAccess.GetInVehicle(pOwnerEntity, slot, true, -1, ECloseDoorAfterActions.INVALID, false))
		{
			Print("[TurretAccess] get-in refused by the engine (turret=" + string.Format("%1", pOwnerEntity) + ")");
			return;
		}

		// Accepted is not the same as seated: confirm it (see RL_TurretEntryWatch)
		if (pUserEntity == SCR_PlayerController.GetLocalControlledEntity())
			RL_TurretEntryWatch.Start(pUserEntity, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! Not super: vanilla's last gate (CanGetInCompartmentViaDoor) checks a door entry path this seat no longer
	//! has. The other vanilla and Narcos get-in rules are repeated here, cheapest first (frame code).
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;
		if (m_DamageManager && m_DamageManager.GetState() == EDamageState.DESTROYED) return false;

		BaseCompartmentSlot slot = GetCompartmentSlot();
		if (!slot) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character)) return false;
		if (!character.GetCompartmentAccessComponent()) return false;

		if (slot.GetOccupant())
		{
			SetCannotPerformReason("#AR-UserAction_SeatOccupied");
			return false;
		}

		if (slot.IsReserved() && !slot.IsReservedBy(user))
		{
			SetCannotPerformReason("#AR-Campaign_Action_CannotEnterVehicle-UC");
			return false;
		}

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (controller && controller.IsLoitering())
		{
			SetCannotPerformReason("You can't do this while loitering");
			return false;
		}

		if (!IsJobAllowed(character))
		{
			SetCannotPerformReason(WRONG_JOB);
			return false;
		}

		if (m_pLockComp && m_pLockComp.IsLocked(user, slot))
		{
			SetCannotPerformReason(m_pLockComp.GetCannotPerformReason(user));
			return false;
		}

		Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(GetOwner(), true));
		if (!vehicle || vehicle.IsDeleted()) return true;

		Faction characterFaction = character.GetFaction();
		Faction vehicleFaction = vehicle.GetFaction();
		if (characterFaction && vehicleFaction && characterFaction.IsFactionEnemy(vehicleFaction))
		{
			SetCannotPerformReason("#AR-UserAction_SeatHostile");
			return false;
		}

		RL_VehicleManagerComponent vehicleMgr = vehicle.GetManagerComp();
		if (vehicleMgr && vehicleMgr.IsLocked(user))
		{
			SetCannotPerformReason("Locked");
			return false;
		}

		if (vehicleMgr && vehicleMgr.IsOnTowTruck())
		{
			SetCannotPerformReason("Vehicle is on tow truck");
			return false;
		}

		return true;
	}
}

//! Owner client: confirms a teleport get-in actually seated the player. A teleport entry finishes within a frame
//! or two, so one still "getting in" on two checks CHECK_MS apart is stalled - the half-entered state that used
//! to need a relog (controls locked, prompt gone, every action refused). Recovery: interrupt the vehicle action
//! queue, which either lets the entry finish or drops it, then re-check. Static, ID-only context: nothing here
//! holds the character, and a respawned or deleted character simply ends the watch.
class RL_TurretEntryWatch
{
	protected static const int CHECK_MS = 1500;
	protected static const int RECHECK_MS = 1000;

	//------------------------------------------------------------------------------------------------
	static void Start(IEntity character, IEntity turret)
	{
		if (!character || !turret) return;
		RplId characterId = EPF_NetworkUtils.GetRplId(character);
		if (characterId == RplId.Invalid()) return;

		// The turret travels as a log label only; nothing is ever done to it
		string turretId = string.Format("%1", turret);
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(Check);
		queue.Remove(CheckAfterInterrupt);
		queue.CallLater(Check, CHECK_MS, false, characterId, turretId, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Check(RplId characterId, string turretId, bool confirmed)
	{
		CompartmentAccessComponent compartmentAccess;
		SCR_ChimeraCharacter character = ResolveLocal(characterId, compartmentAccess);
		if (!character) return;

		if (!compartmentAccess.IsGettingIn())
		{
			if (compartmentAccess.IsInCompartment())
				LogIfDetached(character, compartmentAccess, turretId);
			else
				Print("[TurretAccess] get-in was accepted but dropped by the engine (turret=" + turretId + "); player is free");
			return;
		}

		if (!confirmed)
		{
			GetGame().GetCallqueue().CallLater(Check, CHECK_MS, false, characterId, turretId, true);
			return;
		}

		Print("[TurretAccess] get-in stalled for " + (CHECK_MS * 2) + " ms (turret=" + turretId + ", inCompartment=" + compartmentAccess.IsInCompartment().ToString() + "); interrupting");
		compartmentAccess.InterruptVehicleActionQueue(true, true, true);
		GetGame().GetCallqueue().CallLater(CheckAfterInterrupt, RECHECK_MS, false, characterId, turretId);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckAfterInterrupt(RplId characterId, string turretId)
	{
		CompartmentAccessComponent compartmentAccess;
		SCR_ChimeraCharacter character = ResolveLocal(characterId, compartmentAccess);
		if (!character) return;

		if (compartmentAccess.IsGettingIn())
		{
			// Never teleport out of a half-entered state (the exit helpers crash the client there, see
			// SCR_ChimeraCharacter.ExitVehicleFallback). Log loudly so the case can be reproduced.
			Print("[TurretAccess] get-in still stalled after interrupt (turret=" + turretId + ", inCompartment=" + compartmentAccess.IsInCompartment().ToString() + ")", LogLevel.ERROR);
			RL_Utils.Notify("Getting into the water cannon got stuck. Press Get Out, or relog if that does nothing.", "Water Cannon", 8, RL_NotificationType.ERROR);
			return;
		}

		if (compartmentAccess.IsInCompartment())
		{
			Print("[TurretAccess] stalled get-in recovered: seated (turret=" + turretId + ")");
			LogIfDetached(character, compartmentAccess, turretId);
			return;
		}

		Print("[TurretAccess] stalled get-in recovered: entry dropped, player is free (turret=" + turretId + ")");
		RL_Utils.Notify("Couldn't get into the water cannon. Try again.", "Water Cannon", 5, RL_NotificationType.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! Diagnostic only: a seated character should be attached under the vehicle hierarchy. Logged, never acted on,
	//! until in-game logs show what a broken seat looks like.
	protected static void LogIfDetached(SCR_ChimeraCharacter character, CompartmentAccessComponent compartmentAccess, string turretId)
	{
		if (character.GetParent()) return;
		BaseCompartmentSlot slot = compartmentAccess.GetCompartment();
		IEntity slotOwner;
		if (slot) slotOwner = slot.GetOwner();
		Print("[TurretAccess] seated but not attached to any parent (turret=" + turretId + ", slotOwner=" + string.Format("%1", slotOwner) + ")", LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! The watched character only while it is still this client's living, controlled character.
	protected static SCR_ChimeraCharacter ResolveLocal(RplId characterId, out CompartmentAccessComponent compartmentAccess)
	{
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(characterId);
		if (!entity || entity.IsDeleted() || entity != SCR_PlayerController.GetLocalControlledEntity()) return null;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character) return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && (controller.IsDead() || controller.IsUnconscious())) return null;

		compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess) return null;
		return character;
	}
}

class RL_TurretGetOutAction : SCR_GetOutAction
{
	protected static const float EXIT_SIDE_GAP = 0.8;		// beyond the carrier's bounds
	protected static const float EXIT_REAR_GAP = 1.0;
	protected static const float EXIT_SEARCH_ABOVE = 0.5;	// ground search starts this far above the carrier's roof
	protected static const float EXIT_MAX_STEP = 2.0;		// ground this far above/below the carrier's floor is not a valid exit
	protected static const float EXIT_BODY_RADIUS = 0.4;
	protected static const float EXIT_HEADROOM = 1.8;
	protected static const float EXIT_CHECK_HEIGHT_LOW = 0.4;
	protected static const float EXIT_CHECK_HEIGHT_HIGH = 1.2;

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("RL_TurretGetOutAction", pUserEntity);
		if (!pOwnerEntity) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsUnconscious()) return;

		BaseCompartmentSlot slot = GetCompartmentSlot();
		if (!slot) return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess || compartmentAccess.GetCompartment() != slot) return;
		if (compartmentAccess.IsGettingIn() || compartmentAccess.IsGettingOut()) return;

		// Intentionally no super.PerformAction(): the parent issues an animated, door-based get-out.
		bool exited;
		vector exitTransform[4];
		if (FindExitTransform(character, pOwnerEntity, exitTransform))
			exited = compartmentAccess.GetOutVehicle_NoDoor(exitTransform, false, false);

		if (!exited)
			exited = character.ExitVehicleFallback(compartmentAccess, -1, "RL_TurretGetOutAction");

		// Accepted is not the same as done: re-check in a few seconds
		if (exited) character.WatchVehicleExit(slot);
	}

	//------------------------------------------------------------------------------------------------
	//! Clear standing spot on the ground beside the carrier, level with the turret: the side the player is
	//! looking toward first, then the other side, then behind the carrier. Runs once per press, never per frame.
	protected bool FindExitTransform(IEntity character, IEntity turret, out vector exitTransform[4])
	{
		IEntity carrier = turret.GetRootParent();
		if (!carrier || carrier.IsDeleted()) return false;

		vector carrierTransform[4];
		carrier.GetWorldTransform(carrierTransform);
		vector mins, maxs;
		carrier.GetBounds(mins, maxs);

		array<IEntity> exclude = {};
		CollectHierarchy(carrier, exclude);
		if (!exclude.Contains(character)) exclude.Insert(character);

		vector turretLocal = carrier.CoordToLocal(turret.GetOrigin());
		float z = Math.Clamp(turretLocal[2], mins[2] + EXIT_BODY_RADIUS, maxs[2] - EXIT_BODY_RADIUS);
		float top = maxs[1] + EXIT_SEARCH_ABOVE;

		vector cameraTransform[4];
		character.GetWorld().GetCurrentCamera(cameraTransform);
		float lookSide = 1;
		if (vector.Dot(cameraTransform[2], carrierTransform[0]) < 0) lookSide = -1;

		for (int attempt = 0; attempt < 3; attempt++)
		{
			vector edgeLocal, spotLocal;
			if (attempt < 2)
			{
				float side = lookSide;
				if (attempt == 1) side = -lookSide;
				float edgeX = maxs[0];
				if (side < 0) edgeX = mins[0];
				edgeLocal = Vector(edgeX, top, z);
				spotLocal = Vector(edgeX + side * EXIT_SIDE_GAP, top, z);
			}
			else
			{
				edgeLocal = Vector(0, top, mins[2]);
				spotLocal = Vector(0, top, mins[2] - EXIT_REAR_GAP);
			}

			if (TryExitSpot(carrier, mins, carrier.CoordToParent(edgeLocal), carrier.CoordToParent(spotLocal), exclude, exitTransform))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool TryExitSpot(IEntity carrier, vector mins, vector edge, vector spot, array<IEntity> exclude, out vector exitTransform[4])
	{
		vector away = spot - edge;
		away[1] = 0;
		if (away.LengthSq() < 0.01) return false;
		away.Normalize();

		// Ground under the spot, searched from above the roof so a kerb or slope beside the carrier is found
		vector floor = carrier.CoordToParent(Vector(0, mins[1], 0));
		float floorY = floor[1];
		vector groundEnd = spot;
		groundEnd[1] = floorY - EXIT_MAX_STEP;
		IEntity groundEntity;
		float groundHit = Trace(spot, groundEnd, exclude, groundEntity);
		if (groundHit >= 1) return false;

		// A car parked alongside is within EXIT_MAX_STEP of the floor: its roof is not ground (test run 2026-11-01)
		if (groundEntity)
		{
			IEntity groundRoot = groundEntity.GetRootParent();
			if (Vehicle.Cast(groundRoot) || ChimeraCharacter.Cast(groundRoot)) return false;
		}

		vector ground = spot + (groundEnd - spot) * groundHit;
		if (Math.AbsFloat(ground[1] - floorY) > EXIT_MAX_STEP) return false;

		// Room to stand, and nothing between the carrier's side and the spot (wall, parked car)
		vector up = "0 1 0";
		if (Trace(ground + up * 0.2, ground + up * EXIT_HEADROOM, exclude) < 1) return false;
		vector edgeAtGround = edge;
		edgeAtGround[1] = ground[1];
		vector target = ground + away * EXIT_BODY_RADIUS;
		if (Trace(edgeAtGround + up * EXIT_CHECK_HEIGHT_LOW, target + up * EXIT_CHECK_HEIGHT_LOW, exclude) < 1) return false;
		if (Trace(edgeAtGround + up * EXIT_CHECK_HEIGHT_HIGH, target + up * EXIT_CHECK_HEIGHT_HIGH, exclude) < 1) return false;

		Math3D.DirectionAndUpMatrix(away, up, exitTransform);
		exitTransform[3] = ground + up * 0.05;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected float Trace(vector start, vector end, array<IEntity> exclude, out IEntity hitEntity = null)
	{
		TraceParam trace = new TraceParam();
		trace.Start = start;
		trace.End = end;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.ExcludeArray = exclude;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		float hit = GetGame().GetWorld().TraceMove(trace, null);
		hitEntity = trace.TraceEnt;
		return hit;
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectHierarchy(IEntity entity, array<IEntity> into)
	{
		into.Insert(entity);
		IEntity child = entity.GetChildren();
		while (child)
		{
			CollectHierarchy(child, into);
			child = child.GetSibling();
		}
	}
}
