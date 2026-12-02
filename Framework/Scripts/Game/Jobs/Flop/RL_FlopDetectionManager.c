// Server: Flop cameras read plates and spot wanted people, built on the trigger framework the racetrack checkpoints
// (RL_RaceCheckpointEntity) and the Lakeside safe zone (RL_ZoneEntity) use. Each registered camera gets its own trigger
// zone (RL_FlopTriggerEntity, FlopCamera_Trigger.et): a sphere of the camera's range that the engine queries for
// characters and vehicles once a second. After each query the zone hands everyone inside to CheckFromCamera, which runs
// the view check (range, 70 deg cone, height) and, for those in view, the warrant and plate checks below. Only a
// sighting costs more: the plate lookup (drivers), the cached backend lists, the line-of-sight traces, the alert.
// Who is checked: everyone in view for a warrant (on foot, driving, riding); the plate only through the driver, so a
// car is read once. Police and dead characters are skipped, GOV plates get no plate checks.
// What alerts (first match): the person has a warrant; the plate is on an active BOLO; the plate's registered owner
// has a warrant; the plate is registered to another vehicle model; a vehicle with plate slots shows no plate.
// Collections: the camera list holds only registered cameras (a fixed world set, removed on delete or fall), each with
// its zone; the warrant and BOLO sets are replaced whole on each refresh; per-player cooldowns live on the character
// (RL_FlopCharacter.c).
class RL_FlopDetectionManager
{
	protected static ref RL_FlopDetectionManager s_Instance;

	static const int WARRANT_REFRESH_MS = 300000;
	static const int BOLO_REFRESH_MS = 120000;
	static const int REFRESH_DELAY_MS = 5000;
	static const int CAMERA_COOLDOWN_S = 180;
	static const int ANY_COOLDOWN_S = 60;
	static const int QUIET_S = 5;
	static const int ALERT_S = 600;
	static const float MIN_TRAVEL_SPEED = 2;

	// No static const strings (the Game module's constant initializer limit, see RL_LicensePlateUtils)
	protected static ResourceName PoliceMarker() { return "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et"; }
	protected static ResourceName TriggerPrefab() { return "{C9676B3E3B01FEF1}Prefabs/Props/FlopCamera/FlopCamera_Trigger.et"; }

	protected ref array<RL_FlopCameraComponent> m_aCameras = {};
	protected ref map<RL_FlopCameraComponent, RL_FlopTriggerEntity> m_Triggers = new map<RL_FlopCameraComponent, RL_FlopTriggerEntity>();
	protected ref set<int> m_WarrantCids = new set<int>();
	protected ref map<string, string> m_BoloPlates = new map<string, string>();	// normalised plate -> BOLO reason
	protected ref ScriptInvoker m_OnAlert;
	protected int m_iNextCameraId;
	protected bool m_bRunning;

	static RL_FlopDetectionManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_FlopDetectionManager();
		return s_Instance;
	}

	//! Does not create the manager
	static void UnregisterCamera(RL_FlopCameraComponent camera)
	{
		if (s_Instance && camera) s_Instance.Unregister(camera);
	}

	//! (int cameraId, string kind, string characterId, string plate, string message) after each alert
	ScriptInvoker GetOnAlert()
	{
		if (!m_OnAlert) m_OnAlert = new ScriptInvoker();
		return m_OnAlert;
	}

	int GetCameraCount() { return m_aCameras.Count(); }

	//! The camera's trigger zone, or null
	RL_FlopTriggerEntity GetTrigger(RL_FlopCameraComponent camera) { return m_Triggers.Get(camera); }

	//------------------------------------------------------------------------------------------------
	// Cameras and their trigger zones
	void Register(RL_FlopCameraComponent camera)
	{
		if (!Replication.IsServer() || !camera || camera.GetDetectionId() > 0) return;
		m_aCameras.RemoveItem(null);	// left by a previous Workbench play session, whose components are gone
		m_iNextCameraId++;
		camera.SetDetectionId(m_iNextCameraId);
		m_aCameras.Insert(camera);

		// the zone sits on the pole; it is spawned through RL_Utils, the one path Narcos's trigger spawn guard allows
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		camera.GetOwner().GetWorldTransform(params.Transform);
		RL_FlopTriggerEntity trigger = RL_FlopTriggerEntity.Cast(RL_Utils.SpawnEntityPrefab(TriggerPrefab(), params));
		if (trigger)
		{
			trigger.SetCamera(camera);
			m_Triggers.Set(camera, trigger);
		}
		else
		{
			Print("[RL_FlopDetect] no trigger zone for camera " + m_iNextCameraId, LogLevel.ERROR);
		}
		if (!m_bRunning || m_aCameras.Count() == 1) Start();
	}

	void Unregister(RL_FlopCameraComponent camera)
	{
		if (!camera || camera.GetDetectionId() <= 0) return;
		RL_FlopTriggerEntity trigger = m_Triggers.Get(camera);
		if (trigger && !trigger.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(trigger);
		m_Triggers.Remove(camera);
		m_aCameras.RemoveItem(camera);
		camera.SetDetectionId(0);
		if (m_aCameras.IsEmpty()) Stop();
	}

	protected void Start()
	{
		m_bRunning = true;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(RefreshWarrants);
		queue.Remove(RefreshBolos);
		queue.CallLater(RefreshWarrants, WARRANT_REFRESH_MS, true);
		queue.CallLater(RefreshBolos, BOLO_REFRESH_MS, true);
		RefreshWarrants();
		RefreshBolos();
	}

	protected void Stop()
	{
		m_bRunning = false;
		if (!GetGame()) return;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(RefreshWarrants);
		queue.Remove(RefreshBolos);
		queue.Remove(RefreshSoon);
	}

	//------------------------------------------------------------------------------------------------
	// Backend lists. The manager is the persistent receiver; the results carry no entity.
	void RefreshWarrants()
	{
		RL_WarrantsDbHelper.GetInstance().GetAllWarrants(this, "OnWarrantsLoaded");
	}

	void RefreshBolos()
	{
		RL_BoloDbHelper.GetInstance().GetActiveBolos(this, "OnBolosLoaded");
	}

	//! REST callback: {"data": [warrant, ...]}. A failed refresh keeps the last good list.
	void OnWarrantsLoaded(bool success, string data)
	{
		if (!success) return;
		array<ref RL_WarrantData> warrants = {};
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(data) || !load.ReadValue("data", warrants)) return;
		m_WarrantCids.Clear();
		foreach (RL_WarrantData warrant : warrants)
		{
			if (warrant && warrant.GetCharacterId() > 0) m_WarrantCids.Insert(warrant.GetCharacterId());
		}
	}

	//! REST callback: {"data": [bolo, ...]}. Only BOLOs with a plate matter here.
	void OnBolosLoaded(bool success, string data)
	{
		if (!success) return;
		array<ref RL_BoloData> bolos = {};
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(data) || !load.ReadValue("data", bolos)) return;
		m_BoloPlates.Clear();
		foreach (RL_BoloData bolo : bolos)
		{
			if (!bolo) continue;
			string plate = RL_LicensePlateComponent.NormalizePlateText(bolo.GetLicensePlate());
			if (!plate.IsEmpty()) m_BoloPlates.Set(plate, bolo.GetReason());
		}
	}

	//! Server: refresh both lists soon, after a BOLO or warrant changed (the backend write has to land first).
	//! Does nothing while no camera is registered. Repeated calls fold into one refresh.
	static void RequestRefresh()
	{
		if (!s_Instance || !s_Instance.m_bRunning || !GetGame()) return;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(s_Instance.RefreshSoon);
		queue.CallLater(s_Instance.RefreshSoon, REFRESH_DELAY_MS, false);
	}

	protected void RefreshSoon()
	{
		RefreshWarrants();
		RefreshBolos();
	}

	int GetWarrantCount() { return m_WarrantCids.Count(); }
	bool HasWarrantCid(int characterId) { return m_WarrantCids.Contains(characterId); }
	bool HasBoloPlate(string plateText) { return m_BoloPlates.Contains(RL_LicensePlateComponent.NormalizePlateText(plateText)); }
	int GetBoloPlateCount() { return m_BoloPlates.Count(); }

	//------------------------------------------------------------------------------------------------
	//! Server, from a camera's trigger zone after its query: one character inside the zone. Works out the vehicle and
	//! seat, runs the camera's view check, then the warrant and plate checks.
	void CheckFromCamera(RL_FlopCameraComponent camera, SCR_ChimeraCharacter character)
	{
		if (!camera || !character || character.IsDeleted()) return;

		IEntity vehicle;
		bool driver;
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (access)
		{
			BaseCompartmentSlot slot = access.GetCompartment();
			if (slot)
			{
				vehicle = slot.GetVehicle();
				driver = PilotCompartmentSlot.Cast(slot) != null;
			}
		}

		vector position;
		if (vehicle) position = vehicle.GetOrigin();
		else position = character.GetOrigin();
		if (camera.Sees(position)) Check(camera, character, vehicle, driver);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: what this camera reads off the character (and the vehicle they are in), and the alert if any.
	//! The plate is read only for the driver; a passenger is checked for a warrant only.
	//! Returns true when an alert went out. Public for the test harness, which calls it with a parked vehicle.
	bool Check(notnull RL_FlopCameraComponent camera, notnull SCR_ChimeraCharacter character, IEntity vehicle, bool driver = true)
	{
		if (character.IsPolice()) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsDead()) return false;

		int cameraId = camera.GetDetectionId();
		int now = System.GetUnixTime();
		int state;	// on foot 0, driving 1, riding 2: the quiet window holds only while this stays the same
		if (vehicle && driver) state = 1;
		else if (vehicle) state = 2;
		if (!character.CanFlopAlert(cameraId, now) || character.IsFlopQuiet(cameraId, now, state)) return false;

		string kind;
		string detail;
		string title;		// the police notification's title
		string category;	// the dispatch call's category
		string markerText;	// the map marker's label
		string plateText;
		RL_LicensePlateComponent plate;
		if (vehicle && driver) plate = RL_LicensePlateUtils.FindMountedPlateComponent(vehicle);
		if (plate) plateText = plate.GetPlateText();

		if (character.GetHasWarrant())
		{
			kind = "warrant";
			title = "FLOP: WANTED PERSON";
			category = "Flop: Wanted Person";
			detail = "Wanted person " + character.GetCharacterName() + " seen";
			markerText = "Flop: wanted " + character.GetCharacterName();
			if (vehicle && driver)
			{
				detail += " driving (" + VehicleName(vehicle) + PlateSuffix(plateText) + ")";
				if (!plateText.IsEmpty()) markerText += ", " + plateText;
			}
			else if (vehicle) detail += " riding in a vehicle (" + VehicleName(vehicle) + ")";
			else detail += " on foot";
		}
		else if (vehicle && driver && !(plate && plate.GetPlateType() == RL_ELicensePlateType.GOV))
		{
			string boloReason;
			string normalized = RL_LicensePlateComponent.NormalizePlateText(plateText);
			if (plate && !normalized.IsEmpty() && m_BoloPlates.Find(normalized, boloReason))
			{
				kind = "bolo";
				title = "FLOP: BOLO PLATE";
				category = "Flop: BOLO Plate";
				detail = "BOLO plate " + plateText + " seen (" + VehicleName(vehicle) + ")";
				if (!boloReason.IsEmpty()) detail += ", BOLO: " + boloReason;
				markerText = "Flop: BOLO " + plateText;
			}
			else if (plate && plate.GetOwnerId().ToInt() > 0 && m_WarrantCids.Contains(plate.GetOwnerId().ToInt()))
			{
				kind = "owner";
				title = "FLOP: WANTED OWNER'S CAR";
				category = "Flop: Wanted Owner";
				detail = "Plate " + plateText + " seen (" + VehicleName(vehicle) + "), registered owner " + plate.GetOwnerName() + " has an active warrant";
				markerText = "Flop: " + plateText + ", owner wanted";
			}
			else if (plate && camera.AlertsPlateMismatch() && !plate.GetVehiclePrefab().IsEmpty()
				&& plate.GetVehiclePrefab() != RL_ShopUtils.ExtractEntityPrefabName(vehicle))
			{
				kind = "mismatch";
				title = "FLOP: SWAPPED PLATE";
				category = "Flop: Swapped Plate";
				detail = "Plate " + plateText + " seen on the wrong vehicle (" + VehicleName(vehicle) + "): it is registered to another model";
				markerText = "Flop: " + plateText + ", swapped plate";
			}
			else if (!plate && camera.AlertsNoPlate() && RL_LicensePlateUtils.VehicleHasPlateSlots(vehicle))
			{
				kind = "noplate";
				title = "FLOP: NO PLATE";
				category = "Flop: No Plate";
				detail = "Vehicle with no plate seen (" + VehicleName(vehicle) + ")";
				markerText = "Flop: no plate, " + VehicleName(vehicle);
			}
		}
		if (kind.IsEmpty())
		{
			// nothing to report: this camera reads them again in QUIET_S, not every second while they stay in view
			character.SetFlopQuiet(cameraId, now + QUIET_S, state);
			return false;
		}

		IEntity target = vehicle;
		if (!target) target = character;
		bool readPlate = kind == "bolo" || kind == "owner" || kind == "mismatch";
		if (!HasLineOfSight(camera, character, vehicle, readPlate)) return false;

		character.MarkFlopAlert(cameraId, now);

		// the camera is the caller: police see "From: Flop camera (Route 1)" under the notification and in dispatch
		string cameraLabel = camera.GetCameraName();
		if (!camera.GetLocationName().IsEmpty()) cameraLabel += " (" + camera.GetLocationName() + ")";
		string heading = Heading(target);
		string report = detail;
		if (!heading.IsEmpty())
		{
			report += ", heading " + heading;
			markerText += ", " + CompassShort(heading);
		}
		report += ".";
		string message = cameraLabel + ": " + report;

		vector position = target.GetOrigin();
		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, PoliceMarker(), markerText, ALERT_S * 1000);
		int markerId;
		if (marker) markerId = RL_MapUtils.GetMarkerRplId(marker);
		RL_Utils.NotifyAllPolice(report, title, category, position, -1, cameraLabel, ALERT_S, markerId);

		Print("[RL_FlopDetect] alert camera=" + cameraId + " kind=" + kind + " cid=" + character.GetCharacterId() + " plate=" + plateText);
		if (m_OnAlert) m_OnAlert.Invoke(cameraId, kind, character.GetCharacterId(), plateText, message);
		return true;
	}

	//! Server, for tests and admin tools: the character can be alerted on again at once
	void ClearCooldown(SCR_ChimeraCharacter character)
	{
		if (character) character.ClearFlopAlert();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: can the camera see what it is about to report? Run only for a sighting that would alert.
	//! - readPlate (BOLO, wanted owner, swapped plate): a mounted plate that faces the lens (the lens is in front of the
	//!   plate's face, not edge-on or behind it) with a clear line to just in front of it. Every plate slot is tried.
	//! - a vehicle otherwise (wanted driver or passenger, no plate): its centre, front or back, any part of it counting.
	//! - a person on foot: their head or chest.
	//! Anything a projectile trace stops on blocks the view, fences included. Public for the test harnesses.
	bool HasLineOfSight(notnull RL_FlopCameraComponent camera, notnull SCR_ChimeraCharacter character, IEntity vehicle, bool readPlate)
	{
		vector lens = camera.GetLensPosition();
		array<IEntity> exclude = {camera.GetOwner(), character};
		if (vehicle && readPlate)
		{
			array<RL_LicensePlateComponent> plates = {};
			RL_LicensePlateUtils.GetSlotPlates(vehicle, plates);
			foreach (RL_LicensePlateComponent plate : plates)
			{
				if (!plate.IsMounted()) continue;
				IEntity plateEntity = plate.GetOwner();
				vector mat[4];
				plateEntity.GetWorldTransform(mat);
				vector toLens = lens - mat[3];
				float distance = toLens.Length();
				// the plate's face is its forward axis (the rear slot is turned 180 deg); 0.1 = within about 84 deg of square on
				if (distance < 0.1 || vector.Dot(mat[2], toLens) < 0.1 * distance) continue;
				exclude.Insert(plateEntity);
				if (TraceClear(lens, mat[3] + mat[2] * 0.05, exclude, null)) return true;
			}
			return false;
		}
		if (vehicle)
		{
			exclude.Insert(vehicle);
			vector mins, maxs;
			vehicle.GetBounds(mins, maxs);
			float x = (mins[0] + maxs[0]) * 0.5;
			float y = (mins[1] + maxs[1]) * 0.5;
			if (TraceClear(lens, vehicle.CoordToParent(Vector(x, y, (mins[2] + maxs[2]) * 0.5)), exclude, vehicle)) return true;
			if (TraceClear(lens, vehicle.CoordToParent(Vector(x, y, maxs[2] * 0.8)), exclude, vehicle)) return true;
			return TraceClear(lens, vehicle.CoordToParent(Vector(x, y, mins[2] * 0.8)), exclude, vehicle);
		}
		vector feet = character.GetOrigin();
		if (TraceClear(lens, feet + Vector(0, 1.6, 0), exclude, null)) return true;
		return TraceClear(lens, feet + Vector(0, 1.1, 0), exclude, null);
	}

	//! One line of sight from start to end, the way a projectile trace sees the world. It is clear when it gets within
	//! 15 cm of the end, or when it hits part of acceptRoot (a slotted door or bumper of the vehicle looked at).
	protected bool TraceClear(vector start, vector end, notnull array<IEntity> exclude, IEntity acceptRoot)
	{
		TraceParam trace = new TraceParam();
		trace.Start = start;
		trace.End = end;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.ExcludeArray = exclude;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		float hit = GetGame().GetWorld().TraceMove(trace, null);
		if ((1 - hit) * vector.Distance(start, end) <= 0.15) return true;
		IEntity what = trace.TraceEnt;
		return what && acceptRoot && what.GetRootParent() == acceptRoot;
	}

	protected static string VehicleName(IEntity vehicle)
	{
		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(vehicle.FindComponent(SCR_EditableEntityComponent));
		if (editable)
		{
			SCR_UIInfo info = editable.GetInfo(vehicle);
			if (info)
			{
				string name = info.GetName();
				if (!name.IsEmpty() && !name.StartsWith("#")) return name;
			}
		}
		return "vehicle";
	}

	protected static string PlateSuffix(string plateText)
	{
		if (plateText.IsEmpty()) return " with no plate";
		return ", plate " + plateText;
	}

	//! The compass direction the target is moving in, or empty when it stands still
	protected static string Heading(IEntity target)
	{
		Physics physics = target.GetPhysics();
		if (!physics) return "";
		vector velocity = physics.GetVelocity();
		velocity[1] = 0;
		if (velocity.Length() < MIN_TRAVEL_SPEED) return "";
		return Compass(velocity);
	}

	//! "northeast" -> "NE", for the map marker
	protected static string CompassShort(string direction)
	{
		string shortName = direction.Substring(0, 1);
		int split = direction.IndexOf("east");
		if (split < 0) split = direction.IndexOf("west");
		if (split > 0) shortName += direction.Substring(split, 1);
		shortName.ToUpper();
		return shortName;
	}

	// World +Z is north, +X east
	protected static string Compass(vector direction)
	{
		float degrees = Math.Atan2(direction[0], direction[2]) * Math.RAD2DEG;
		if (degrees < 0) degrees += 360;
		int sector = Math.Round(degrees / 45);
		switch (sector % 8)
		{
			case 0: return "north";
			case 1: return "northeast";
			case 2: return "east";
			case 3: return "southeast";
			case 4: return "south";
			case 5: return "southwest";
			case 6: return "west";
		}
		return "northwest";
	}
}
