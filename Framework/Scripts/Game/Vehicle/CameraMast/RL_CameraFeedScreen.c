//! Narcos: a turret camera feed that anyone nearby can watch (the Cascadia Command Center's back TV).
//! FEN's screens switch on only for the seated operator. A screen with m_bRL_ViewerGate finds the turret camera on its
//! own vehicle and shows the feed only while someone sits in the turret's camera seat and this machine's camera is
//! within m_fRL_ViewRange of the screen, in front of it, inside the coach and turned toward it, at no more than
//! m_iRL_MaxFps frames per second. Otherwise its PIP camera does not exist and the screen entity is hidden, so the TV
//! model underneath shows its normal picture. The gate is checked every RL_GATE_MS on each client that has the vehicle
//! streamed in, never on a dedicated server. It is all local: nothing is replicated for it. Screens without the gate
//! keep FEN's behaviour.
modded class FEN_ScreenComponent
{
	[Attribute("0", UIWidgets.CheckBox, "Show the feed to whoever is near this screen and facing it; the screen finds the turret camera on its vehicle. Off: FEN's behaviour (seated operator only)", category: "Narcos")]
	protected bool m_bRL_ViewerGate;

	[Attribute("5", UIWidgets.EditBox, "Viewer gate: largest distance from the camera to the screen, in metres", category: "Narcos")]
	protected float m_fRL_ViewRange;

	[Attribute("0.3", UIWidgets.EditBox, "Viewer gate: smallest dot product of the camera's forward and the direction to the screen (0.3 is about 72 degrees off centre)", category: "Narcos")]
	protected float m_fRL_ViewDot;

	[Attribute("2.2", UIWidgets.EditBox, "Viewer gate: largest sideways distance of the camera from the vehicle's centre line, in metres (the coach with its slide-outs), so people standing outside along the side don't render it. 0 = no limit", category: "Narcos")]
	protected float m_fRL_HalfWidth;

	[Attribute("-1", UIWidgets.EditBox, "PIP camera index for this screen; -1 uses the turret camera's. Two screens of one turret that can be on together need different indices", category: "Narcos")]
	protected int m_iRL_CameraIndex;

	[Attribute("1", UIWidgets.EditBox, "Resolution scale of the feed render (1 = the layout's full 1216 x 1024)", params: "0.25 1 0.05", category: "Narcos")]
	protected float m_fRL_ResolutionScale;

	[Attribute("1", UIWidgets.CheckBox, "Viewer gate: only while someone sits in the turret's camera seat. Nobody operating = no feed render anywhere", category: "Narcos")]
	protected bool m_bRL_OperatedOnly;

	[Attribute("30", UIWidgets.EditBox, "Viewer gate: most feed frames rendered per second (the engine's render-target limit); 0 = no limit", category: "Narcos")]
	protected int m_iRL_MaxFps;

	protected static const int RL_GATE_MS = 250;
	protected bool m_bRL_FeedOn;
	protected BaseCompartmentSlot m_RL_OperatorSlot;	// the turret's camera seat, found once (weak: the turret owns it)

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!m_bRL_ViewerGate || !owner || !GetGame().InPlayMode() || RL_Utils.IsDedicatedServer())
			return;

		owner.ClearFlags(EntityFlags.VISIBLE, false);
		GetGame().GetCallqueue().CallLater(RL_GateTick, RL_GATE_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_bRL_ViewerGate)
		{
			if (GetGame())
				GetGame().GetCallqueue().Remove(RL_GateTick);

			if (m_bRL_FeedOn)
			{
				m_bRL_FeedOn = false;
				RL_CameraFeedScreenDiag.s_iOn--;
				DisableScreen();
			}
		}

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void InitCamera(FEN_TurretCamera turretCamera, IEntity owner)
	{
		super.InitCamera(turretCamera, owner);
		if (m_iRL_CameraIndex >= 0)
			m_iCameraIndex = m_iRL_CameraIndex;
	}

	//------------------------------------------------------------------------------------------------
	override protected void CreateCamera()
	{
		super.CreateCamera();

		float scale = m_fRL_ResolutionScale;
		if (m_bRL_ViewerGate && RL_CameraFeedScreenDiag.s_fScale > 0)
			scale = RL_CameraFeedScreenDiag.s_fScale;

		if (m_wRenderTarget && scale > 0 && scale < 1)
			m_wRenderTarget.SetResolutionScale(scale, scale);

		if (m_bRL_ViewerGate && m_wRenderTarget && m_iRL_MaxFps > 0)
			m_wRenderTarget.SetMaxFPS(m_iRL_MaxFps);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_GateTick()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
		{
			GetGame().GetCallqueue().Remove(RL_GateTick);
			return;
		}

		bool want = RL_ViewerWantsFeed(owner);
		if (RL_CameraFeedScreenDiag.s_iForce >= 0)
			want = RL_CameraFeedScreenDiag.s_iForce == 1;

		if (want == m_bRL_FeedOn)
		{
			// something else can show the entity again after OnPostInit (one test client saw it shown with the feed off,
			// 2026-11-08): keep it hidden while the feed is off
			if (!m_bRL_FeedOn && (owner.GetFlags() & EntityFlags.VISIBLE))
				owner.ClearFlags(EntityFlags.VISIBLE, false);

			return;
		}

		if (want)
			RL_FeedOn(owner);
		else
			RL_FeedOff(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Someone operates the camera, and this machine's camera is close to the screen, in front of it, inside the coach
	//! and turned toward it. The operator check is first: it is the cheapest and the usual answer.
	protected bool RL_ViewerWantsFeed(notnull IEntity owner)
	{
		if (m_bRL_OperatedOnly && !RL_IsOperated(owner))
			return false;

		CameraManager manager = GetGame().GetCameraManager();
		if (!manager)
			return false;

		CameraBase camera = manager.CurrentCamera();
		if (!camera)
			return false;

		vector cameraMat[4];
		camera.GetWorldCameraTransform(cameraMat);
		vector screenMat[4];
		owner.GetWorldTransform(screenMat);

		vector toCamera = cameraMat[3] - screenMat[3];
		if (toCamera.LengthSq() > m_fRL_ViewRange * m_fRL_ViewRange)
			return false;

		// the screen faces its local +Z
		if (vector.Dot(toCamera, screenMat[2]) <= 0)
			return false;

		IEntity root = owner.GetRootParent();
		if (m_fRL_HalfWidth > 0 && root && root != owner)
		{
			vector local = root.CoordToLocal(cameraMat[3]);
			if (Math.AbsFloat(local[0]) > m_fRL_HalfWidth)
				return false;
		}

		vector toScreen = screenMat[3] - cameraMat[3];
		toScreen.Normalize();
		return vector.Dot(cameraMat[2], toScreen) >= m_fRL_ViewDot;
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_FeedOn(notnull IEntity owner)
	{
		FEN_TurretCamera turretCamera = RL_FindTurretCamera(owner);
		if (!turretCamera)
			return;	// the turret has not streamed in yet: the next tick tries again

		InitCamera(turretCamera, owner);
		EnableScreen();
		if (!m_PIPCamera || m_PIPCamera.IsDeleted())
		{
			DisableScreen();
			return;
		}

		owner.SetFlags(EntityFlags.VISIBLE, false);
		m_bRL_FeedOn = true;
		RL_CameraFeedScreenDiag.s_iOn++;
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_FeedOff(notnull IEntity owner)
	{
		DisableScreen();
		owner.ClearFlags(EntityFlags.VISIBLE, false);
		if (m_bRL_FeedOn)
			RL_CameraFeedScreenDiag.s_iOn--;

		m_bRL_FeedOn = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Someone sits in the camera seat of the turret this screen shows (seat occupancy is replicated to every client).
	protected bool RL_IsOperated(notnull IEntity owner)
	{
		if (!m_RL_OperatorSlot)
		{
			FEN_TurretCamera turretCamera = RL_FindTurretCamera(owner);
			if (!turretCamera)
				return false;

			BaseCompartmentManagerComponent compartments = BaseCompartmentManagerComponent.Cast(turretCamera.GetOwner().FindComponent(BaseCompartmentManagerComponent));
			if (!compartments)
				return false;

			array<BaseCompartmentSlot> seats = {};
			compartments.GetCompartments(seats);
			foreach (BaseCompartmentSlot seat : seats)
			{
				if (TurretCompartmentSlot.Cast(seat))
				{
					m_RL_OperatorSlot = seat;
					break;
				}
			}

			if (!m_RL_OperatorSlot)
				return false;
		}

		return m_RL_OperatorSlot.GetOccupant() != null;
	}

	//------------------------------------------------------------------------------------------------
	//! The first turret camera slotted on the screen's vehicle (the Command Center has one: the camera mast).
	protected FEN_TurretCamera RL_FindTurretCamera(notnull IEntity owner)
	{
		IEntity root = owner.GetRootParent();
		if (!root || root == owner)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(root.FindComponent(SlotManagerComponent));
		if (!slots)
			return null;

		array<EntitySlotInfo> infos = {};
		slots.GetSlotInfos(infos);
		foreach (EntitySlotInfo info : infos)
		{
			IEntity attached = info.GetAttachedEntity();
			if (!attached)
				continue;

			FEN_TurretCamera turretCamera = FEN_TurretCamera.Cast(attached.FindComponent(FEN_TurretCamera));
			if (turretCamera)
				return turretCamera;
		}

		return null;
	}
}

//! Diagnostics for viewer-gated feed screens on this machine. Nothing in the game sets these; the local camera mast
//! test harness uses them to measure the feed's frame cost.
class RL_CameraFeedScreenDiag
{
	static int s_iForce = -1;	// -1: the viewer gate decides; 0: always off; 1: always on
	static float s_fScale = -1;	// > 0: resolution scale used at the next turn-on, in place of the screen's own
	static int s_iOn;		// gated screens showing a feed on this machine
}
