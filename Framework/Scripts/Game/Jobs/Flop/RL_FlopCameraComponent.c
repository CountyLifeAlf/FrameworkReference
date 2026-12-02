// Flop camera pole, standing or cut down. The server owns the state; clients only present it.
// Standing: offers the cut (RL_FlopCutAction, timed by RL_FlopCutManager). While a cut runs, m_bSawRunning plays the
// saw on every client at the pole. When the cut completes the server sets m_bFalling: every client hides the pole,
// shows the stump and plays the top half tipping over about the cut (FALL_MS, local entities only), landing in the
// cut model's pose; then the server spawns the cut prefab in place and deletes this pole (RL_FlopCutManager).
// Clients that stream in mid-cut or mid-fall catch up from the replicated values.
// Detection: a standing pole registers with RL_FlopDetectionManager on the server and leaves it when it starts to
// fall or is deleted. The manager asks Sees() (range and view, flat, no world query) for players in its grid cells.
[ComponentEditorProps(category: "Narcos/Police", description: "Flop camera pole")]
class RL_FlopCameraComponentClass : ScriptComponentClass {}

class RL_FlopCameraComponent : ScriptComponent
{
	[Attribute("0", desc: "This is the cut-down prefab: no cut action")]
	protected bool m_bCutDown;

	[Attribute("", UIWidgets.ResourceNamePicker, "Prefab spawned in place once the pole has been cut and has fallen", params: "et")]
	protected ResourceName m_rCutPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Stump model shown while the top falls", params: "xob")]
	protected ResourceName m_rStumpModel;

	[Attribute("", UIWidgets.ResourceNamePicker, "Falling top half model, in pole space", params: "xob")]
	protected ResourceName m_rFallTopModel;

	[Attribute("Flop camera", desc: "Name used in the police and DPW notices")]
	protected string m_sCameraName;

	[Attribute("", desc: "Road or place named in police alerts, e.g. Route 1 northbound (empty: none)")]
	protected string m_sLocationName;

	[Attribute("40", desc: "How far the camera reads plates and faces, metres")]
	protected float m_fRange;

	[Attribute("70", desc: "Width of the camera's view in degrees, centred on the pole's forward axis")]
	protected float m_fViewDeg;

	[Attribute("1", desc: "Alert police when a vehicle with plate slots passes with no plate mounted")]
	protected bool m_bAlertNoPlate;

	[Attribute("1", desc: "Alert police when a plate is registered to a different vehicle model")]
	protected bool m_bAlertPlateMismatch;

	[RplProp(onRplName: "OnSawChanged")]
	protected bool m_bSawRunning;

	[RplProp(onRplName: "OnFallingChanged")]
	protected bool m_bFalling;

	static const int FALL_MS = 1800;
	protected static const string SAW_EVENT = "SOUND_FLOPSAW";
	protected static const ResourceName COMMON_SOUNDS = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";

	// The fall, the same as the cut model's Blender build (flop_fallparts.py, verified against its keyframes):
	// in Blender axes the top half turns FALL_TWIST about the pole, then FALL_TIP over, about a pivot that moves from
	// the cut (FALL_CUT_HEIGHT up) to FALL_SLIDE out on the ground (the pole's radius up). Game axes are Blender's
	// X, Z, Y (the model's Coords XZY).
	protected static const float FALL_TIP_DEG = 87;
	protected static const float FALL_TWIST_DEG = 75;
	protected static const float FALL_CUT_HEIGHT = 0.5;
	protected static const float FALL_SLIDE = 0.3;
	protected static const float FALL_REST_HEIGHT = 0.0318;

	protected ref SCR_AudioSource m_SawSound;	// ref: nothing else holds the source, a weak member is freed at once
	protected IEntity m_StumpVisual;
	protected IEntity m_TopVisual;
	protected float m_fFallStartMs;

	// Server, detection: set while registered with RL_FlopDetectionManager. The pole never moves, so the lens
	// position and the view's forward direction are cached once.
	protected int m_iDetectionId;
	protected vector m_vLens;
	protected vector m_vViewForward;
	protected float m_fCosHalfView;

	protected static const float VIEW_HEIGHT = 15;

	bool IsCutDown() { return m_bCutDown; }
	bool IsFalling() { return m_bFalling; }
	bool IsSawRunning() { return m_bSawRunning; }
	bool CanBeCut() { return !m_bCutDown && !m_bFalling && !m_bSawRunning; }
	ResourceName GetCutPrefab() { return m_rCutPrefab; }
	string GetCameraName() { return m_sCameraName; }
	string GetLocationName() { return m_sLocationName; }
	float GetRange() { return m_fRange; }
	bool AlertsNoPlate() { return m_bAlertNoPlate; }
	bool AlertsPlateMismatch() { return m_bAlertPlateMismatch; }

	//------------------------------------------------------------------------------------------------
	// Server, detection (RL_FlopDetectionManager)
	int GetDetectionId() { return m_iDetectionId; }
	vector GetLensPosition() { return m_vLens; }

	void SetDetectionId(int id)
	{
		m_iDetectionId = id;
		if (id <= 0) return;
		IEntity owner = GetOwner();
		// the lens in pole space (flop_build.py: Z_CAM 2.95 up, Y_CAMBACK forward, in game axes); no vector constant,
		// the client's Game module is at its static initializer cap (Toolbox G01)
		m_vLens = owner.CoordToParent(Vector(0, 2.95, 0.2));
		vector forward = owner.GetTransformAxis(2);
		forward[1] = 0;
		m_vViewForward = forward.Normalized();
		m_fCosHalfView = Math.Cos(m_fViewDeg * 0.5 * Math.DEG2RAD);
	}

	//! Server: the point is within range and inside the view, measured flat from the lens. No world query.
	bool Sees(vector point)
	{
		if (m_iDetectionId <= 0 || m_bFalling) return false;
		vector toPoint = point - m_vLens;
		if (toPoint[1] > VIEW_HEIGHT || toPoint[1] < -VIEW_HEIGHT) return false;	// aircraft overhead, a bridge below
		toPoint[1] = 0;
		float distanceSq = toPoint.LengthSq();
		if (distanceSq > m_fRange * m_fRange || distanceSq < 0.25) return false;
		return vector.Dot(m_vViewForward, toPoint) >= m_fCosHalfView * Math.Sqrt(distanceSq);
	}

	//! Client: the falling top's world transform while the fall plays (false when there is none)
	bool GetFallTopTransform(out vector transform[4])
	{
		if (!m_TopVisual) return false;
		m_TopVisual.GetWorldTransform(transform);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server
	void SetSawRunning(bool running)
	{
		if (!Replication.IsServer() || m_bSawRunning == running) return;
		m_bSawRunning = running;
		Replication.BumpMe();
		if (!RL_Utils.IsDedicatedServer()) OnSawChanged();
	}

	void StartFall()
	{
		if (!Replication.IsServer() || m_bFalling) return;
		RL_FlopDetectionManager.UnregisterCamera(this);
		m_bFalling = true;
		m_bSawRunning = false;
		Replication.BumpMe();
		if (!RL_Utils.IsDedicatedServer())
		{
			OnSawChanged();
			OnFallingChanged();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Clients
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode()) return;
		if (Replication.IsServer() && !m_bCutDown) RL_FlopDetectionManager.GetInstance().Register(this);
		if (RL_Utils.IsDedicatedServer()) return;
		GetGame().GetCallqueue().CallLater(CatchUp, 100, false);
	}

	protected void CatchUp()
	{
		if (m_bSawRunning) OnSawChanged();
		if (m_bFalling) OnFallingChanged();
	}

	protected void OnSawChanged()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_bSawRunning) StartSawSound();
		else StopSawSound();
	}

	protected void StartSawSound()
	{
		StopSawSound();
		IEntity owner = GetOwner();
		SCR_SoundManagerModule manager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!owner || !manager) return;

		SCR_AudioSourceConfiguration config = new SCR_AudioSourceConfiguration();
		config.m_sSoundProject = COMMON_SOUNDS;
		config.m_sSoundEventName = SAW_EVENT;
		config.m_eFlags = SCR_Enum.RemoveFlag(config.m_eFlags, EAudioSourceConfigurationFlag.Static);

		// null when the listener is out of the event's range; a client that walks up mid-cut hears nothing until the
		// next cut (30 s), accepted
		m_SawSound = manager.CreateAudioSource(owner, config, owner.GetOrigin() + Vector(0, 0.5, 0));
		if (m_SawSound) manager.PlayAudioSource(m_SawSound);
	}

	//! Client, for checks: a saw sound source exists
	bool HasSawSound() { return m_SawSound != null; }

	protected void StopSawSound()
	{
		if (!m_SawSound) return;
		SCR_SoundManagerModule manager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (manager) manager.TerminateAudioSource(m_SawSound);
		m_SawSound = null;
	}

	protected void OnFallingChanged()
	{
		if (RL_Utils.IsDedicatedServer() || !m_bFalling || m_TopVisual) return;
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		m_TopVisual = SpawnVisual(m_rFallTopModel);
		if (!m_TopVisual) return;
		m_StumpVisual = SpawnVisual(m_rStumpModel);
		owner.ClearFlags(EntityFlags.VISIBLE, false);

		m_fFallStartMs = GetGame().GetWorld().GetWorldTime();
		GetGame().GetCallqueue().Remove(TickFall);
		GetGame().GetCallqueue().CallLater(TickFall, 0, true);
	}

	// A local, non-replicated entity showing one model at the pole's transform
	protected IEntity SpawnVisual(ResourceName model)
	{
		if (model.IsEmpty()) return null;
		Resource resource = Resource.Load(model);
		if (!resource || !resource.IsValid()) return null;

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		GetOwner().GetWorldTransform(spawnParams.Transform);
		IEntity visual = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), spawnParams);
		if (!visual) return null;
		visual.SetObject(resource.GetResource().ToVObject(), "");
		visual.Update();
		return visual;
	}

	// Blender Ry: a vector turned by the angle with this cosine and sine about Blender Y
	protected static vector TurnBlenderY(vector v, float c, float s)
	{
		return Vector(v[0] * c + v[2] * s, v[1], -v[0] * s + v[2] * c);
	}

	// Blender vector to game axes (XZY)
	protected static vector ToGame(vector v)
	{
		return Vector(v[0], v[2], v[1]);
	}

	// The falling top's pose relative to the pole at fall progress 0..1, in game axes
	static void FallPose(float progress, out vector pose[4])
	{
		float tip = FALL_TIP_DEG * Math.DEG2RAD * progress;
		float twist = FALL_TWIST_DEG * Math.DEG2RAD * progress;
		float ct = Math.Cos(tip);
		float st = Math.Sin(tip);
		float cp = Math.Cos(twist);
		float sp = Math.Sin(twist);

		vector bx = TurnBlenderY(Vector(cp, sp, 0), ct, st);
		vector by = TurnBlenderY(Vector(-sp, cp, 0), ct, st);
		vector bz = TurnBlenderY(Vector(0, 0, 1), ct, st);
		vector pivot = Vector(FALL_SLIDE * progress, 0, FALL_CUT_HEIGHT + (FALL_REST_HEIGHT - FALL_CUT_HEIGHT) * progress);
		vector origin = pivot - bz * FALL_CUT_HEIGHT;

		pose[0] = ToGame(bx);
		pose[1] = ToGame(bz);
		pose[2] = ToGame(by);
		pose[3] = ToGame(origin);
	}

	protected void TickFall()
	{
		IEntity owner = GetOwner();
		if (!m_TopVisual || !owner || owner.IsDeleted())
		{
			GetGame().GetCallqueue().Remove(TickFall);
			return;
		}

		float t = (GetGame().GetWorld().GetWorldTime() - m_fFallStartMs) / FALL_MS;
		if (t > 1) t = 1;

		vector local[4];
		FallPose(t * t, local);	// a toppling pole speeds up as it goes over

		vector poleTransform[4];
		owner.GetWorldTransform(poleTransform);
		vector world[4];
		Math3D.MatrixMultiply4(poleTransform, local, world);
		m_TopVisual.SetWorldTransform(world);
		m_TopVisual.Update();

		if (t >= 1) GetGame().GetCallqueue().Remove(TickFall);
	}

	override void OnDelete(IEntity owner)
	{
		RL_FlopDetectionManager.UnregisterCamera(this);
		GetGame().GetCallqueue().Remove(TickFall);
		GetGame().GetCallqueue().Remove(CatchUp);
		StopSawSound();
		if (m_TopVisual) SCR_EntityHelper.DeleteEntityAndChildren(m_TopVisual);
		if (m_StumpVisual) SCR_EntityHelper.DeleteEntityAndChildren(m_StumpVisual);
		m_TopVisual = null;
		m_StumpVisual = null;
		super.OnDelete(owner);
	}
}
