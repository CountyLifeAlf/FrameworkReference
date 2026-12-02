//! Narcos: the aerial ladder of a fire truck (SPH 100). The aerial is a Turret entity slotted on the truck. The
//! engine's turret aim turns the turntable (AimTurnTurret) and tilts the nozzle (AimElevationTurret); this component
//! owns the other two axes, raise and extend, and the gate that lets the turntable turn.
//! Same route as the camera mast (Vehicle/CameraMast/RL_CameraMastHeight.c): the operator's client polls the two hold
//! axes and sends the directions through its own character (SCR_ChimeraCharacter.RL_RequestAerialMove); the server
//! steps m_fRaise and m_fExtend and replicates them; every machine writes them into its own local signals.
//! Local signals, not MP signals: AddOrFindMPSignal on a slotted turret read back 0 on the server and moved no
//! client's mast (2026-11-08).
//! Server rules:
//!  1. Legs before ladder: nothing goes up or out unless the truck's leg phase is at least m_fLegsDownPhase
//!     (RL_AerialTruckComponent on the parent truck). Lowering and retracting are always allowed.
//!  3. Clear the cab before spinning: AerialSlewGate is 1 only while raise >= m_fSlewThreshold, and the ladder does
//!     not come down through that threshold unless the turntable is within m_fSlewCentreDegrees of straight ahead.
//! Rule 2 (no driving while set up) is RL_AerialTruckComponent's. Not persisted: a respawned truck starts stowed.
//! The engine sends the turret's aim to the machines that are there while it moves. A machine that streams the
//! aerial in afterwards keeps 0, 0 until the operator moves again and drew the turntable 90 degrees off (sph100
//! run 22), and it cannot set its own copy of the aim: the engine pulls it back (run 25). So the server also
//! replicates the aim it reads once it stands still (m_fRestAimYaw, m_fRestAimPitch), and a machine whose own
//! copy is somewhere else writes the difference into two local signals the animation adds to the engine's aim
//! (AerialSlewFix, AerialNozzleFix). The difference is dropped the moment the engine delivers a live aim.
//! How fast the turntable turns is the prefab's TurretComponent TurretSpeed (11 degrees per second on the SPH 100,
//! measured in sph100 run 40), not this component's business.
//! Bucket work lights (the aerial's own light manager, ELightType.Head): the server switches them off when the
//! operator leaves the seat, and while seated the operator's vehicle lights key toggles them through
//! SCR_ChimeraCharacter.RL_RequestAerialWorkLights (keyboard only: on a gamepad that button, D-pad up, also
//! belongs to other actions that are live in the seat).
//! Input: the aerial has its own actions (RL_AerialRaise, RL_AerialExtend, RL_AerialReverse) in the turret
//! context. Keyboard: E / Q raise and lower, Space / C extend and retract. Gamepad: one button per axis (A raises,
//! R3 extends) and RB held reverses both, so nothing sits on the D-pad (it carries the phone, lights, flashlight
//! and gadgets). The camera mast keeps FEN_TurretCamHeight to itself.
[ComponentEditorProps(category: "Narcos/Vehicle", description: "Aerial ladder: server-owned raise and extend written into local animation signals, with the leg and slew safety rules")]
class RL_AerialLadderComponentClass : ScriptComponentClass
{
}

class RL_AerialLadderComponent : ScriptComponent
{
	[Attribute("RL_AerialRaise", UIWidgets.EditBox, "Input action for raise (+) and lower (-)", category: "Narcos Input")]
	protected string m_sRaiseAction;

	[Attribute("RL_AerialExtend", UIWidgets.EditBox, "Input action for extend (+) and retract (-)", category: "Narcos Input")]
	protected string m_sExtendAction;

	[Attribute("RL_AerialReverse", UIWidgets.EditBox, "Input action that reverses both axes while held: raise becomes lower, extend becomes retract (the gamepad has one button per axis). Empty = none", category: "Narcos Input")]
	protected string m_sReverseAction;

	[Attribute("AerialRaise", UIWidgets.EditBox, "Local animation signal, 0 flat to 1 fully raised", category: "Narcos Signals")]
	protected string m_sRaiseSignal;

	[Attribute("AerialExtend", UIWidgets.EditBox, "Local animation signal, 0 retracted to 1 fully extended", category: "Narcos Signals")]
	protected string m_sExtendSignal;

	[Attribute("AerialSlewGate", UIWidgets.EditBox, "Local animation signal, 0 or 1: the animation multiplies the turntable yaw by it", category: "Narcos Signals")]
	protected string m_sSlewGateSignal;

	[Attribute("AerialSlewFix", UIWidgets.EditBox, "Local animation signal, degrees: added to the turret yaw on a machine whose copy of the aim is stale", category: "Narcos Signals")]
	protected string m_sSlewFixSignal;

	[Attribute("AerialNozzleFix", UIWidgets.EditBox, "Local animation signal, degrees: added to the turret pitch on a machine whose copy of the aim is stale", category: "Narcos Signals")]
	protected string m_sNozzleFixSignal;

	[Attribute("12", UIWidgets.EditBox, "Seconds for a full raise (0 to 1)", params: "0.5 300", category: "Narcos")]
	protected float m_fRaiseSeconds;

	[Attribute("15", UIWidgets.EditBox, "Seconds for a full extend (0 to 1)", params: "0.5 300", category: "Narcos")]
	protected float m_fExtendSeconds;

	[Attribute("0.15", UIWidgets.EditBox, "Raise at or above which the turntable may turn (AerialSlewGate = 1)", params: "0 1", category: "Narcos Safety")]
	protected float m_fSlewThreshold;

	[Attribute("3", UIWidgets.EditBox, "Degrees from straight ahead within which the ladder may come down below the slew threshold", params: "0 45", category: "Narcos Safety")]
	protected float m_fSlewCentreDegrees;

	[Attribute("1", UIWidgets.CheckBox, "Refuse to raise or extend unless the parent truck's legs are down (RL_AerialTruckComponent). Off only for a test prefab without a truck", category: "Narcos Safety")]
	protected bool m_bRequireLegs;

	protected static const int POLL_MS = 100;
	protected static const int KEEPALIVE_MS = 400;
	protected static const int STEP_MS = 50;
	protected static const int HOLD_TIMEOUT_MS = 1200;
	protected static const int NOTICE_MS = 4000;
	protected static const float STOWED_EPSILON = 0.001;
	protected static const float SLEW_HOLD_MARGIN = 0.002;
	protected static const float AIM_STILL_DEGREES = 0.05;
	protected static const float AIM_APPLY_DEGREES = 1;

	//! 0 flat to 1 fully raised. The server owns it; every machine writes it into its own local signal.
	[RplProp(onRplName: "OnMoveReplicated")]
	protected float m_fRaise;

	//! 0 retracted to 1 fully extended. Same ownership.
	[RplProp(onRplName: "OnMoveReplicated")]
	protected float m_fExtend;

	//! The turret's yaw and pitch (degrees) as the server last read them standing still.
	[RplProp(onRplName: "OnRestAimReplicated")]
	protected float m_fRestAimYaw;

	[RplProp(onRplName: "OnRestAimReplicated")]
	protected float m_fRestAimPitch;

	protected SignalsManagerComponent m_Signals;
	protected TurretComponent m_Turret;
	protected int m_iRaiseSignal = -1;
	protected int m_iExtendSignal = -1;
	protected int m_iSlewGateSignal = -1;
	protected int m_iSlewFixSignal = -1;
	protected int m_iNozzleFixSignal = -1;

	// a machine whose own copy of the turret aim is stale (not the server, not the operator's)
	protected float m_fSlewFix;			// degrees added to the engine's yaw on this machine
	protected float m_fNozzleFix;		// degrees added to the engine's pitch on this machine
	protected float m_fFixAimYaw;		// this machine's own aim when the difference was taken
	protected float m_fFixAimPitch;
	protected bool m_bFixWatch;

	// operator client
	protected bool m_bPolling;
	protected bool m_bPinning;
	protected int m_iSentRaise;
	protected int m_iSentExtend;
	protected int m_iSentTick;

	// server
	protected int m_iRaiseDirection;
	protected int m_iExtendDirection;
	protected int m_iRequestTick;
	protected int m_iStepTick;
	protected int m_iNoticeTick;
	protected float m_fAimTickYaw;		// server: the aim at the previous poll
	protected float m_fAimTickPitch;
	protected RL_AerialTruckComponent m_Truck;	// on the parent truck; re-checked on every use

	//------------------------------------------------------------------------------------------------
	//! 0 flat to 1 fully raised. Valid on every machine.
	float GetRaise()
	{
		return m_fRaise;
	}

	//------------------------------------------------------------------------------------------------
	//! 0 retracted to 1 fully extended. Valid on every machine.
	float GetExtend()
	{
		return m_fExtend;
	}

	//------------------------------------------------------------------------------------------------
	//! Flat and fully retracted. Valid on every machine (the truck's drive lock and leg prompts read it).
	bool IsStowed()
	{
		return m_fRaise <= STOWED_EPSILON && m_fExtend <= STOWED_EPSILON;
	}

	//------------------------------------------------------------------------------------------------
	//! True while the ladder is high enough for the turntable to turn.
	bool IsSlewGateOpen()
	{
		return m_fRaise >= m_fSlewThreshold;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!owner || !GetGame().InPlayMode())
			return;

		m_Signals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		m_Turret = TurretComponent.Cast(owner.FindComponent(TurretComponent));
		ApplySignals();

		EventHandlerManagerComponent events = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
		if (events)
		{
			events.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
			events.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}

		// a streamed-in or late-joined aerial may already be raised: write the replicated pose once it has settled
		GetGame().GetCallqueue().CallLater(LateInit, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(LateInit);
		queue.Remove(StepMove);
		queue.Remove(PollInput);
		queue.Remove(PinSlew);
		queue.Remove(WatchAimFix);

		if (m_bPolling)
		{
			InputManager lightInput = GetGame().GetInputManager();
			if (lightInput)
				lightInput.RemoveActionListener(WorkLightAction(), EActionTrigger.DOWN, OnWorkLightKey);
		}

		if (owner)
		{
			EventHandlerManagerComponent events = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
			if (events)
			{
				events.RemoveScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
				events.RemoveScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
			}
		}

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void LateInit()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;

		ApplySignals();
		ApplyRestAim();
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine: write the pose into this machine's local animation signals.
	protected void ApplySignals()
	{
		if (!m_Signals)
			return;

		if (m_iRaiseSignal < 0)
			m_iRaiseSignal = m_Signals.AddOrFindSignal(m_sRaiseSignal, 0);

		if (m_iExtendSignal < 0)
			m_iExtendSignal = m_Signals.AddOrFindSignal(m_sExtendSignal, 0);

		if (m_iSlewGateSignal < 0)
			m_iSlewGateSignal = m_Signals.AddOrFindSignal(m_sSlewGateSignal, 0);

		if (m_iRaiseSignal >= 0)
			m_Signals.SetSignalValue(m_iRaiseSignal, m_fRaise);

		if (m_iExtendSignal >= 0)
			m_Signals.SetSignalValue(m_iExtendSignal, m_fExtend);

		float gate;
		if (IsSlewGateOpen())
			gate = 1;

		if (m_iSlewGateSignal >= 0)
			m_Signals.SetSignalValue(m_iSlewGateSignal, gate);

		if (m_iSlewFixSignal < 0)
			m_iSlewFixSignal = m_Signals.AddOrFindSignal(m_sSlewFixSignal, 0);

		if (m_iNozzleFixSignal < 0)
			m_iNozzleFixSignal = m_Signals.AddOrFindSignal(m_sNozzleFixSignal, 0);

		if (m_iSlewFixSignal >= 0)
			m_Signals.SetSignalValue(m_iSlewFixSignal, m_fSlewFix);

		if (m_iNozzleFixSignal >= 0)
			m_Signals.SetSignalValue(m_iNozzleFixSignal, m_fNozzleFix);

		UpdateSlewPin();
	}

	//------------------------------------------------------------------------------------------------
	//! Clients: the server's pose arrived.
	protected void OnMoveReplicated()
	{
		ApplySignals();
	}

	// ---- Operator client: input ------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! The operator is whoever sits in this entity's own turret compartment; no compartment class is required.
	protected bool IsOperatorSlot(BaseCompartmentSlot slot)
	{
		return slot && slot.GetOwner() == GetOwner() && slot.GetType() == ECompartmentType.TURRET;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsOperator(notnull SCR_ChimeraCharacter character)
	{
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;

		return IsOperatorSlot(access.GetCompartment());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!occupant || !mgr || SCR_PlayerController.GetLocalControlledEntity() != occupant)
			return;

		if (!IsOperatorSlot(mgr.FindCompartment(slotID, managerId)))
			return;

		m_iSentRaise = 0;
		m_iSentExtend = 0;
		m_bPolling = true;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(PollInput);
		queue.CallLater(PollInput, POLL_MS, true);

		// the bucket work lights: the vehicle lights key (L), as on the camera mast. In the bucket seat the mouse
		// aims the turntable, so a look-at prompt is hard to reach
		InputManager input = GetGame().GetInputManager();
		if (input)
		{
			input.RemoveActionListener(WorkLightAction(), EActionTrigger.DOWN, OnWorkLightKey);
			input.AddActionListener(WorkLightAction(), EActionTrigger.DOWN, OnWorkLightKey);
		}

		// this machine drew the turret with a correction: its own aim is stale. The operator's machine owns the aim,
		// so start it at the server's resting aim instead of where the stale copy stood (not tested in game)
		if ((m_fSlewFix != 0 || m_fNozzleFix != 0) && m_Turret)
		{
			vector restAim = Vector(m_fRestAimYaw * Math.DEG2RAD, m_fRestAimPitch * Math.DEG2RAD, 0);
			m_Turret.SetAimingRotationWanted(restAim);
			m_Turret.SetAimingRotation(restAim);
		}

		SetAimFix(0, 0);
		UpdateSlewPin();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!occupant)
			return;

		// server: an empty seat stops the ladder at once instead of on the hold timeout, and the bucket work lights
		// go out with the operator (they can be switched on again from the turntable console or the bucket)
		if (Replication.IsServer() && mgr && IsOperatorSlot(mgr.FindCompartment(slotID, managerId)))
		{
			SetMoveDirection_S(0, 0);
			SwitchWorkLightsOff_S();
		}

		if (m_bPolling && SCR_PlayerController.GetLocalControlledEntity() == occupant)
			StopPolling(SCR_ChimeraCharacter.Cast(occupant));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the aerial's own light manager carries the bucket work lights (ELightType.Head on this entity).
	protected void SwitchWorkLightsOff_S()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;

		BaseLightManagerComponent lights = BaseLightManagerComponent.Cast(owner.FindComponent(BaseLightManagerComponent));
		if (lights && lights.GetLightsState(ELightType.Head))
			lights.SetLightsState(ELightType.Head, false);
	}

	//------------------------------------------------------------------------------------------------
	//! A method, not a const string (the camera mast does the same: the module is near its limit for constant
	//! initializers).
	protected static string WorkLightAction()
	{
		return "VehicleLightsToggle";
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client: the vehicle lights key. On a gamepad the same button (D-pad up) also belongs to other
	//! live actions, so there it is ignored and the lights stay on the look-at prompt at the console.
	protected void OnWorkLightKey(float value, EActionTrigger trigger)
	{
		InputManager input = GetGame().GetInputManager();
		if (!input || !input.IsUsingMouseAndKeyboard())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (character && !character.IsDeleted() && IsOperator(character))
			character.RL_RequestAerialWorkLights();
	}

	//------------------------------------------------------------------------------------------------
	protected int ToDirection(float value)
	{
		if (value > 0.2)
			return 1;

		if (value < -0.2)
			return -1;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client, every POLL_MS while seated: send the hold directions when either changes, and a keepalive
	//! while one is held (the server stops the ladder when keepalives stop).
	protected void PollInput()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character || character.IsDeleted() || !IsOperator(character))
		{
			StopPolling(character);
			return;
		}

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		int raise = ToDirection(input.GetActionValue(m_sRaiseAction));
		int extend = ToDirection(input.GetActionValue(m_sExtendAction));

		// gamepad: one button per axis; with the reverse button held the same buttons lower and retract
		if (!m_sReverseAction.IsEmpty() && input.GetActionValue(m_sReverseAction) > 0.5)
		{
			raise = -raise;
			extend = -extend;
		}

		int now = System.GetTickCount();
		bool changed = raise != m_iSentRaise || extend != m_iSentExtend;
		bool idle = raise == 0 && extend == 0;
		if (!changed && (idle || now - m_iSentTick < KEEPALIVE_MS))
			return;

		m_iSentRaise = raise;
		m_iSentExtend = extend;
		m_iSentTick = now;
		character.RL_RequestAerialMove(raise, extend);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopPolling(SCR_ChimeraCharacter character)
	{
		m_bPolling = false;
		GetGame().GetCallqueue().Remove(PollInput);
		InputManager input = GetGame().GetInputManager();
		if (input)
			input.RemoveActionListener(WorkLightAction(), EActionTrigger.DOWN, OnWorkLightKey);

		UpdateSlewPin();

		if ((m_iSentRaise != 0 || m_iSentExtend != 0) && character && !character.IsDeleted())
			character.RL_RequestAerialMove(0, 0);

		m_iSentRaise = 0;
		m_iSentExtend = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client: while the gate is closed the animation ignores the turntable yaw, but the engine's aim
	//! still follows the mouse. Hold the aim yaw at zero so the turntable does not jump to a stale aim when the
	//! gate opens. Runs every frame, on the seated operator's machine only, and only while the gate is closed.
	protected void UpdateSlewPin()
	{
		bool pin = m_bPolling && m_Turret != null && !IsSlewGateOpen();
		if (pin == m_bPinning)
			return;

		m_bPinning = pin;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(PinSlew);
		if (pin)
			queue.CallLater(PinSlew, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void PinSlew()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !m_Turret)
		{
			m_bPinning = false;
			GetGame().GetCallqueue().Remove(PinSlew);
			return;
		}

		// GetAimingRotation is in degrees (yaw, pitch, roll); the setters take radians
		vector aim = m_Turret.GetAimingRotation();
		if (Math.AbsFloat(aim[0]) < 0.05)
			return;

		vector wanted = Vector(0, aim[1] * Math.DEG2RAD, aim[2] * Math.DEG2RAD);
		m_Turret.SetAimingRotationWanted(wanted);
		m_Turret.SetAimingRotation(wanted);
	}

	// ---- Turret aim for machines that were not there while it moved ---------------------------------

	//------------------------------------------------------------------------------------------------
	//! Server, from the truck's own tick (RL_AerialTruckComponent.ServerTick, every 500 ms): replicate the turret's
	//! aim once it has stood still for a tick. Two reads and a few compares; nothing is sent while it moves or
	//! while it rests where it was last sent.
	void SampleRestAim_S()
	{
		if (!Replication.IsServer() || !m_Turret)
			return;

		vector aim = m_Turret.GetAimingRotation();
		bool still = Math.AbsFloat(Math.MapAngle(aim[0] - m_fAimTickYaw)) < AIM_STILL_DEGREES && Math.AbsFloat(aim[1] - m_fAimTickPitch) < AIM_STILL_DEGREES;
		m_fAimTickYaw = aim[0];
		m_fAimTickPitch = aim[1];
		if (!still)
			return;

		if (Math.AbsFloat(Math.MapAngle(aim[0] - m_fRestAimYaw)) < AIM_STILL_DEGREES && Math.AbsFloat(aim[1] - m_fRestAimPitch) < AIM_STILL_DEGREES)
			return;

		m_fRestAimYaw = aim[0];
		m_fRestAimPitch = aim[1];
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The turret's yaw and pitch (degrees) as the server last read them standing still. Valid on every machine.
	vector GetRestAim()
	{
		return Vector(m_fRestAimYaw, m_fRestAimPitch, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Clients: the server's resting aim arrived.
	protected void OnRestAimReplicated()
	{
		ApplyRestAim();
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine but the server and the operator's: when this machine's own copy of the turret aim is not
	//! where the server last saw the turret rest, draw the turret with the difference added. A machine that was
	//! there while the turret moved already has the aim and gets no difference.
	protected void ApplyRestAim()
	{
		if (Replication.IsServer() || m_bPolling || !m_Turret)
			return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;

		vector aim = m_Turret.GetAimingRotation();
		float yawOff = Math.MapAngle(m_fRestAimYaw - aim[0]);
		float pitchOff = m_fRestAimPitch - aim[1];
		if (Math.AbsFloat(yawOff) < AIM_APPLY_DEGREES && Math.AbsFloat(pitchOff) < AIM_APPLY_DEGREES)
		{
			SetAimFix(0, 0);
			return;
		}

		m_fFixAimYaw = aim[0];
		m_fFixAimPitch = aim[1];
		SetAimFix(yawOff, pitchOff);
	}

	//------------------------------------------------------------------------------------------------
	//! This machine's correction, written into its two local signals. While there is one, the machine watches its
	//! own copy of the aim every frame; no other machine runs that.
	protected void SetAimFix(float yawDegrees, float pitchDegrees)
	{
		m_fSlewFix = yawDegrees;
		m_fNozzleFix = pitchDegrees;
		if (m_Signals)
		{
			if (m_iSlewFixSignal >= 0)
				m_Signals.SetSignalValue(m_iSlewFixSignal, m_fSlewFix);

			if (m_iNozzleFixSignal >= 0)
				m_Signals.SetSignalValue(m_iNozzleFixSignal, m_fNozzleFix);
		}

		bool watch = yawDegrees != 0 || pitchDegrees != 0;
		if (watch == m_bFixWatch)
			return;

		m_bFixWatch = watch;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(WatchAimFix);
		if (watch)
			queue.CallLater(WatchAimFix, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	//! A machine with a correction, every frame: the moment its own copy of the aim moves, the engine has
	//! delivered a live aim and the correction would be added twice.
	protected void WatchAimFix()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !m_Turret)
		{
			m_bFixWatch = false;
			GetGame().GetCallqueue().Remove(WatchAimFix);
			return;
		}

		vector aim = m_Turret.GetAimingRotation();
		if (Math.AbsFloat(Math.MapAngle(aim[0] - m_fFixAimYaw)) < AIM_STILL_DEGREES && Math.AbsFloat(aim[1] - m_fFixAimPitch) < AIM_STILL_DEGREES)
			return;

		SetAimFix(0, 0);
	}

	// ---- Server: movement and rules ----------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Server: the operator's hold directions (each -1, 0 or 1). Only the RPC on the operator's own character calls
	//! this, after checking that the character sits in this aerial's turret seat, and the seat-left handler with 0, 0.
	void SetMoveDirection_S(int raiseDirection, int extendDirection)
	{
		if (!Replication.IsServer())
			return;

		int now = System.GetTickCount();
		m_iRequestTick = now;
		if (raiseDirection == m_iRaiseDirection && extendDirection == m_iExtendDirection)
			return;

		m_iRaiseDirection = raiseDirection;
		m_iExtendDirection = extendDirection;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(StepMove);
		if (raiseDirection == 0 && extendDirection == 0)
			return;

		m_iStepTick = now;
		queue.CallLater(StepMove, STEP_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Server, every STEP_MS while a direction is held.
	protected void StepMove()
	{
		IEntity owner = GetOwner();
		int now = System.GetTickCount();
		bool idle = m_iRaiseDirection == 0 && m_iExtendDirection == 0;
		if (!owner || owner.IsDeleted() || idle || now - m_iRequestTick > HOLD_TIMEOUT_MS)
		{
			StopStepping();
			return;
		}

		float seconds = (now - m_iStepTick) * 0.001;
		m_iStepTick = now;

		float raise = m_fRaise;
		float extend = m_fExtend;
		string refusal;

		// rule 1: read the legs only when something is asked to go up or out
		bool legsDown = true;
		if (m_iRaiseDirection > 0 || m_iExtendDirection > 0)
			legsDown = AreLegsDown();

		if (m_iRaiseDirection > 0 && !legsDown)
			refusal = "Put the legs down before raising the ladder.";
		else if (m_iRaiseDirection != 0)
			raise = Math.Clamp(m_fRaise + m_iRaiseDirection * seconds / Math.Max(m_fRaiseSeconds, 0.5), 0, 1);

		// rule 3: the gate never closes while the turntable is turned. The ladder rests a hair above the threshold
		// so that every machine computes the same open gate from the replicated value.
		float slewHold = m_fSlewThreshold + SLEW_HOLD_MARGIN;
		if (m_iRaiseDirection < 0 && m_fRaise >= m_fSlewThreshold && raise < slewHold && !IsSlewCentred())
		{
			raise = Math.Min(m_fRaise, slewHold);
			refusal = "Turn the ladder straight ahead before lowering it.";
		}

		if (m_iExtendDirection > 0 && !legsDown)
			refusal = "Put the legs down before extending the ladder.";
		else if (m_iExtendDirection != 0)
			extend = Math.Clamp(m_fExtend + m_iExtendDirection * seconds / Math.Max(m_fExtendSeconds, 0.5), 0, 1);

		if (!refusal.IsEmpty())
			NotifyOperator(refusal);

		if (raise == m_fRaise && extend == m_fExtend)
			return;

		m_fRaise = raise;
		m_fExtend = extend;
		ApplySignals();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void StopStepping()
	{
		m_iRaiseDirection = 0;
		m_iExtendDirection = 0;
		GetGame().GetCallqueue().Remove(StepMove);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the turntable's yaw from the engine's turret aim, in degrees from straight ahead.
	protected bool IsSlewCentred()
	{
		if (!m_Turret)
			return true;

		float yaw = Math.MapAngle(m_Turret.GetAimingRotation()[0]);
		return Math.AbsFloat(yaw) <= m_fSlewCentreDegrees;
	}

	//------------------------------------------------------------------------------------------------
	//! Server. A missing truck component counts as legs up: fail safe.
	protected bool AreLegsDown()
	{
		if (!m_bRequireLegs)
			return true;

		RL_AerialTruckComponent truck = GetTruck();
		return truck && truck.AreLegsDown();
	}

	//------------------------------------------------------------------------------------------------
	//! The truck component on a parent of this entity (the slot's parent; a nested slot is one step more).
	protected RL_AerialTruckComponent GetTruck()
	{
		if (m_Truck)
		{
			IEntity truckEntity = m_Truck.GetOwner();
			if (truckEntity && !truckEntity.IsDeleted())
				return m_Truck;

			m_Truck = null;
		}

		IEntity owner = GetOwner();
		if (!owner)
			return null;

		IEntity parent = owner.GetParent();
		while (parent)
		{
			if (!parent.IsDeleted())
			{
				m_Truck = RL_AerialTruckComponent.Cast(parent.FindComponent(RL_AerialTruckComponent));
				if (m_Truck)
					return m_Truck;
			}

			parent = parent.GetParent();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: tell the seated operator why the ladder stopped, at most once per NOTICE_MS. The occupant is read
	//! from the seat at this moment and never kept.
	protected void NotifyOperator(string text)
	{
		int now = System.GetTickCount();
		if (now - m_iNoticeTick < NOTICE_MS)
			return;

		m_iNoticeTick = now;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(owner.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return;

		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!IsOperatorSlot(slot))
				continue;

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(slot.GetOccupant());
			if (character && !character.IsDeleted())
				character.Notify(text, "Aerial ladder", 4, RL_NotificationType.WARNING);

			return;
		}
	}
}
