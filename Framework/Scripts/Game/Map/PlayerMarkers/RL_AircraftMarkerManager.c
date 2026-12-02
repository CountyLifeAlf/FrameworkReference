//! Aircraft tracking (2026-11-11, decided with Blake; spec NarcosPrefabs/Docs/AircraftTracking_Spec.md).
//! Built on the player GPS markers: each shown aircraft gets two RL_PlayerMarkerEntity markers, streamed per viewer
//! the same way RL_PlayerMarkerManager streams player markers.
//! - Radar marker (map): on-duty police and EMS, no GPS item needed. Civilian aircraft drop off below 150 m above
//!   ground (back above 180 m); the marker freezes there, greyed (RADAR_LOST), for 60 s, then goes. AIR and GUARDIAN
//!   units are always shown.
//! - Traffic marker (cockpit MFDs, never on the map): every pilot and co-pilot within 12 km, no radar floor.
//! Labels never show names. The pilot decides the kind: on-duty police "AIR n - <callsign>", EMS (all EMS are LVFR)
//! "GUARDIAN n - <callsign>", anyone else "N" + the aircraft owner's CID (the pilot's CID when the aircraft has no
//! owner CID). Unit numbers are the lowest free one, taken when such a pilot takes the seat and freed once the
//! aircraft is empty and on the ground.
//! Shown while someone is in the pilot seat or the aircraft is airborne. Ticks every 2 s on the server.
//! Bounded: one state per aircraft that exists (removed in its OnDelete); unit number sets hold only live units;
//! viewer sets hold connected players (departed players are removed each tick).
enum RL_EAircraftUnit
{
	CIVIL,
	AIR,
	GUARDIAN
}

class RL_AircraftMarkerState
{
	IEntity m_Aircraft;
	bool m_bHeli;
	RL_PlayerMarkerEntity m_Radar;
	RL_PlayerMarkerEntity m_Traffic;
	RL_EAircraftUnit m_eUnit = RL_EAircraftUnit.CIVIL;
	//! AIR / GUARDIAN number, 0 = none
	int m_iUnitNo;
	string m_sLabel;
	bool m_bRadarOn = true;
	//! Seconds since the aircraft went under the radar floor (-1 = on radar)
	float m_fLostS = -1;
	//! Markers just spawned: they stream to everyone by default, so every connection gets set once
	bool m_bNewMarkers;
	ref set<int> m_RadarViewers = new set<int>();
	ref set<int> m_TrafficViewers = new set<int>();
}

class RL_AircraftMarkerManager
{
	protected static const int TICK_MS = 2000;
	protected static const float TICK_S = 2.0;
	protected static const float RADAR_FLOOR_M = 150.0;
	protected static const float RADAR_RECOVER_M = 180.0;
	protected static const float LOST_SHOW_S = 60.0;
	protected static const float TRAFFIC_RANGE_SQ = 144000000.0;	// 12 km
	protected static const float AIRBORNE_AGL_M = 5.0;
	protected static const float AIRBORNE_SPEED_MS = 3.0;
	protected static const float MIN_MOVE_SQ = 4.0;				// 2 m
	protected static const float MIN_TURN_DEG = 5.0;
	protected static const float MIN_ALT_M = 3.0;

	protected static const int ROLE_POLICE = 1;
	protected static const int ROLE_EMS = 2;
	protected static const int ROLE_CREW = 4;

	protected static ref RL_AircraftMarkerManager s_Instance;
	//! Every aircraft that exists on the server (registered by RL_VehicleManagerComponent, removed in its OnDelete)
	protected static ref array<ref RL_AircraftMarkerState> s_aAircraft = {};

	protected ref set<int> m_AirNumbers = new set<int>();
	protected ref set<int> m_GuardianNumbers = new set<int>();
	protected ref Resource m_MarkerResource;
	protected bool m_bSpawnErrorLogged;

	// Per-tick viewer snapshot, cleared every tick
	protected ref array<int> m_aPlayers = {};
	protected ref array<int> m_aRoles = {};
	protected ref array<vector> m_aViewerPos = {};
	protected ref array<IEntity> m_aViewerCraft = {};
	protected ref set<int> m_KnownPlayers = new set<int>();
	protected ref array<int> m_aDeparted = {};

	//------------------------------------------------------------------------------------------------
	static void EnsureStarted()
	{
		if (s_Instance || !Replication.IsServer())
			return;

		s_Instance = new RL_AircraftMarkerManager();
		s_Instance.m_MarkerResource = Resource.Load(RL_PlayerMarkerManager.MARKER_PREFAB);
		GetGame().GetCallqueue().CallLater(s_Instance.Tick, TICK_MS, true);
		Print("[RL_AircraftMarkers] Started (tick " + TICK_MS + " ms)");
	}

	//------------------------------------------------------------------------------------------------
	static RL_AircraftMarkerManager GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Helicopters (native simulation) and NarcosAircraft fixed-wing planes
	static bool IsAircraft(IEntity entity)
	{
		return entity && (entity.FindComponent(VehicleHelicopterSimulation) || entity.FindComponent(RL_AircraftFlightModel));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an aircraft spawned
	static void Register(IEntity aircraft)
	{
		if (!aircraft || FindState(aircraft))
			return;

		RL_AircraftMarkerState state = new RL_AircraftMarkerState();
		state.m_Aircraft = aircraft;
		state.m_bHeli = aircraft.FindComponent(VehicleHelicopterSimulation) != null;
		s_aAircraft.Insert(state);
		EnsureStarted();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an aircraft is being deleted
	static void Unregister(IEntity aircraft)
	{
		RL_AircraftMarkerState state = FindState(aircraft);
		if (!state)
			return;

		if (s_Instance)
			s_Instance.ReleaseUnit(state);
		DeleteMarkers(state);
		s_aAircraft.RemoveItemOrdered(state);
	}

	//------------------------------------------------------------------------------------------------
	protected static RL_AircraftMarkerState FindState(IEntity aircraft)
	{
		if (!aircraft)
			return null;

		foreach (RL_AircraftMarkerState state : s_aAircraft)
		{
			if (state.m_Aircraft == aircraft)
				return state;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! New connections receive every streamable marker by default; stream them out until the next tick decides
	void OnPlayerConnected(int playerId)
	{
		RplIdentity identity;
		if (!GetIdentity(playerId, identity))
			return;

		foreach (RL_AircraftMarkerState state : s_aAircraft)
		{
			StreamOut(state.m_Radar, identity);
			StreamOut(state.m_Traffic, identity);
			state.m_RadarViewers.RemoveItem(playerId);
			state.m_TrafficViewers.RemoveItem(playerId);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		CollectViewers();

		// In registration order, so of two aircraft whose pilots board in the same tick the first one gets the lower
		// unit number (airTraffic run 3: walking backwards gave AIR 2 to the later of two)
		int i = 0;
		while (i < s_aAircraft.Count())
		{
			RL_AircraftMarkerState state = s_aAircraft[i];
			if (!state.m_Aircraft || state.m_Aircraft.IsDeleted())
			{
				ReleaseUnit(state);
				DeleteMarkers(state);
				s_aAircraft.RemoveOrdered(i);
				continue;
			}

			UpdateAircraft(state);
			i++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Who is a map viewer (on-duty police or EMS) and who sits in a cockpit seat (MFD traffic), and where
	protected void CollectViewers()
	{
		m_aPlayers.Clear();
		m_aRoles.Clear();
		m_aViewerPos.Clear();
		m_aViewerCraft.Clear();

		PlayerManager playerManager = GetGame().GetPlayerManager();
		playerManager.GetPlayers(m_aPlayers);

		foreach (int playerId : m_aPlayers)
		{
			int role;
			vector pos;
			IEntity craft;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (character && !character.IsDeleted() && IsAlive(character))
			{
				pos = character.GetOrigin();
				if (character.IsPolice())
					role |= ROLE_POLICE;
				if (character.IsMedic())
					role |= ROLE_EMS;

				craft = CockpitAircraft(character);
				if (craft)
				{
					role |= ROLE_CREW;
					pos = craft.GetOrigin();
				}
			}

			m_aRoles.Insert(role);
			m_aViewerPos.Insert(pos);
			m_aViewerCraft.Insert(craft);
		}

		// Players who left: drop them from every viewer set
		m_aDeparted.Clear();
		foreach (int known : m_KnownPlayers)
		{
			if (!m_aPlayers.Contains(known))
				m_aDeparted.Insert(known);
		}

		foreach (int departed : m_aDeparted)
		{
			m_KnownPlayers.RemoveItem(departed);
			foreach (RL_AircraftMarkerState state : s_aAircraft)
			{
				state.m_RadarViewers.RemoveItem(departed);
				state.m_TrafficViewers.RemoveItem(departed);
			}
		}

		foreach (int current : m_aPlayers)
		{
			m_KnownPlayers.Insert(current);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateAircraft(notnull RL_AircraftMarkerState state)
	{
		IEntity aircraft = state.m_Aircraft;
		vector pos = aircraft.GetOrigin();
		float agl = pos[1] - RL_AircraftFmGround.SurfaceHeight(aircraft.GetWorld(), pos[0], pos[2]);
		float speed;
		Physics physics = aircraft.GetPhysics();
		if (physics)
			speed = physics.GetVelocity().Length();

		SCR_ChimeraCharacter pilot = GetPilot(aircraft);
		bool airborne = agl > AIRBORNE_AGL_M && speed > AIRBORNE_SPEED_MS;
		if (!pilot && !airborne && !IsCrewedWithoutCharacter(state))
		{
			// Empty and on the ground: no markers, unit number back in the pool
			ReleaseUnit(state);
			DeleteMarkers(state);
			state.m_bRadarOn = true;
			state.m_fLostS = -1;
			return;
		}

		UpdateIdentity(state, pilot);

		// Radar floor, civilian aircraft only, with hysteresis so a plane on the boundary doesn't flicker
		if (state.m_eUnit != RL_EAircraftUnit.CIVIL)
		{
			state.m_bRadarOn = true;
			state.m_fLostS = -1;
		}
		else if (state.m_bRadarOn && agl < RADAR_FLOOR_M)
		{
			state.m_bRadarOn = false;
			state.m_fLostS = 0;
		}
		else if (!state.m_bRadarOn && agl >= RADAR_RECOVER_M)
		{
			state.m_bRadarOn = true;
			state.m_fLostS = -1;
		}
		else if (!state.m_bRadarOn)
		{
			state.m_fLostS = state.m_fLostS + TICK_S;
		}

		bool lost = !state.m_bRadarOn;
		bool radarShown = state.m_bRadarOn || state.m_fLostS < LOST_SHOW_S;
		float yaw = aircraft.GetYawPitchRoll()[0];

		if (!state.m_Radar && !SpawnMarkers(state, pos, yaw))
			return;

		int flags = RL_EPlayerMarkerFlag.AIRCRAFT;
		if (state.m_bHeli)
			flags |= RL_EPlayerMarkerFlag.HELI;
		if (state.m_eUnit == RL_EAircraftUnit.AIR)
			flags |= RL_EPlayerMarkerFlag.POLICE;
		else if (state.m_eUnit == RL_EAircraftUnit.GUARDIAN)
			flags |= RL_EPlayerMarkerFlag.EMS;

		int radarFlags = flags;
		if (lost)
			radarFlags |= RL_EPlayerMarkerFlag.RADAR_LOST;
		state.m_Radar.SetState(radarFlags, -1);
		state.m_Radar.SetLabel(state.m_sLabel);
		state.m_Traffic.SetState(flags | RL_EPlayerMarkerFlag.TRAFFIC, -1);
		state.m_Traffic.SetLabel(state.m_sLabel);

		bool force = state.m_bNewMarkers;
		state.m_bNewMarkers = false;
		bool radarNewViewer;
		bool trafficNewViewer;
		for (int i = 0; i < m_aPlayers.Count(); i++)
		{
			int role = m_aRoles[i];
			bool radarOk = radarShown && (role & (ROLE_POLICE | ROLE_EMS)) != 0;
			bool trafficOk = false;
			if ((role & ROLE_CREW) != 0 && m_aViewerCraft[i] != aircraft)
			{
				float dx = m_aViewerPos[i][0] - pos[0];
				float dz = m_aViewerPos[i][2] - pos[2];
				trafficOk = dx * dx + dz * dz < TRAFFIC_RANGE_SQ;
			}

			if (ApplyVisibility(state.m_Radar, state.m_RadarViewers, m_aPlayers[i], radarOk, force))
				radarNewViewer = true;
			if (ApplyVisibility(state.m_Traffic, state.m_TrafficViewers, m_aPlayers[i], trafficOk, force))
				trafficNewViewer = true;
		}

		// Positions only for markers someone can see; the radar marker stays frozen under the floor
		if (!lost && (!state.m_RadarViewers.IsEmpty() || radarNewViewer))
			state.m_Radar.SetPosYaw(pos, yaw, MIN_MOVE_SQ, MIN_TURN_DEG, radarNewViewer);

		if (!state.m_TrafficViewers.IsEmpty() || trafficNewViewer)
		{
			state.m_Traffic.SetPosYaw(pos, yaw, MIN_MOVE_SQ, MIN_TURN_DEG, trafficNewViewer);
			state.m_Traffic.SetAlt(pos[1], MIN_ALT_M);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The pilot decides the kind and label; with nobody in the seat (pilot bailed) the last identity stays
	protected void UpdateIdentity(notnull RL_AircraftMarkerState state, SCR_ChimeraCharacter pilot)
	{
		if (!pilot)
			return;

		RL_EAircraftUnit unit = RL_EAircraftUnit.CIVIL;
		if (pilot.IsPolice())
			unit = RL_EAircraftUnit.AIR;
		else if (pilot.IsMedic())
			unit = RL_EAircraftUnit.GUARDIAN;

		ApplyIdentity(state, unit, pilot.GetCharacterId(), pilot.GetMapPrefix());
	}

	//------------------------------------------------------------------------------------------------
	//! Test seam: a harness's scripted aircraft (no character aboard) counts as crewed while this returns true
	protected bool IsCrewedWithoutCharacter(notnull RL_AircraftMarkerState state)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Unit kind, number and label from the pilot's kind, CID and callsign
	protected void ApplyIdentity(notnull RL_AircraftMarkerState state, RL_EAircraftUnit unit, string pilotCid, string callsign)
	{
		// A pilot of the same kind taking over mid-flight keeps the number; another kind changes the unit
		if (unit != state.m_eUnit)
		{
			ReleaseUnit(state);
			state.m_eUnit = unit;
		}

		if (unit == RL_EAircraftUnit.CIVIL)
		{
			state.m_sLabel = "N" + CivilNumber(state.m_Aircraft, pilotCid);
			return;
		}

		if (state.m_iUnitNo <= 0)
			state.m_iUnitNo = TakeNumber(unit);

		string label = "AIR ";
		if (unit == RL_EAircraftUnit.GUARDIAN)
			label = "GUARDIAN ";
		label = label + state.m_iUnitNo.ToString();

		if (!callsign.IsEmpty())
			label = label + " - " + callsign;

		state.m_sLabel = label;
	}

	//------------------------------------------------------------------------------------------------
	//! The owner's CID (the tail number stays with the airframe), else the pilot's CID
	protected static string CivilNumber(IEntity aircraft, string pilotCid)
	{
		RL_VehicleManagerComponent vehicleManager = RL_VehicleManagerComponent.Cast(aircraft.FindComponent(RL_VehicleManagerComponent));
		if (vehicleManager)
		{
			string owner = vehicleManager.GetOwnerId();
			if (IsCid(owner))
				return owner;
		}

		return pilotCid;
	}

	//------------------------------------------------------------------------------------------------
	//! A character ID: digits only. Not string.ToInt(): on an empty or non-numeric owner ID (an aircraft spawned
	//! without an owner) it throws "Wrong parameter value" (2026-11-11 airTraffic run).
	protected static bool IsCid(string value)
	{
		int len = value.Length();
		if (len == 0 || len > 12)
			return false;

		for (int i = 0; i < len; i++)
		{
			if (!"0123456789".Contains(value.Get(i)))
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int TakeNumber(RL_EAircraftUnit unit)
	{
		set<int> numbers = m_AirNumbers;
		if (unit == RL_EAircraftUnit.GUARDIAN)
			numbers = m_GuardianNumbers;

		int n = 1;
		while (numbers.Contains(n))
		{
			n++;
		}

		numbers.Insert(n);
		return n;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReleaseUnit(notnull RL_AircraftMarkerState state)
	{
		if (state.m_iUnitNo > 0)
		{
			if (state.m_eUnit == RL_EAircraftUnit.AIR)
				m_AirNumbers.RemoveItem(state.m_iUnitNo);
			else if (state.m_eUnit == RL_EAircraftUnit.GUARDIAN)
				m_GuardianNumbers.RemoveItem(state.m_iUnitNo);
		}

		state.m_iUnitNo = 0;
		state.m_eUnit = RL_EAircraftUnit.CIVIL;
	}

	//------------------------------------------------------------------------------------------------
	protected bool SpawnMarkers(notnull RL_AircraftMarkerState state, vector pos, float yaw)
	{
		state.m_Radar = SpawnMarker(state.m_Aircraft);
		state.m_Traffic = SpawnMarker(state.m_Aircraft);
		if (!state.m_Radar || !state.m_Traffic)
		{
			DeleteMarkers(state);
			return false;
		}

		state.m_Radar.SetPosYaw(pos, yaw, 0, 0, true);
		state.m_Traffic.SetPosYaw(pos, yaw, 0, 0, true);
		state.m_Traffic.SetAlt(pos[1], 0);
		state.m_RadarViewers.Clear();
		state.m_TrafficViewers.Clear();
		state.m_bNewMarkers = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected RL_PlayerMarkerEntity SpawnMarker(IEntity aircraft)
	{
		IEntity entity = RL_Utils.SpawnEntityPrefab(m_MarkerResource);
		RL_PlayerMarkerEntity marker = RL_PlayerMarkerEntity.Cast(entity);
		if (!marker)
		{
			if (entity)
				SCR_EntityHelper.DeleteEntityAndChildren(entity);

			if (!m_bSpawnErrorLogged)
			{
				Print("[RL_AircraftMarkers] Failed to spawn " + RL_PlayerMarkerManager.MARKER_PREFAB, LogLevel.ERROR);
				m_bSpawnErrorLogged = true;
			}

			return null;
		}

		marker.InitServer(0, aircraft);
		return marker;
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteMarkers(notnull RL_AircraftMarkerState state)
	{
		if (state.m_Radar)
			SCR_EntityHelper.DeleteEntityAndChildren(state.m_Radar);
		if (state.m_Traffic)
			SCR_EntityHelper.DeleteEntityAndChildren(state.m_Traffic);

		state.m_Radar = null;
		state.m_Traffic = null;
		state.m_RadarViewers.Clear();
		state.m_TrafficViewers.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Streams the marker to this player or not. Returns true when the player just started seeing it.
	protected static bool ApplyVisibility(RL_PlayerMarkerEntity marker, notnull set<int> viewers, int playerId, bool allowed, bool force)
	{
		if (!marker)
			return false;

		bool had = viewers.Contains(playerId);
		if (!force && had == allowed)
			return false;

		RplIdentity identity;
		if (!GetIdentity(playerId, identity))
			return false;

		RplComponent rpl = marker.GetRplComponent();
		if (!rpl)
			return false;

		rpl.EnableStreamingConNode(identity, !allowed);
		if (allowed)
		{
			viewers.Insert(playerId);
			return !had;
		}

		viewers.RemoveItem(playerId);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void StreamOut(RL_PlayerMarkerEntity marker, RplIdentity identity)
	{
		if (!marker)
			return;

		RplComponent rpl = marker.GetRplComponent();
		if (rpl)
			rpl.EnableStreamingConNode(identity, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_ChimeraCharacter GetPilot(IEntity aircraft)
	{
		Vehicle vehicle = Vehicle.Cast(aircraft);
		if (!vehicle)
			return null;

		PilotCompartmentSlot slot = vehicle.GetPilotCompartmentSlot();
		if (!slot)
			return null;

		SCR_ChimeraCharacter pilot = SCR_ChimeraCharacter.Cast(slot.GetOccupant());
		if (!pilot || !IsAlive(pilot))
			return null;

		return pilot;
	}

	//------------------------------------------------------------------------------------------------
	//! The aircraft this character sits in a cockpit seat of (pilot or co-pilot), or null
	protected static IEntity CockpitAircraft(notnull SCR_ChimeraCharacter character)
	{
		if (!character.IsInVehicle())
			return null;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return null;

		PilotCompartmentSlot slot = PilotCompartmentSlot.Cast(access.GetCompartment());
		if (!slot)
			return null;

		IEntity vehicle = slot.GetVehicle();
		if (!FindState(vehicle))
			return null;

		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsAlive(notnull SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent controller = character.GetCharacterController();
		return controller && controller.GetLifeState() != ECharacterLifeState.DEAD;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool GetIdentity(int playerId, out RplIdentity identity)
	{
		PlayerController controller = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!controller)
			return false;

		identity = controller.GetRplIdentity();
		return identity.IsValid();
	}
}
