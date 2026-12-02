//! 2026-11-26, Skywarden ISR camera identification. Blake: "if the operator points the camera at someone, if they have a
//! phone on them, it can give them the name of the person and if they are wanted in a little popup and show the radio
//! frequencies they are currently on and it will set one of the operators radio frequency to it. in the MDT we need to
//! make it output the logs into the Stingray app so they can go back and see what was output, this is primarily client
//! side".
//! The scan, popup and log are client side. While a police officer looks through an aircraft camera ball's sight
//! (FEN_2DSightsComponent in ADS on a turret with an FEN_TurretCamera, carried by an RL aircraft), the player nearest the
//! crosshair, in line of sight and within RANGE_M, is held for HOLD_MS; then one request goes to the server
//! (SCR_ChimeraCharacter.AskCameraId). Clients do not receive other players' inventories (tested 11-26: the target's
//! phone was invisible to the operator's client), so the server reads the phone (the Roleplay Radio item) and its
//! frequencies, tunes one of the officer's channels to the first one and answers; the client shows the popup and writes
//! the local log (RL_CameraIdLog) that the Stingray app lists. No backend call.

//! Checks both sides use: the officer's camera seat, the cone and the line of sight.
class RL_CameraId
{
	static const float RANGE_M = 3000;
	static const float CHEST_M = 1.0;
	//! Client pick: within this of the crosshair (at least MIN_MISS_M off the line).
	static const float CONE_DEG = 0.6;
	static const float MIN_MISS_M = 2.0;
	//! Server check: wider, for the turret aim reaching the server a little later than the client sees it.
	static const float SERVER_CONE_DEG = 3.0;
	static const float SERVER_MIN_MISS_M = 6.0;

	protected static ref TraceParam s_Trace;
	protected static IEntity s_TraceAircraft;

	//! The aircraft camera ball whose turret seat this character sits in.
	static bool SensorSeat(SCR_ChimeraCharacter character, out FEN_TurretCamera camera, out IEntity aircraft)
	{
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access || !access.IsInCompartment())
			return false;
		TurretCompartmentSlot slot = TurretCompartmentSlot.Cast(access.GetCompartment());
		if (!slot || !slot.GetOwner())
			return false;
		IEntity ball = slot.GetOwner();
		camera = FEN_TurretCamera.Cast(ball.FindComponent(FEN_TurretCamera));
		aircraft = ball.GetRootParent();
		return camera && aircraft && aircraft != ball && aircraft.FindComponent(RL_AircraftFlightInput);
	}

	//! Camera eye (world) and look direction.
	static bool CameraRay(FEN_TurretCamera camera, out vector eye, out vector fwd)
	{
		if (!camera)
			return false;
		FEN_CameraPointInfo info = camera.GetTurretCameraPointInfo();
		if (!info)
			return false;
		vector mat[4];
		info.GetTransform(mat);
		eye = mat[3];
		fwd = mat[2];
		return true;
	}

	//! How far the target's chest is off the look line, as a fraction of its distance along it; -1 when out of the cone
	//! or range.
	static float ConeScore(vector eye, vector fwd, SCR_ChimeraCharacter target, float coneDeg, float minMissM)
	{
		vector to = target.GetOrigin() + Vector(0, CHEST_M, 0) - eye;
		float along = vector.Dot(to, fwd);
		if (along <= 1 || along > RANGE_M)
			return -1;
		float miss = (to - fwd * along).Length();
		if (miss > Math.Max(minMissM, along * Math.Tan(coneDeg * Math.DEG2RAD)))
			return -1;
		return miss / along;
	}

	//! Nothing but the target (or the vehicle it sits in) between the camera and its chest.
	static bool InSight(vector eye, SCR_ChimeraCharacter target, IEntity aircraft)
	{
		if (!s_Trace)
		{
			s_Trace = new TraceParam();
			s_Trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			s_Trace.LayerMask = EPhysicsLayerPresets.Projectile;
		}
		vector aim = target.GetOrigin() + Vector(0, CHEST_M, 0);
		vector dir = aim - eye;
		dir.Normalize();
		s_Trace.Start = eye + dir * 0.5;
		s_Trace.End = aim;
		s_Trace.TraceEnt = null;
		s_TraceAircraft = aircraft;
		float frac = target.GetWorld().TraceMove(s_Trace, IgnoreAircraft);
		s_TraceAircraft = null;
		if (frac >= 0.98)
			return true;
		IEntity hit = s_Trace.TraceEnt;
		if (!hit)
			return false;
		IEntity hitRoot = hit.GetRootParent();
		return hit == target || hitRoot == target || hitRoot == target.GetRootParent();
	}

	protected static bool IgnoreAircraft(notnull IEntity other)
	{
		return other != s_TraceAircraft && other.GetRootParent() != s_TraceAircraft;
	}

	//! Server: the phone (any item with the radio component the phone system uses) the target carries, as
	//! RL_PhoneUtils.HasCarriedPhone decides it.
	static BaseRadioComponent FindPhone(SCR_ChimeraCharacter target)
	{
		InventoryStorageManagerComponent inventory = RL_Comp<InventoryStorageManagerComponent>.Find(target);
		if (!inventory)
			return null;
		array<IEntity> items = {};
		array<typename> radioComponents = {BaseRadioComponent};
		inventory.FindItemsWithComponents(items, radioComponents, EStoragePurpose.PURPOSE_ANY);
		foreach (IEntity item : items)
		{
			if (!item || item.IsDeleted())
				continue;
			BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
			if (radio && RL_InventoryUtils.GetStorageHierachyRoot(item) == target)
				return radio;
		}
		return null;
	}

	//! As the Radio app shows it (RL_RadioUtils.HzToKhz).
	static string FreqText(int freq)
	{
		return RL_RadioUtils.HzToKhz(freq).ToString(-1, 3);
	}

	//! 8-figure grid (10 m).
	static string Grid(vector pos)
	{
		int x = Math.Round(pos[0] / 10);
		int z = Math.Round(pos[2] / 10);
		return x.ToString(4) + " " + z.ToString(4);
	}
}

//! Client: the scan while the sight is up, and the popup and log for the server's answer.
class RL_CameraIdClient
{
	protected static const int TICK_MS = 250;
	protected static const int HOLD_MS = 1000;
	protected static const int REPEAT_MS = 60000;

	protected static FEN_TurretCamera s_Camera;
	protected static IEntity s_Aircraft;
	protected static string s_sCandidate;
	protected static int s_iCandidateSince;
	protected static string s_sLastId;
	protected static int s_iLastIdAt = -1;

	//! From the sight (FEN_2DSightsComponent) on the operator's machine: start scanning when it is an aircraft camera ball
	//! and the local character is police.
	static void OnSightActivated(IEntity sightOwner)
	{
		if (!sightOwner || RL_Utils.IsDedicatedServer())
			return;
		FEN_TurretCamera camera = FEN_TurretCamera.Cast(sightOwner.FindComponent(FEN_TurretCamera));
		if (!camera)
			return;
		IEntity aircraft = sightOwner.GetRootParent();
		if (!aircraft || aircraft == sightOwner || !aircraft.FindComponent(RL_AircraftFlightInput))
			return;
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		if (!me || !me.IsPolice())
			return;
		s_Camera = camera;
		s_Aircraft = aircraft;
		s_sCandidate = string.Empty;
		GetGame().GetCallqueue().Remove(Tick);
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	static void OnSightDeactivated(IEntity sightOwner)
	{
		if (s_Camera && sightOwner && sightOwner.FindComponent(FEN_TurretCamera) == s_Camera)
			Stop();
	}

	protected static void Stop()
	{
		GetGame().GetCallqueue().Remove(Tick);
		s_Camera = null;
		s_Aircraft = null;
		s_sCandidate = string.Empty;
	}

	protected static void Tick()
	{
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		vector eye;
		vector fwd;
		if (!me || me.IsDeleted() || !s_Aircraft || s_Aircraft.IsDeleted() || !me.IsInVehicle() || !RL_CameraId.CameraRay(s_Camera, eye, fwd))
		{
			Stop();
			return;
		}

		// The player nearest the crosshair.
		SCR_ChimeraCharacter best;
		float bestScore = 1000000;
		foreach (SCR_ChimeraCharacter c : RL_Utils.GetAllCharacters())
		{
			if (!c || c == me || c.IsDeleted() || c.GetRootParent() == s_Aircraft)
				continue;
			float score = RL_CameraId.ConeScore(eye, fwd, c, RL_CameraId.CONE_DEG, RL_CameraId.MIN_MISS_M);
			if (score >= 0 && score < bestScore)
			{
				bestScore = score;
				best = c;
			}
		}
		if (!best || !RL_CameraId.InSight(eye, best, s_Aircraft))
		{
			s_sCandidate = string.Empty;
			return;
		}

		string id = best.GetCharacterId();
		int now = System.GetTickCount();
		if (id != s_sCandidate)
		{
			s_sCandidate = id;
			s_iCandidateSince = now;
			return;
		}
		if (now - s_iCandidateSince < HOLD_MS)
			return;
		if (id == s_sLastId && s_iLastIdAt != -1 && now - s_iLastIdAt < REPEAT_MS)
			return;
		s_sLastId = id;
		s_iLastIdAt = now;
		me.AskCameraId(best);
	}

	//! The server's answer (SCR_ChimeraCharacter.RpcDo_CameraIdResult): popup, and the log when a phone was found.
	static void OnResult(string name, bool wanted, bool phone, string freqText, string tuned, vector pos)
	{
		if (!phone)
		{
			RL_Utils.Notify("No phone signal on the person in the crosshair.", "CAMERA ID", 5, RL_NotificationType.PRIMARY);
			return;
		}
		string text = name;
		if (wanted)
			text += "\nWANTED: active warrant";
		else
			text += "\nNo active warrant";
		text += "\nRadio: " + freqText;
		if (!tuned.IsEmpty())
			text += "\n" + tuned;
		int type = RL_NotificationType.PRIMARY;
		if (wanted)
			type = RL_NotificationType.WARNING;
		RL_Utils.Notify(text, "CAMERA ID", 10, type);
		RL_CameraIdLog.Add(name, wanted, freqText, tuned, RL_CameraId.Grid(pos));
	}
}

//! Client-local log of camera identifications, shown in the Stingray app. One line per hit, the newest last, at most
//! MAX_LINES kept (the file is rewritten when it grows past that). Fields are separated by "|":
//! local date and time | name | 1 when wanted | frequencies | what was tuned | grid.
class RL_CameraIdLog
{
	protected static const string FOLDER = "$profile:NarcosLife";
	protected static const string PATH = "$profile:NarcosLife/StingrayCameraLog.txt";
	protected static const int MAX_LINES = 200;
	protected static ref array<string> s_aLines;

	static array<string> GetLines()
	{
		Load();
		return s_aLines;
	}

	static void Add(string name, bool wanted, string freqs, string tuned, string grid)
	{
		Load();
		string flag = "0";
		if (wanted)
			flag = "1";
		string line = SCR_DateTimeHelper.GetDateTimeLocal() + "|" + Clean(name) + "|" + flag + "|" + Clean(freqs) + "|" + Clean(tuned) + "|" + grid;
		s_aLines.Insert(line);
		if (s_aLines.Count() > MAX_LINES)
		{
			while (s_aLines.Count() > MAX_LINES)
				s_aLines.RemoveOrdered(0);
			Write(FileMode.WRITE, s_aLines);
			return;
		}
		array<string> added = {line};
		Write(FileMode.APPEND, added);
	}

	//! Splits a stored line; false when it is not one of ours.
	static bool Parse(string line, out string when, out string name, out bool wanted, out string freqs, out string tuned, out string grid)
	{
		array<string> f = {};
		line.Split("|", f, false);
		if (f.Count() < 6)
			return false;
		when = f[0];
		name = f[1];
		wanted = f[2] == "1";
		freqs = f[3];
		tuned = f[4];
		grid = f[5];
		return true;
	}

	protected static string Clean(string s)
	{
		s.Replace("|", "/");
		s.Replace("\n", " ");
		return s;
	}

	protected static void Load()
	{
		if (s_aLines)
			return;
		s_aLines = {};
		if (!FileIO.FileExists(PATH))
			return;
		FileHandle file = FileIO.OpenFile(PATH, FileMode.READ);
		if (!file)
			return;
		string line;
		while (file.ReadLine(line) > 0)
			s_aLines.Insert(line);
		file.Close();
		while (s_aLines.Count() > MAX_LINES)
			s_aLines.RemoveOrdered(0);
	}

	protected static void Write(FileMode mode, array<string> lines)
	{
		FileIO.MakeDirectory(FOLDER);
		FileHandle file = FileIO.OpenFile(PATH, mode);
		if (!file)
		{
			Print("[RL_CameraId] could not write " + PATH, LogLevel.WARNING);
			return;
		}
		foreach (string line : lines)
			file.WriteLine(line);
		file.Close();
	}
}

modded class FEN_2DSightsComponent
{
	protected override void OnSightADSActivated()
	{
		super.OnSightADSActivated();
		RL_CameraIdClient.OnSightActivated(GetOwner());
	}

	protected override void OnSightADSDeactivated()
	{
		super.OnSightADSDeactivated();
		RL_CameraIdClient.OnSightDeactivated(GetOwner());
	}
}
