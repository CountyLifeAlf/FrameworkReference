//! A seat point resolved to world space. Short-lived: build, use, drop. Never store one.
sealed class RL_SeatCandidate : Managed
{
	IEntity m_Furniture;
	ref RL_SeatPoint m_Point;	// ref: row points on embedded prefabs are rebuilt per lookup
	vector m_vTransform[4];
	string m_sKey;
}

//! Seat lookup shared by the client (choosing a seat) and the server (re-finding it from scratch).
sealed class RL_SeatUtils
{
	static const ResourceName CONFIG = "{090EBCBFD10708C8}Scripts/Game/Seating/RL_SeatConfig.conf";

	protected static const float STAND_UP_MAX_STEP = 0.6;	// top surface this far above the seat point is still the seat (one box over a whole sofa)
	protected static const float STAND_UP_SEARCH_BELOW = 0.3;
	protected static const float STAND_UP_LIFT = 0.05;
	protected static const float STAND_UP_HEADROOM = 1.8;

	protected static ref RL_SeatConfig s_Config;
	protected static bool s_bConfigLoaded;

	protected static ref array<IEntity> s_aFound = {};
	protected static RL_SeatConfig s_QueryConfig;

	//------------------------------------------------------------------------------------------------
	static RL_SeatConfig GetConfig()
	{
		if (s_bConfigLoaded) return s_Config;
		s_bConfigLoaded = true;

		Resource resource = BaseContainerTools.LoadContainer(CONFIG);
		if (resource && resource.IsValid())
			s_Config = RL_SeatConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));

		string error = "config failed to load";
		if (s_Config) error = s_Config.Validate();
		if (!error.IsEmpty())
		{
			Print("[RL_SeatUtils] Seating disabled: " + error, LogLevel.ERROR);
			s_Config = null;
		}
		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! State checks for sitting down. Runs on the client for feedback and again on the server, which decides.
	//! `reason` is only set when the player should be told why.
	static bool CanSit(SCR_ChimeraCharacter character, out string reason)
	{
		reason = string.Empty;
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return false;
		if (!RL_MedicalUtils.IsAlive(character) || character.IsStunned()) return false;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller) return false;

		if (character.IsRestrained())
		{
			reason = "You can't sit down while restrained.";
			return false;
		}
		if (character.GetEscortState() || character.GetEscortVehicle() != null)
		{
			reason = "You can't sit down during an escort.";
			return false;
		}
		if (character.IsSurendering())
		{
			reason = "Put your hands down first.";
			return false;
		}
		if (controller.IsLoitering() || controller.IsPlayingGesture())
		{
			reason = "Finish your current animation first.";
			return false;
		}

		if (character.IsInVehicle()) return false;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access || access.IsGettingIn() || access.IsGettingOut()) return false;
		if (controller.IsSwimming() || controller.IsFalling() || controller.IsClimbing()) return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Closest configured seat point within the use distance of `origin`, optionally the one nearest `wanted`.
	//! Seats that already have a spawned seat entity are skipped.
	static RL_SeatCandidate FindSeat(vector origin, vector wanted = vector.Zero, float wantedTolerance = 0)
	{
		RL_SeatConfig config = GetConfig();
		if (!config || !config.m_bEnabled) return null;

		s_aFound.Clear();
		s_QueryConfig = config;
		GetGame().GetWorld().QueryEntitiesBySphere(origin, config.m_fSearchRadius, AddFurniture, FilterFurniture);
		s_QueryConfig = null;

		RL_SeatCandidate best;
		float bestScore = float.MAX;
		float useDistSq = config.m_fUseDistance * config.m_fUseDistance;
		bool matchWanted = wanted != vector.Zero;
		float toleranceSq = wantedTolerance * wantedTolerance;

		foreach (IEntity furniture : s_aFound)
		{
			RL_FurnitureSeats seats = config.FindFurniture(furniture);
			if (!seats) continue;

			vector furnitureMat[4];
			furniture.GetWorldTransform(furnitureMat);
			array<ref RL_SeatPoint> points = config.GetSeatPoints(furniture, seats);
			if (!points) continue;

			foreach (RL_SeatPoint point : points)
			{
				if (!point) continue;
				vector seatMat[4];
				GetSeatTransform(furnitureMat, point, seatMat);

				float distSq = vector.DistanceSqXZ(origin, seatMat[3]);
				if (distSq > useDistSq || Math.AbsFloat(origin[1] - seatMat[3][1]) > 1.5) continue;

				float score = distSq;
				if (matchWanted)
				{
					score = vector.DistanceSq(wanted, seatMat[3]);
					if (score > toleranceSq) continue;
				}
				if (score >= bestScore) continue;

				if (IsSeatTaken(seatMat[3])) continue;

				if (!best) best = new RL_SeatCandidate();
				best.m_Furniture = furniture;
				best.m_Point = point;
				best.m_sKey = MakeKey(seatMat[3]);
				for (int i = 0; i < 4; i++) best.m_vTransform[i] = seatMat[i];
				bestScore = score;
			}
		}

		s_aFound.Clear();
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Furniture transform x local seat offset/rotation. Scale is stripped so the seat is never scaled.
	static void GetSeatTransform(vector furnitureMat[4], RL_SeatPoint point, out vector seatMat[4])
	{
		vector localMat[4];
		// Editor/slot angles are X Y Z (pitch yaw roll); AnglesToMatrix wants yaw pitch roll.
		Math3D.AnglesToMatrix(Vector(point.m_vAngles[1], point.m_vAngles[0], point.m_vAngles[2]), localMat);
		localMat[3] = point.m_vOffset;
		Math3D.MatrixMultiply4(furnitureMat, localMat, seatMat);
		for (int i = 0; i < 3; i++) seatMat[i] = seatMat[i].Normalized();
	}

	//------------------------------------------------------------------------------------------------
	//! Seat points are fixed in the world, so a rounded world position identifies one.
	static string MakeKey(vector position)
	{
		return string.Format("%1|%2|%3", Math.Round(position[0] * 10), Math.Round(position[1] * 10), Math.Round(position[2] * 10));
	}

	//------------------------------------------------------------------------------------------------
	//! True when someone is in a spawned seat on this point. Works on clients and the server.
	//! A seat that was just emptied and is waiting to be deleted (deletions pause during the
	//! persistence autosave) does not block the point; the server's occupancy map is the authority.
	static bool IsSeatTaken(vector seatPosition)
	{
		if (!RL_SeatComponent.AnyLive()) return false;
		RL_SeatComponent seat = RL_SeatComponent.FindNear(seatPosition, 0.2, true);
		return seat != null;
	}

	//------------------------------------------------------------------------------------------------
	//! True when someone is sitting on (or being seated on) this furniture.
	static bool IsFurnitureOccupied(IEntity furniture)
	{
		// Called from pickup prompts every frame: nobody seated anywhere nearby is the common case
		if (!RL_SeatComponent.AnyLive()) return false;
		if (!furniture || furniture.IsDeleted()) return false;
		RL_SeatConfig config = GetConfig();
		if (!config) return false;
		RL_FurnitureSeats seats = config.FindFurniture(furniture);
		if (!seats) return false;

		vector furnitureMat[4];
		furniture.GetWorldTransform(furnitureMat);
		array<ref RL_SeatPoint> points = config.GetSeatPoints(furniture, seats);
		if (!points) return false;
		foreach (RL_SeatPoint point : points)
		{
			if (!point) continue;
			vector seatMat[4];
			GetSeatTransform(furnitureMat, point, seatMat);
			if (IsSeatTaken(seatMat[3])) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The furniture seat this character is in, or null (not seated, or in a real vehicle).
	static RL_SeatComponent GetOccupiedSeat(IEntity character)
	{
		if (!character || character.IsDeleted()) return null;
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(character);
		if (!vehicle || vehicle.IsDeleted()) return null;
		return RL_Comp<RL_SeatComponent>.Find(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! Leave a furniture seat standing on top of it. Owner client for players, server for server-controlled
	//! characters. False when not in a furniture seat or there is no room above it; the caller then uses
	//! its usual exit. Static here rather than on the character: the vehicle exit code is an earlier
	//! modded layer of SCR_ChimeraCharacter and can't see methods added in this folder.
	static bool StandUpOnSeat(notnull IEntity character, CompartmentAccessComponent access)
	{
		if (character.IsDeleted() || !access || !access.IsInCompartment() || access.IsGettingIn() || access.IsGettingOut()) return false;
		vector exitTransform[4];
		if (!GetStandUpTransform(character, exitTransform)) return false;
		return access.GetOutVehicle_NoDoor(exitTransform, false, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Standing spot on top of the furniture this character is seated on: feet on the seat surface, facing
	//! the way the seat faces. They were just sitting there, so unlike the prefab exit point beside the
	//! furniture it is never inside a table, the next prop or past a wall. False when not in a furniture
	//! seat or something is overhead (bunk bed, shelf, low ceiling): use the usual exit instead.
	//! Runs once per stand-up, never per frame.
	static bool GetStandUpTransform(notnull IEntity character, out vector exitTransform[4])
	{
		RL_SeatComponent seatComp = GetOccupiedSeat(character);
		if (!seatComp) return false;
		IEntity seat = seatComp.GetOwner();
		if (!seat || seat.IsDeleted()) return false;

		vector seatMat[4];
		seat.GetWorldTransform(seatMat);
		vector up = "0 1 0";
		array<IEntity> exclude = {character, seat};

		// Top surface over the seat point, searched from head height down: a trace that starts inside a
		// collider misses it, and some furniture is one box with the seat point inside (Newbank_Sofa).
		// Further than STAND_UP_MAX_STEP above the seat point it is something overhead, not the seat.
		// Furniture without collision keeps the seat point.
		vector feet = seatMat[3];
		vector searchStart = feet + up * STAND_UP_HEADROOM;
		vector searchEnd = feet - up * STAND_UP_SEARCH_BELOW;
		float hit = TraceStandUp(searchStart, searchEnd, exclude);
		if (hit < 1)
		{
			vector surface = searchStart + (searchEnd - searchStart) * hit;
			if (surface[1] - feet[1] > STAND_UP_MAX_STEP) return false;
			feet = surface;
		}
		feet = feet + up * STAND_UP_LIFT;

		if (TraceStandUp(feet + up * 0.1, feet + up * STAND_UP_HEADROOM, exclude) < 1) return false;

		vector forward = seatMat[2];
		forward[1] = 0;
		if (forward.LengthSq() < 0.01) forward = "0 0 1";
		forward.Normalize();

		Math3D.DirectionAndUpMatrix(forward, up, exitTransform);
		exitTransform[3] = feet;
		return true;
	}

	protected static float TraceStandUp(vector start, vector end, array<IEntity> exclude)
	{
		TraceParam trace = new TraceParam();
		trace.Start = start;
		trace.End = end;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.ExcludeArray = exclude;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		return GetGame().GetWorld().TraceMove(trace, null);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool FilterFurniture(IEntity entity)
	{
		if (!entity || entity.IsDeleted() || !s_QueryConfig) return false;
		if (ChimeraCharacter.Cast(entity) || Vehicle.Cast(entity)) return false;
		return s_QueryConfig.FindFurniture(entity) != null;
	}

	protected static bool AddFurniture(IEntity entity)
	{
		s_aFound.Insert(entity);
		return true;
	}
}
