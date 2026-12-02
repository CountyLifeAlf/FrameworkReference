//! How a tow truck carries what it loads. Prefabs store the names: never rename a value, add new ones at the end.
enum RL_ETowCarryMode
{
	FLATBED = 0,	//!< The whole vehicle rides on Loaded Location.
	NOSE_LIFT = 1	//!< An aircraft's tow point rides on Loaded Location, its main wheels stay on the ground.
}

class RL_TowTruckComponentClass : ScriptComponentClass {}

class RL_TowTruckComponent: ScriptComponent {
	[Attribute("1", desc: "Can tag and load land vehicles (cars, trucks)", category: "Tow Truck")]
	protected bool m_bCanTowCar;

	[Attribute("1", desc: "Can tag and load boats", category: "Tow Truck")]
	protected bool m_bCanTowBoat;

	[Attribute("1", desc: "Can tag and load aircraft (planes and helicopters)", category: "Tow Truck")]
	protected bool m_bCanTowAircraft;

	[Attribute("1", desc: "Only DPW members can tag, load and unload with this truck", category: "Tow Truck")]
	protected bool m_bDpwOnly;

	[Attribute("0", UIWidgets.ComboBox, desc: "Flatbed: the whole vehicle rides on Loaded Location. Nose lift: the aircraft's RL_TowPointComponent lift point rides on Loaded Location, its main wheels stay on the ground, and its front comes down behind Unload Location.", category: "Tow Truck", enums: ParamEnumArray.FromEnum(RL_ETowCarryMode))]
	protected RL_ETowCarryMode m_eCarryMode;

	[Attribute("75", desc: "Nose lift: largest angle in degrees between the towed aircraft and the tug", params: "10 89 1", category: "Tow Truck")]
	protected float m_fMaxTowYawDeg;

	[Attribute("1", desc: "Nose lift, reversing: how fast the aircraft's heading eases back towards the tug's, as a share of how fast pulling straightens it (0 = it holds its angle)", params: "0 3 0.05", category: "Tow Truck")]
	protected float m_fReverseAlign;

	[Attribute("30", desc: "Nose lift: the aircraft can't be unloaded at a larger angle to the tug (degrees); straighten it first", params: "5 89 1", category: "Tow Truck")]
	protected float m_fMaxUnloadYawDeg;

	[Attribute(defvalue:"20", desc: "Max Distance vehicle can be from truck to load", category: "Tow Truck")]
	protected float m_fLoadDistance;

	[Attribute(defvalue:"80", desc: "Max Distance vehicle in water can be from truck to load", category: "Tow Truck")]
	protected float m_fLoadDistanceInWater;

	[Attribute(desc: "Location for Loaded", category: "Tow Truck")]
	protected ref PointInfo m_LoadedLocation;

	[Attribute(desc: "Location for Unload", category: "Tow Truck")]
	protected ref PointInfo m_UnloadLocation;

	[Attribute(desc: "Alt Location for Unload", category: "Tow Truck")]
	protected ref PointInfo m_UnloadLocationAlt;

	//! Seconds between a client's lookups of a loaded vehicle that has not streamed in yet.
	protected static const float LOADED_VEHICLE_RESOLVE_INTERVAL = 0.5;
	//! Milliseconds between the server's streaming-position updates for the loaded vehicle.
	protected static const int LOADED_VEHICLE_NODE_INTERVAL_MS = 500;
	//! Squared distance (1 m) the loaded vehicle must move before the server updates its streaming position.
	protected static const float LOADED_VEHICLE_NODE_MIN_MOVE_SQ = 1;
	//! Milliseconds after a client streams a truck in before it checks once more for a vehicle already on it.
	protected static const int STREAM_IN_CHECK_MS = 1000;

	[RplProp()]
	protected RplId m_TaggedVehicleRplId;
	[RplProp(onRplName: "OnLoadedVehicleChanged")]
	protected RplId m_LoadedVehicleRplId;
	[RplProp()]
	protected float m_fLoadedOffset;
	// Where the server set the last unloaded vehicle down. Sent in the same update as m_LoadedVehicleRplId,
	// so each client puts the vehicle on that spot before it gives the vehicle its physics back.
	[RplProp()]
	protected vector m_vReleasePosition;
	[RplProp()]
	protected vector m_vReleaseAngles;
	// Nose lift: the towed aircraft's heading minus the tug's, in degrees. The tug driver's client works it out from the
	// cradle's path (RpcAsk_TowYaw); the server keeps the last one, the other clients ease towards it.
	[RplProp()]
	protected float m_fTowYaw;

	//! Milliseconds between the tug driver's tow-angle updates, and the least change worth sending (degrees).
	protected static const int TOW_YAW_SEND_MS = 200;
	protected static const float TOW_YAW_SEND_MIN_DEG = 0.25;
	//! The server takes at most one tow-angle update per this many milliseconds.
	protected static const int TOW_YAW_ASK_MIN_MS = 150;
	//! How fast the other clients ease towards the replicated tow angle (per second).
	protected static const float TOW_YAW_FOLLOW_RATE = 8;

	protected RplComponent m_TruckRpl;
	// Nose lift, on machines that draw the aircraft: the tow angle drawn now. Only the tug's owner keeps the cradle's last
	// position (m_vTowHitch) and the aircraft's world heading (m_fTowHeading) and steps them each frame.
	protected float m_fLocalTowYaw;
	protected vector m_vTowHitch;
	protected float m_fTowHeading;
	protected bool m_bTowAxleValid;
	protected float m_fSentTowYaw;
	protected int m_iLastYawSendMs;
	protected int m_iLastYawAskMs;
	protected ref TraceParam m_GroundTrace;
	protected ref array<IEntity> m_aGroundTraceExclude;

	protected IEntity m_eTaggedVehicle, m_eLoadedVehicle, m_eOwner;
	protected RplId m_LoadedVehicleRplIdLocal, m_TaggedVehicleRplIdLocal;
	protected float m_fResolveWait;

	// Server: where replication streaming last placed the loaded vehicle.
	protected vector m_vNodePosition;

	// The loaded vehicle as this machine took it out of the physics world, and every body that was changed,
	// with the state it had. One vehicle hierarchy at most; emptied when the vehicle is released.
	// m_bFrozenNetworkMovement: this machine switched the vehicle's movement sync off and turns it back on.
	protected IEntity m_eFrozenVehicle;
	protected ref array<IEntity> m_aFrozenBodies = {};
	protected ref array<SimulationState> m_aFrozenStates = {};
	protected bool m_bFrozenNetworkMovement;

	override void OnPostInit(IEntity owner) {
		Print("[RL_TowTruckComponent] OnPostInit");
		m_eOwner = owner;
		m_TruckRpl = RL_Comp<RplComponent>.Find(owner);
		EventHandlerManagerComponent ev = RL_Comp<EventHandlerManagerComponent>.Find(owner);
		if (ev) {
			ev.RegisterScriptHandler("OnDamageStateChanged", this, OnDamageStateChanged);
			ev.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}

		// A client streaming in a truck that already carries a vehicle gets the RplId with the truck: check now and once
		// more a second later, in case it lands after this.
		if (GetGame().InPlayMode() && !Replication.IsServer()) {
			GetGame().GetCallqueue().CallLater(CheckStreamedInLoad, 0, false);
			GetGame().GetCallqueue().CallLater(CheckStreamedInLoad, STREAM_IN_CHECK_MS, false);
		}
	}

	override void OnDelete(IEntity owner) {
		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (queue) {
			queue.Remove(CheckStreamedInLoad);
			queue.Remove(ClientLoadedTick);
			queue.Remove(ServerLoadedTick);
		}
		// Client: the truck streamed out but its vehicle copy may stay. Give that copy its physics and movement sync back
		// where it is; left frozen, a later copy of the truck finds nothing to restore and the vehicle stays a ghost.
		if (!Replication.IsServer() && m_eFrozenVehicle) ReleaseFrozenVehicle(false);
		super.OnDelete(owner);
	}

	//! Clients: start placing the vehicle if the truck streamed in with one on it.
	protected void CheckStreamedInLoad() {
		if (m_LoadedVehicleRplId && m_LoadedVehicleRplId.IsValid()) StartClientLoop();
	}

	protected void StartClientLoop() {
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(ClientLoadedTick);
		m_fResolveWait = 0;
		m_fLocalTowYaw = m_fTowYaw;
		m_bTowAxleValid = false;
		queue.CallLater(ClientLoadedTick, 0, true);
	}

	//! Clients, every frame while a vehicle is loaded. The server attaches the vehicle to the truck, but vehicle hierarchy
	//! is not replicated, so each client keeps the vehicle on its own copy of the truck (and out of its physics world).
	//! A call queue drives it: EOnFrame does not reach a truck this client does not drive (measured 11-06: 0 or 1 frame
	//! on the other clients, so nobody moved the car with the truck).
	protected void ClientLoadedTick() {
		if (!m_eOwner || !m_LoadedVehicleRplId || !m_LoadedVehicleRplId.IsValid()) {
			if (m_eFrozenVehicle) ReleaseFrozenVehicle(true);
			GetGame().GetCallqueue().Remove(ClientLoadedTick);
			return;
		}

		if (m_LoadedVehicleRplIdLocal != m_LoadedVehicleRplId || !m_eLoadedVehicle) {
			// The vehicle can stream in after the truck; look for it twice a second, not every frame.
			m_fResolveWait -= GetGame().GetWorld().GetTimeSlice();
			if (m_fResolveWait > 0) return;
			m_fResolveWait = LOADED_VEHICLE_RESOLVE_INTERVAL;
		}

		IEntity loadedVehicle = GetLoadedVehicle();
		if (!loadedVehicle || !m_LoadedLocation) return;

		// A fresh copy after stream-in has its physics back on, so freeze whatever copy is current.
		if (loadedVehicle != m_eFrozenVehicle) FreezeVehicle(loadedVehicle);

		vector mat[4];
		if (IsNoseLift()) {
			StepTowYaw(loadedVehicle);
			if (!GetNoseLiftTransform(loadedVehicle, m_fLocalTowYaw, true, mat)) return;
		} else {
			GetLoadedTransform(mat);
		}
		loadedVehicle.SetTransform(mat);
	}

	//! Server, every LOADED_VEHICLE_NODE_INTERVAL_MS while a vehicle is loaded. Replication streams each vehicle by its own
	//! position, and the bed carries the vehicle without a hierarchy the scheduler knows about. Without these updates the
	//! vehicle stayed streamed in where it was picked up and streamed out around the truck.
	protected void ServerLoadedTick() {
		if (!m_eLoadedVehicle || m_eLoadedVehicle.IsDeleted()) {
			ClearLostLoadedVehicle();
			GetGame().GetCallqueue().Remove(ServerLoadedTick);
			return;
		}

		// Nose lift: the aircraft hangs off the tug as a child at the angle it was loaded with. Turn it to the driver's
		// latest angle, on terrain height only (no trace): this copy only decides where it streams. A machine that
		// also draws it (Workbench play) places it every frame instead.
		if (IsNoseLift() && RL_Utils.IsDedicatedServer()) {
			vector mat[4];
			if (GetNoseLiftTransform(m_eLoadedVehicle, m_fTowYaw, false, mat)) {
				m_eLoadedVehicle.SetWorldTransform(mat);
				m_eLoadedVehicle.Update();
			}
		}

		MoveLoadedVehicleNode();
	}

	//! Server. Tells the replication scheduler the loaded vehicle moved from where it last placed it.
	protected void MoveLoadedVehicleNode() {
		if (!m_eLoadedVehicle || m_eLoadedVehicle.IsDeleted()) return;

		vector mat[4];
		m_eLoadedVehicle.GetWorldTransform(mat);
		if (vector.DistanceSq(mat[3], m_vNodePosition) < LOADED_VEHICLE_NODE_MIN_MOVE_SQ) return;

		RplComponent rplComp = RL_Comp<RplComponent>.Find(m_eLoadedVehicle);
		if (rplComp) rplComp.ForceNodeMovement(m_vNodePosition);
		m_vNodePosition = mat[3];
	}

	//! Server. The loaded vehicle was deleted while it was on the truck: clear the loaded state so the truck can tow again
	//! and clients do not keep looking for the old RplId.
	protected void ClearLostLoadedVehicle() {
		m_eLoadedVehicle = null;
		m_eFrozenVehicle = null;
		m_aFrozenBodies.Clear();
		m_aFrozenStates.Clear();
		m_bFrozenNetworkMovement = false;

		if (!m_LoadedVehicleRplId || !m_LoadedVehicleRplId.IsValid()) return;
		Print("[RL_TowTruckComponent] Loaded vehicle was deleted on the truck owner=" + m_eOwner);
		m_LoadedVehicleRplId = RplId.Invalid();
		m_LoadedVehicleRplIdLocal = RplId.Invalid();
		// Clients have nothing to put down; zero keeps them from moving a copy to an old release spot.
		m_vReleasePosition = vector.Zero;
		Replication.BumpMe();
	}

	//! Clients: the server loaded or unloaded a vehicle.
	protected void OnLoadedVehicleChanged() {
		if (!m_eOwner) return;

		if (m_LoadedVehicleRplId && m_LoadedVehicleRplId.IsValid()) {
			StartClientLoop();
			return;
		}

		GetGame().GetCallqueue().Remove(ClientLoadedTick);
		ReleaseFrozenVehicle(true);
		m_eLoadedVehicle = null;
		m_LoadedVehicleRplIdLocal = RplId.Invalid();
	}

	//! Takes the towed vehicle out of the physics world on this machine: no collision, no dynamics, no movement sync.
	//! Changing mass, gravity or response index left a live rigid body that the truck could still hit. Movement sync goes off
	//! too: with the body out of the physics world the server stopped sending positions anyway (measured 11-06), and each
	//! client places the vehicle on its own copy of the truck.
	protected void FreezeVehicle(IEntity vehicle) {
		if (!vehicle || vehicle == m_eFrozenVehicle) return;
		// A client that missed the unload in between still holds the previous vehicle.
		if (m_eFrozenVehicle) ReleaseFrozenVehicle(true);

		m_eFrozenVehicle = vehicle;
		m_aFrozenBodies.Clear();
		m_aFrozenStates.Clear();
		FreezeBodies(vehicle);

		m_bFrozenNetworkMovement = false;
		NwkMovementComponent nwkMovement = RL_Comp<NwkMovementComponent>.Find(vehicle);
		if (nwkMovement && nwkMovement.IsSimulationEnabled()) {
			nwkMovement.EnableSimulation(false);
			m_bFrozenNetworkMovement = true;
		}

		Print("[RL_TowTruckComponent] FreezeVehicle veh=" + vehicle + " bodies=" + m_aFrozenBodies.Count() + " nwkStopped=" + m_bFrozenNetworkMovement);
	}

	//! Turns the frozen vehicle's movement sync back on, if this machine turned it off.
	protected void RestartNetworkMovement(IEntity vehicle) {
		if (!m_bFrozenNetworkMovement) return;
		m_bFrozenNetworkMovement = false;
		if (!vehicle || vehicle.IsDeleted()) return;
		NwkMovementComponent nwkMovement = RL_Comp<NwkMovementComponent>.Find(vehicle);
		if (nwkMovement) nwkMovement.EnableSimulation(true);
	}

	//! Records and switches off every physics body in the vehicle's hierarchy. Characters are skipped:
	//! their physics belongs to their own controllers.
	protected void FreezeBodies(IEntity entity) {
		Physics physics = entity.GetPhysics();
		if (physics) {
			SimulationState state = physics.GetSimulationState();
			if (state != SimulationState.NONE) {
				if (physics.IsDynamic()) {
					physics.SetVelocity(vector.Zero);
					physics.SetAngularVelocity(vector.Zero);
				}
				physics.ChangeSimulationState(SimulationState.NONE);
				m_aFrozenBodies.Insert(entity);
				m_aFrozenStates.Insert(state);
			}
		}

		IEntity child = entity.GetChildren();
		while (child) {
			if (!ChimeraCharacter.Cast(child)) FreezeBodies(child);
			child = child.GetSibling();
		}
	}

	//! Gives the frozen vehicle its physics back on this machine. Clients first move it to the server's release spot;
	//! the server has already moved it before calling this.
	protected void ReleaseFrozenVehicle(bool moveToReleaseSpot) {
		IEntity vehicle = m_eFrozenVehicle;
		m_eFrozenVehicle = null;

		bool vehicleAlive = (vehicle && !vehicle.IsDeleted());
		// m_vReleasePosition stays zero until this truck has unloaded something once.
		if (vehicleAlive && moveToReleaseSpot && !Replication.IsServer() && m_vReleasePosition != vector.Zero) {
			vector mat[4];
			Math3D.AnglesToMatrix(m_vReleaseAngles, mat);
			mat[3] = m_vReleasePosition;
			vehicle.SetWorldTransform(mat);
			vehicle.Update();
			GenericEntity genericVehicle = GenericEntity.Cast(vehicle);
			if (genericVehicle) genericVehicle.OnTransformReset();
		}

		foreach (int i, IEntity body : m_aFrozenBodies) {
			if (!body || body.IsDeleted()) continue;
			Physics physics = body.GetPhysics();
			if (!physics) continue;
			physics.ChangeSimulationState(m_aFrozenStates[i]);
			if (physics.IsDynamic()) {
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}
		}
		m_aFrozenBodies.Clear();
		m_aFrozenStates.Clear();

		RestartNetworkMovement(vehicle);
		if (!vehicleAlive) return;

		// The server owns an empty vehicle. Wake it so it settles onto the ground, the same nudge
		// RL_VehicleSystemComponent.Spawn gives on 1.9.0.37.
		if (Replication.IsServer()) {
			Physics vehiclePhysics = vehicle.GetPhysics();
			if (vehiclePhysics && vehiclePhysics.IsDynamic()) {
				vehiclePhysics.SetActive(ActiveState.ACTIVE);
				vehiclePhysics.SetVelocity("0 -0.1 0");
			}
		}

		Print("[RL_TowTruckComponent] ReleaseFrozenVehicle veh=" + vehicle);
	}

	//! World transform of the bed slot, lowered by m_fLoadedOffset for the big vehicles.
	protected void GetLoadedTransform(out vector mat[4]) {
		m_LoadedLocation.GetModelTransform(mat);
		mat[0] = m_eOwner.VectorToParent(mat[0]);
		mat[1] = m_eOwner.VectorToParent(mat[1]);
		mat[2] = m_eOwner.VectorToParent(mat[2]);
		mat[3][2] = mat[3][2] - m_fLoadedOffset;
		mat[3] = m_eOwner.CoordToParent(mat[3]);
	}

	bool IsNoseLift() {
		return m_eCarryMode == RL_ETowCarryMode.NOSE_LIFT;
	}

	//! Heading of a direction in the ground plane, in degrees, and back. Only these two are used for tow angles, so the
	//! convention only has to agree with itself.
	protected static float HeadingDeg(vector dir) {
		return Math.Atan2(dir[0], dir[2]) * Math.RAD2DEG;
	}

	protected static vector HeadingDir(float headingDeg) {
		float rad = headingDeg * Math.DEG2RAD;
		return Vector(Math.Sin(rad), 0, Math.Cos(rad));
	}

	protected static float WrapDeg(float deg) {
		while (deg > 180) deg -= 360;
		while (deg < -180) deg += 360;
		return deg;
	}

	protected float TugHeadingDeg() {
		vector mat[4];
		m_eOwner.GetWorldTransform(mat);
		return HeadingDeg(mat[2]);
	}

	//! Ground height under pos: the terrain, raised to whatever else is there (an apron, a hangar floor) when trace is set.
	//! The tug, the towed vehicle and their children are skipped: a frozen vehicle still answers traces (measured 11-12:
	//! the Challenger's main wheels sat on its own fuselage, 1.05 m up, and the Cessna was set down on its own belly).
	protected float GetGroundY(vector pos, bool trace, IEntity vehicle) {
		BaseWorld world = m_eOwner.GetWorld();
		float groundY = world.GetSurfaceY(pos[0], pos[2]);
		if (!trace) return groundY;

		if (!m_GroundTrace) {
			m_GroundTrace = new TraceParam();
			m_GroundTrace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			m_GroundTrace.LayerMask = EPhysicsLayerPresets.Projectile;
			m_aGroundTraceExclude = {};
		}
		m_aGroundTraceExclude.Clear();
		m_aGroundTraceExclude.Insert(m_eOwner);
		if (vehicle) m_aGroundTraceExclude.Insert(vehicle);
		m_GroundTrace.ExcludeArray = m_aGroundTraceExclude;
		m_GroundTrace.TraceEnt = null;
		m_GroundTrace.Start = Vector(pos[0], pos[1] + 1.5, pos[2]);
		m_GroundTrace.End = Vector(pos[0], pos[1] - 4, pos[2]);

		float hit = world.TraceMove(m_GroundTrace, null);
		if (hit >= 1) return groundY;
		IEntity hitEntity = m_GroundTrace.TraceEnt;
		if (hitEntity) {
			IEntity hitRoot = hitEntity.GetRootParent();
			if (hitRoot == m_eOwner || (vehicle && hitRoot == vehicle)) return groundY;
		}

		float hitY = m_GroundTrace.Start[1] + (m_GroundTrace.End[1] - m_GroundTrace.Start[1]) * hit;
		return Math.Max(groundY, hitY);
	}

	//! Aircraft transform with its lift point on liftWorld, heading along fwd, pitched so its main wheels touch pivotGroundY.
	protected static void BuildNoseLiftMatrix(vector liftWorld, vector fwd, float pivotGroundY, vector lift, vector pivot, out vector mat[4]) {
		float wheelBase = lift[2] - pivot[2];
		float liftDy = lift[1] - pivot[1];
		float reach = Math.Sqrt(wheelBase * wheelBase + liftDy * liftDy);
		float rise = Math.Clamp((liftWorld[1] - pivotGroundY) / reach, -1, 1);
		float pitch = Math.Asin(rise) - Math.Atan2(liftDy, wheelBase);
		float cosPitch = Math.Cos(pitch);
		float sinPitch = Math.Sin(pitch);

		vector right = Vector(fwd[2], 0, -fwd[0]);
		vector forward = fwd * cosPitch + vector.Up * sinPitch;
		vector up = vector.Up * cosPitch - fwd * sinPitch;
		mat[0] = right;
		mat[1] = up;
		mat[2] = forward;
		mat[3] = liftWorld - (right * lift[0] + up * lift[1] + forward * lift[2]);
	}

	//! Nose lift: the aircraft's world transform with its lift point on the cradle (Loaded Location), heading towYawDeg
	//! off the tug's heading and its main wheels on the ground behind.
	protected bool GetNoseLiftTransform(IEntity vehicle, float towYawDeg, bool trace, out vector mat[4]) {
		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(vehicle);
		if (!towPoint || !towPoint.HasTowPoints() || !m_LoadedLocation) return false;

		vector lift = towPoint.GetLiftPoint();
		vector pivot = towPoint.GetPivotPoint();
		// The tug's model origin is on the ground, so the cradle's model height is how far it lifts the front wheel.
		// The aircraft caps that (its tail must stay off the ground); the wheel then sits lower in the cradle.
		vector cradle[4];
		m_LoadedLocation.GetModelTransform(cradle);
		cradle[3][1] = Math.Min(cradle[3][1], towPoint.GetMaxLiftHeight());
		vector liftWorld = m_eOwner.CoordToParent(cradle[3]);
		vector fwd = HeadingDir(TugHeadingDeg() + towYawDeg);
		vector pivotWorld = liftWorld - fwd * (lift[2] - pivot[2]);

		BuildNoseLiftMatrix(liftWorld, fwd, GetGroundY(pivotWorld, trace, vehicle), lift, pivot, mat);
		return true;
	}

	//! Nose lift, on machines that draw the aircraft. The tug's owner works out the aircraft's heading from how the cradle
	//! moved and sends the angle to the tug; everyone else eases towards the server's copy.
	//! Pulling: the main wheels follow the cradle's path (they roll, they don't slide sideways). Pushing: that same rule
	//! runs away (measured 11-12: the Cessna went to the 75 deg stop in 2 s reversing at 11 km/h), so the heading eases
	//! back towards the tug's at the rate pulling would; turning the tug while reversing steers the aircraft round.
	protected void StepTowYaw(IEntity vehicle) {
		bool owner = m_TruckRpl && m_TruckRpl.IsOwner();
		if (!owner) {
			m_bTowAxleValid = false;
			float follow = Math.Clamp(GetGame().GetWorld().GetTimeSlice() * TOW_YAW_FOLLOW_RATE, 0, 1);
			m_fLocalTowYaw = WrapDeg(m_fLocalTowYaw + WrapDeg(m_fTowYaw - m_fLocalTowYaw) * follow);
			return;
		}

		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(vehicle);
		if (!towPoint || !towPoint.HasTowPoints() || !m_LoadedLocation) return;
		float wheelBase = towPoint.GetLiftPoint()[2] - towPoint.GetPivotPoint()[2];

		vector cradle[4];
		GetLoadedTransform(cradle);
		vector hitch = cradle[3];
		hitch[1] = 0;
		float tugHeading = TugHeadingDeg();

		if (!m_bTowAxleValid) {
			m_vTowHitch = hitch;
			m_fTowHeading = tugHeading + m_fLocalTowYaw;
			m_bTowAxleValid = true;
		}

		vector move = hitch - m_vTowHitch;
		vector planeFwd = HeadingDir(m_fTowHeading);
		float along = vector.Dot(move, planeFwd);
		if (along >= 0) {
			vector axle = m_vTowHitch - planeFwd * wheelBase;
			vector toHitch = hitch - axle;
			if (toHitch.LengthSq() > 0.0001) m_fTowHeading = HeadingDeg(toHitch);
		} else {
			float offTug = WrapDeg(m_fTowHeading - tugHeading) * Math.DEG2RAD;
			m_fTowHeading += -Math.Sin(offTug) * (-along) / wheelBase * m_fReverseAlign * Math.RAD2DEG;
		}
		m_vTowHitch = hitch;

		m_fLocalTowYaw = Math.Clamp(WrapDeg(m_fTowHeading - tugHeading), -m_fMaxTowYawDeg, m_fMaxTowYawDeg);
		m_fTowHeading = tugHeading + m_fLocalTowYaw;

		int nowMs = System.GetTickCount();
		if (Math.AbsFloat(WrapDeg(m_fLocalTowYaw - m_fSentTowYaw)) < TOW_YAW_SEND_MIN_DEG || nowMs - m_iLastYawSendMs < TOW_YAW_SEND_MS) return;
		m_iLastYawSendMs = nowMs;
		m_fSentTowYaw = m_fLocalTowYaw;

		// Workbench play, or a tug nobody drives: this machine is the server.
		if (Replication.IsServer()) {
			m_fTowYaw = m_fLocalTowYaw;
			Replication.BumpMe();
			return;
		}
		Rpc(RpcAsk_TowYaw, m_fLocalTowYaw);
	}

	//! The tug driver's client: the towed aircraft's angle to the tug. Only the tug's owner can send it (the engine drops
	//! the rest). It can lose the race with an unload, so a refusal is quiet.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_TowYaw(float towYawDeg) {
		int nowMs = System.GetTickCount();
		if (nowMs - m_iLastYawAskMs < TOW_YAW_ASK_MIN_MS) return;
		m_iLastYawAskMs = nowMs;
		if (!IsNoseLift() || !m_eLoadedVehicle) return;

		m_fTowYaw = Math.Clamp(WrapDeg(towYawDeg), -m_fMaxTowYawDeg, m_fMaxTowYawDeg);
		Replication.BumpMe();
	}

	//! Nose lift: where the aircraft is put down. Its front comes down behind Unload Location, far enough back that its
	//! nose clears the tug, at the angle it was towed with.
	protected bool GetNoseLiftUnloadTransform(IEntity vehicle, out vector mat[4]) {
		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(vehicle);
		if (!towPoint || !towPoint.HasTowPoints() || !m_UnloadLocation) return false;

		vector lift = towPoint.GetLiftPoint();
		vector pivot = towPoint.GetPivotPoint();
		vector mins, maxs;
		vehicle.GetBounds(mins, maxs);
		float overhang = Math.Max(0, maxs[2] - lift[2]);

		vector unload[4];
		m_UnloadLocation.GetModelTransform(unload);
		vector fwd = HeadingDir(TugHeadingDeg() + m_fTowYaw);
		vector liftWorld = m_eOwner.CoordToParent(unload[3]) - fwd * overhang;
		// Just above the ground, so the wheel settles instead of starting inside it.
		liftWorld[1] = GetGroundY(liftWorld, true, vehicle) + 0.05;
		vector pivotWorld = liftWorld - fwd * (lift[2] - pivot[2]);

		BuildNoseLiftMatrix(liftWorld, fwd, GetGroundY(pivotWorld, true, vehicle) + 0.05, lift, pivot, mat);
		return true;
	}

	//! True when this truck may take veh's kind of vehicle. Runs in the tag action's prompt check: the type is cached per
	//! prefab (RL_VehicleClassification), the rest are component lookups.
	bool CanTowKind(IEntity veh) {
		if (!veh) return false;
		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(veh);
		if (IsNoseLift()) return m_bCanTowAircraft && towPoint && towPoint.HasTowPoints();
		if (towPoint) return m_bCanTowAircraft;

		EntityPrefabData prefabData = veh.GetPrefabData();
		if (!prefabData) return m_bCanTowCar;
		RL_EVehicleType type = RL_VehicleClassification.GetType(prefabData.GetPrefabName());
		if (type == RL_EVehicleType.BOAT) return m_bCanTowBoat;
		if (type == RL_EVehicleType.PLANE || type == RL_EVehicleType.HELICOPTER) return m_bCanTowAircraft;
		return m_bCanTowCar;
	}

	//! True when character may tag, load and unload with this truck.
	bool CanBeUsedBy(SCR_ChimeraCharacter character) {
		if (!character) return false;
		return !m_bDpwOnly || character.IsDpw();
	}

	//! World transform of the unload spot behind the truck, moved back by m_fLoadedOffset plus extraBack.
	protected void GetUnloadTransform(out vector mat[4], float extraBack = 0) {
		m_UnloadLocation.GetModelTransform(mat);
		mat[0] = m_eOwner.VectorToParent(mat[0]);
		mat[1] = m_eOwner.VectorToParent(mat[1]);
		mat[2] = m_eOwner.VectorToParent(mat[2]);
		mat[3][2] = mat[3][2] - m_fLoadedOffset - extraBack;
		mat[3] = m_eOwner.CoordToParent(mat[3]);
	}

	void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID) {
		bool isServer = RL_Utils.IsDedicatedServer();
		if (isServer || occupant == RL_Utils.GetLocalCharacterEntity()) {
			Print("[RL_TowTruckComponent] OnCompartmentLeft");
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(occupant);
			if (character) character.SetLastTowTruck(vehicle);
		}
	}

	void OnDamageStateChanged(EDamageState state) {
		if (state == EDamageState.DESTROYED && RL_Utils.IsDedicatedServer()) UnloadVehicleInternal();
	}

	protected bool UnloadVehicleInternal() {
		Print("[RL_TowTruckComponent] UnloadVehicleInternal");
		if (!m_eOwner || !m_eLoadedVehicle || !m_UnloadLocation) return false;

		IEntity vehicle = m_eLoadedVehicle;
		vector mat[4];
		if (!IsNoseLift() || !GetNoseLiftUnloadTransform(vehicle, mat)) GetUnloadTransform(mat);

		// Physics is still off here, so neither the detach nor the teleport can collide with the truck.
		// keepTransform: without it the vehicle drops to its bed offset measured from the world origin.
		// Movement sync back on first, so the teleport goes out to clients (and later joiners) the way the editor's does.
		if (vehicle.GetParent() == m_eOwner) m_eOwner.RemoveChild(vehicle, true);
		RestartNetworkMovement(vehicle);
		BaseGameEntity gameEntity = BaseGameEntity.Cast(vehicle);
		if (gameEntity) gameEntity.Teleport(mat);
		else vehicle.SetWorldTransform(mat);
		vehicle.Update();

		// Moved from where streaming last placed it (kept up to date while loaded), as the editor does after a teleport.
		RplComponent rplComp = RL_Comp<RplComponent>.Find(vehicle);
		if (rplComp) rplComp.ForceNodeMovement(m_vNodePosition);
		m_vNodePosition = mat[3];
		GetGame().GetCallqueue().Remove(ServerLoadedTick);

		m_eLoadedVehicle = null;
		m_LoadedVehicleRplId = RplId.Invalid();
		m_LoadedVehicleRplIdLocal = RplId.Invalid();
		m_vReleasePosition = mat[3];
		m_vReleaseAngles = Math3D.MatrixToAngles(mat);
		Replication.BumpMe();

		// Back into the physics world only now that it stands clear of the truck.
		ReleaseFrozenVehicle(false);

		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(vehicle);
		if (towPoint) towPoint.SetTowed(false);

		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (vehicleManagerComponent) vehicleManagerComponent.SetIsOnTowTruck(false);

		SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(vehicle);
		if (garbageSystem) garbageSystem.ResetLifetime(vehicle);

		return true;
	}

	void UnloadVehicle(SCR_ChimeraCharacter character) {
		if (!CanUnloadVehicle(character, true)) return;
		Print("[RL_TowTruckComponent] UnloadVehicle");

		if (UnloadVehicleInternal() && character) character.Notify("Vehicle unloaded", "TOW TRUCK", 5, RL_NotificationType.SUCCESS);
	}

	bool CanUnloadVehicle(SCR_ChimeraCharacter character, bool notify = false) {
		IEntity loadedVehicle = GetLoadedVehicle();
		if (!CanBeUsedBy(character) || !loadedVehicle || !m_UnloadLocation) return false;
		float distance = RL_Utils.GetDistance(m_eOwner, loadedVehicle);
		if (distance > m_fLoadDistance || distance < 0) return false;

		Vehicle vehicle = Vehicle.Cast(loadedVehicle);
		if (vehicle && vehicle.IsOccupied()) return false;
		// At a sharp angle the aircraft would come down across the tug's rails (measured 11-12: the Cessna at 75 deg
		// landed on them 0.8 m up and spun round).
		if (IsNoseLift() && Math.AbsFloat(m_fTowYaw) > m_fMaxUnloadYawDeg) {
			if (notify) character.Notify("Straighten the aircraft behind the tug before unloading.", "TOW TRUCK", 5, RL_NotificationType.ERROR);
			return false;
		}
		// Nose lift puts the aircraft down partly over the tug's rear, so a free-space check would always fail; it is
		// set down behind its own nose instead (GetNoseLiftUnloadTransform).
		if (!notify || IsNoseLift()) return true;

		EntityPrefabData prefabData = loadedVehicle.GetPrefabData();
		string prefabName = string.Empty;
		if (prefabData) prefabName = prefabData.GetPrefabName();
		EntitySpawnParams params = EntitySpawnParams();

		// Big vehicles are checked 2 m further back than they are put down, as before.
		float extraBack = 0;
		if (m_fLoadedOffset > 0) extraBack = 2;
		GetUnloadTransform(params.Transform, extraBack);

		if (!RL_ShopUtils.ValidateSpawnLocation(prefabName, params)) {
			character.Notify("Unload location blocked", "TOW TRUCK", 5, RL_NotificationType.ERROR);
			return false;
		}

		return true;
	}

	void LoadTaggedVehicle(SCR_ChimeraCharacter character) {
		if (!m_eOwner || !CanLoadVehicle(character) || !IsVehicleDistanceValid(character, m_eTaggedVehicle, true) || !m_LoadedLocation) return;
		// The truck's settings can't change, but the vehicle was tagged by a client.
		if (!CanTowKind(m_eTaggedVehicle)) return;

		RL_VehicleManagerComponent taggedManager = RL_Comp<RL_VehicleManagerComponent>.Find(m_eTaggedVehicle);
		if (taggedManager && taggedManager.IsSalePending()) {
			if (character) character.Notify("That vehicle is in a sale that hasn't finished.", "TOW TRUCK", 5, RL_NotificationType.ERROR);
			return;
		}
		// Taken off another truck, that truck would keep it as loaded and could never tow again.
		if (taggedManager && taggedManager.IsOnTowTruck()) {
			if (character) character.Notify("That vehicle is already on a tow truck.", "TOW TRUCK", 5, RL_NotificationType.ERROR);
			return;
		}
		// A driver's client simulates the truck and may see the vehicle land on the bed before it hears the vehicle is
		// frozen. With the seat empty the server owns the truck and the vehicle is frozen there before it moves.
		Vehicle truck = Vehicle.Cast(m_eOwner);
		if (truck && truck.GetPilot()) {
			if (character) character.Notify("Get the driver out of the tow truck before loading.", "TOW TRUCK", 5, RL_NotificationType.ERROR);
			return;
		}

		EntityPrefabData prefabData = m_eTaggedVehicle.GetPrefabData();
		if (!prefabData) return;
		RplComponent rplCompLoadedVehicle = RL_Comp<RplComponent>.Find(m_eTaggedVehicle);
		if (!rplCompLoadedVehicle) return;
		Print("[RL_TowTruckComponent] LoadTaggedVehicle cid=" + character.GetCharacterId() + " owner=" + m_eOwner);

		IEntity vehicle = m_eTaggedVehicle;
		SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(vehicle);
		if (garbageSystem) garbageSystem.ResetLifetime(vehicle);

		ResourceName prefabResource = SCR_BaseContainerTools.GetPrefabResourceName(prefabData.GetPrefab());
		if (IsNoseLift()) {
			m_fLoadedOffset = 0;
		} else if (prefabResource.Contains("HaulHogan") || prefabResource.Contains("TowHogan")) {
			m_fLoadedOffset = 1.3;
		} else if (prefabResource.Contains("Firetruck")) {
			m_fLoadedOffset = 1.4;
		} else if (prefabResource.Contains("Bus")) {
			m_fLoadedOffset = 1.5;
		} else {
			m_fLoadedOffset = 0;
		}

		CarControllerComponent m_Vehicle_c = RL_Comp<CarControllerComponent>.Find(vehicle);
		if (m_Vehicle_c && m_Vehicle_c.IsEngineOn()) m_Vehicle_c.ForceStopEngine();

		vector prevTransform[4];
		vehicle.GetWorldTransform(prevTransform);

		// Out of the physics world before it moves, so neither the teleport nor the truck can push it.
		FreezeVehicle(vehicle);

		vector mat[4];
		if (IsNoseLift()) {
			// Keep the aircraft's heading to the tug, inside the limit, so it swings as little as it can onto the cradle.
			vector vehicleMat[4];
			vehicle.GetWorldTransform(vehicleMat);
			m_fTowYaw = Math.Clamp(WrapDeg(HeadingDeg(vehicleMat[2]) - TugHeadingDeg()), -m_fMaxTowYawDeg, m_fMaxTowYawDeg);
			if (!GetNoseLiftTransform(vehicle, m_fTowYaw, true, mat)) GetLoadedTransform(mat);
		} else {
			GetLoadedTransform(mat);
		}
		BaseGameEntity gameEntity = BaseGameEntity.Cast(vehicle);
		if (gameEntity) gameEntity.Teleport(mat);
		else vehicle.SetWorldTransform(mat);
		vehicle.Update();

		// Nose lift hangs the aircraft off the tug's root; Tow_Slot is the flatbed's bone.
		int pivot = -1;
		Animation animaaaation = m_eOwner.GetAnimation();
		if (animaaaation && !IsNoseLift()) pivot = animaaaation.GetBoneIndex("Tow_Slot");
		m_eOwner.AddChild(vehicle, pivot, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);

		// Attaching to the Tow_Slot bone added the bone's offset (measured 11-06: 1.4 m up, 1.3 m back, the car floated
		// over the bed). Put it back on the bed as a child, as the original towing did after its AddChild.
		if (gameEntity) gameEntity.Teleport(mat);
		else vehicle.SetWorldTransform(mat);
		vehicle.Update();
		vector loadedTransform[4];
		vehicle.GetWorldTransform(loadedTransform);
		if (vector.DistanceSq(loadedTransform[3], mat[3]) > 0.0025) {
			vehicle.SetWorldTransform(mat);
			vehicle.Update();
			vehicle.GetWorldTransform(loadedTransform);
		}
		rplCompLoadedVehicle.ForceNodeMovement(prevTransform[3]);

		// From here the server moves the vehicle's streaming position with the truck (ServerLoadedTick).
		m_vNodePosition = loadedTransform[3];
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(ServerLoadedTick);
		queue.CallLater(ServerLoadedTick, LOADED_VEHICLE_NODE_INTERVAL_MS, true);

		m_eLoadedVehicle = vehicle;
		m_LoadedVehicleRplId = rplCompLoadedVehicle.Id();

		m_TaggedVehicleRplId = RplId.Invalid();
		m_TaggedVehicleRplIdLocal = RplId.Invalid();
		m_eTaggedVehicle = null;

		Replication.BumpMe();
		if (character) character.Notify("Vehicle loaded", "TOW TRUCK", 5, RL_NotificationType.SUCCESS);

		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(m_eLoadedVehicle);
		if (vehicleManagerComponent) vehicleManagerComponent.SetIsOnTowTruck(true);
		// Aircraft stop their own netcode while they are carried.
		RL_TowPointComponent towPoint = RL_Comp<RL_TowPointComponent>.Find(m_eLoadedVehicle);
		if (towPoint) towPoint.SetTowed(true);
		// Workbench play: the server also draws the aircraft, and no client loop runs here.
		if (IsNoseLift() && !RL_Utils.IsDedicatedServer()) StartClientLoop();

		//RplComponent rplCompTowTruck = RL_Comp<RplComponent>.Find(m_eOwner);
		//if (rplCompTowTruck && rplCompLoadedVehicle) rplCompLoadedVehicle.GiveExt(rplCompTowTruck.Id(), true);

		SCR_VehicleDamageManagerComponent m_VehicleDamageManager = RL_Comp<SCR_VehicleDamageManagerComponent>.Find(m_eLoadedVehicle);
		if (m_VehicleDamageManager) m_VehicleDamageManager.FullHeal(true);
	}

	bool CanLoadVehicle(SCR_ChimeraCharacter character) {
		IEntity taggedVehicle = GetTaggedVehicle();
		if (!CanBeUsedBy(character) || GetLoadedVehicle() || !taggedVehicle) return false;
		Vehicle vehicle = Vehicle.Cast(taggedVehicle);
		if (vehicle && vehicle.IsOccupied()) return false;

		return true;
	}

	void TagVehicle(SCR_ChimeraCharacter character, IEntity veh) {
		if (!character || !veh) return;
		Print("[RL_TowTruckComponent] TagVehicle cid=" + character.GetCharacterId() + " veh=" + veh);
		if (!CanTagVehicle(character, veh) || !IsVehicleDistanceValid(character, veh, true)) return;

		RplComponent rplComp = RL_Comp<RplComponent>.Find(veh);
		if (!rplComp) return;
		m_TaggedVehicleRplId = rplComp.Id();
		m_eTaggedVehicle = veh;

		Replication.BumpMe();
		if (character) character.Notify("Vehicle has been tagged for towing", "TOW TRUCK", 5, RL_NotificationType.SUCCESS);
	}

	bool CanTagVehicle(SCR_ChimeraCharacter character, IEntity veh) {
		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(veh);
		if (!CanBeUsedBy(character) || GetTaggedVehicle() == veh || GetLoadedVehicle() || towTruckComp) return false;
		if (!CanTowKind(veh)) return false;

		// A vehicle on another tow truck stays there until that truck unloads it.
		RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(veh);
		if (vehicleManager && vehicleManager.IsOnTowTruck()) return false;
		return true;
	}

	protected bool IsVehicleDistanceValid(SCR_ChimeraCharacter character, IEntity veh, bool notify = false) {
		if (!veh || !Vehicle.Cast(veh) || !m_eOwner) return false;
		// A vehicle without buoyancy (some aircraft) can't be in the water: it uses the land distance.
		SCR_VehicleBuoyancyComponent vehicleBuoyancy = RL_Comp<SCR_VehicleBuoyancyComponent>.Find(veh);
		float distance = RL_Utils.GetDistance(m_eOwner, veh);
		if (vehicleBuoyancy && Replication.IsServer() && vehicleBuoyancy.IsInWater()) {
			//Print("[RL_TowTruckComponent] vehicle in water");
			if (distance > m_fLoadDistanceInWater || distance < 0) {
				//Print("[RL_TowTruckComponent] vehicle in water and too far");
				if (character && notify) character.Notify("Vehicle is too far from the truck", "TOW TRUCK", 5, RL_NotificationType.ERROR);
				return false;
			}
		} else {
			if (distance > m_fLoadDistance || distance < 0) {
				//Print("[RL_TowTruckComponent] vehicle too far");
				if (character && notify) character.Notify("Vehicle is too far from the truck", "TOW TRUCK", 5, RL_NotificationType.ERROR);
				return false;
			}
		}

		return true;
	}

	protected IEntity GetTaggedVehicle() {
		if (Replication.IsServer()) return m_eTaggedVehicle;
		if (!m_TaggedVehicleRplId || !m_TaggedVehicleRplId.IsValid()) return null;
		if (m_TaggedVehicleRplIdLocal == m_TaggedVehicleRplId && m_eTaggedVehicle) return m_eTaggedVehicle;

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(m_TaggedVehicleRplId);
		if (!entity || !Vehicle.Cast(entity)) return null;

		m_eTaggedVehicle = entity;
		m_TaggedVehicleRplIdLocal = m_TaggedVehicleRplId;

		return entity;
	}

	IEntity GetLoadedVehicle() {
		if (Replication.IsServer()) return m_eLoadedVehicle;
		if (!m_LoadedVehicleRplId || !m_LoadedVehicleRplId.IsValid()) return null;
		if (m_LoadedVehicleRplIdLocal == m_LoadedVehicleRplId && m_eLoadedVehicle) return m_eLoadedVehicle;

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(m_LoadedVehicleRplId);
		if (!entity || !Vehicle.Cast(entity)) return null;

		m_eLoadedVehicle = entity;
		m_LoadedVehicleRplIdLocal = m_LoadedVehicleRplId;

		return entity;
	}
}
