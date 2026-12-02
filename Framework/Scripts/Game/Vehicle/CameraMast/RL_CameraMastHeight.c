//! Narcos: the turret camera height (the Cascadia camera mast) is owned by the server.
//! FEN's handler set the height signal on the operator's client only, so nobody else saw the camera move.
//! Now the operator's client polls the height axis (FEN_TurretCamHeight, Q/E) and sends the hold direction
//! through its own character (SCR_ChimeraCharacter.RL_RequestTurretHeight); the server steps m_fRL_Height at
//! m_fRL_HeightSpeed and replicates it, and every machine writes it into its own local signal.
//! Not an MP signal: AddOrFindMPSignal on this turret read back 0 on the server and no client's mast moved
//! (2026-11-08, Blake's session); the RplProp + local signal pair moved the mast on both clients.
modded class FEN_AdjustableTurretComponent
{
	[Attribute("0.6", UIWidgets.EditBox, "Height travel speed in signal units (metres on a mast) per second", category: "Narcos")]
	protected float m_fRL_HeightSpeed;

	protected static const int RL_POLL_MS = 100;
	protected static const int RL_KEEPALIVE_MS = 400;
	protected static const int RL_STEP_MS = 50;
	protected static const int RL_HOLD_TIMEOUT_MS = 1200;

	// operator client
	protected int m_iRL_SentDirection;
	protected int m_iRL_SentTick;

	//! Mast height (signal units, metres on the mast). The server owns it; every machine writes it into its own
	//! local copy of the animation signal (FEN's original set the signal locally too).
	[RplProp(onRplName: "RL_OnHeightReplicated")]
	protected float m_fRL_Height;

	// server
	protected int m_iRL_Direction;
	protected int m_iRL_RequestTick;
	protected int m_iRL_StepTick;

	//------------------------------------------------------------------------------------------------
	//! Replaces FEN's EOnInit registration (no super: it only set the INIT mask for it). OnPostInit runs once
	//! every component of the turret exists.
	override void OnPostInit(IEntity owner)
	{
		if (!owner)
			return;

		m_EventHandlerManager = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
		m_SignalManager = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		m_iSignalId = -1;
		if (Replication.IsServer())
			m_fRL_Height = m_iSignalMin;

		RL_ApplyHeight();

		if (m_EventHandlerManager)
		{
			m_EventHandlerManager.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
			m_EventHandlerManager.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(RL_StepHeight);
		queue.Remove(RL_PollHeightInput);
		if (GetGame().GetInputManager())
			GetGame().GetInputManager().RemoveActionListener(RL_SpotlightAction(), EActionTrigger.DOWN, RL_OnSpotlightKey);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Writes m_fRL_Height into this machine's local animation signal.
	protected void RL_ApplyHeight()
	{
		if (!m_SignalManager)
			return;

		if (m_iSignalId < 0)
			m_iSignalId = m_SignalManager.AddOrFindSignal(m_sSignalName, m_iSignalMin);

		if (m_iSignalId >= 0)
			m_SignalManager.SetSignalValue(m_iSignalId, m_fRL_Height);
	}

	//------------------------------------------------------------------------------------------------
	//! Clients: the server's height arrived.
	protected void RL_OnHeightReplicated()
	{
		RL_ApplyHeight();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!occupant || !mgr || SCR_PlayerController.GetLocalControlledEntity() != occupant)
			return;

		Fennek_Turretcompartmentslotcamera slot = Fennek_Turretcompartmentslotcamera.Cast(mgr.FindCompartment(slotID, managerId));
		if (!slot || slot.GetOwner() != GetOwner())
			return;

		m_iRL_SentDirection = 0;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(RL_PollHeightInput);
		queue.CallLater(RL_PollHeightInput, RL_POLL_MS, true);

		// the spotlight: the vehicle lights key (L), added to the turret input contexts in chimeraInputCommon.conf.
		// A look-at prompt can't work here: in the turret seat the mouse aims the mast, not the operator's head.
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener(RL_SpotlightAction(), EActionTrigger.DOWN, RL_OnSpotlightKey);
		input.AddActionListener(RL_SpotlightAction(), EActionTrigger.DOWN, RL_OnSpotlightKey);
	}

	//------------------------------------------------------------------------------------------------
	//! A method, not a const string: the Game module is at its limit for constant initializers.
	protected static string RL_SpotlightAction()
	{
		return "VehicleLightsToggle";
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_OnSpotlightKey(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (character && !character.IsDeleted() && RL_IsOperator(character))
			character.RL_RequestTurretSpotlight();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!occupant || SCR_PlayerController.GetLocalControlledEntity() != occupant)
			return;

		RL_StopHeightPolling(SCR_ChimeraCharacter.Cast(occupant));
	}

	//------------------------------------------------------------------------------------------------
	//! FEN set the signal here, on a proxy. The poll below replaces it.
	override protected void OnInputActionValue(float value)
	{
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client, every RL_POLL_MS while seated: send the hold direction when it changes, and a keepalive
	//! while it is held (the server stops the mast when keepalives stop).
	protected void RL_PollHeightInput()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character || character.IsDeleted() || !RL_IsOperator(character))
		{
			RL_StopHeightPolling(character);
			return;
		}

		float value = GetGame().GetInputManager().GetActionValue(m_sInputActionName);
		int direction;
		if (value > 0.2)
			direction = 1;
		else if (value < -0.2)
			direction = -1;

		int now = System.GetTickCount();
		if (direction == m_iRL_SentDirection && (direction == 0 || now - m_iRL_SentTick < RL_KEEPALIVE_MS))
			return;

		m_iRL_SentDirection = direction;
		m_iRL_SentTick = now;
		character.RL_RequestTurretHeight(direction);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_StopHeightPolling(SCR_ChimeraCharacter character)
	{
		GetGame().GetCallqueue().Remove(RL_PollHeightInput);
		GetGame().GetInputManager().RemoveActionListener(RL_SpotlightAction(), EActionTrigger.DOWN, RL_OnSpotlightKey);
		if (m_iRL_SentDirection != 0 && character && !character.IsDeleted())
			character.RL_RequestTurretHeight(0);

		m_iRL_SentDirection = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool RL_IsOperator(notnull SCR_ChimeraCharacter character)
	{
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;

		Fennek_Turretcompartmentslotcamera slot = Fennek_Turretcompartmentslotcamera.Cast(access.GetCompartment());
		return slot && slot.GetOwner() == GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the operator's hold direction (-1 lower, 0 stop, 1 raise). Only the RPC on the operator's own
	//! character calls this, after checking that the character sits in this turret.
	void RL_SetHeightDirection_S(int direction)
	{
		if (!Replication.IsServer())
			return;

		if (!m_SignalManager)
			return;

		int now = System.GetTickCount();
		m_iRL_RequestTick = now;
		if (direction == m_iRL_Direction)
			return;

		m_iRL_Direction = direction;
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(RL_StepHeight);
		if (direction == 0)
			return;

		m_iRL_StepTick = now;
		queue.CallLater(RL_StepHeight, RL_STEP_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_StepHeight()
	{
		int now = System.GetTickCount();
		if (m_iRL_Direction == 0 || !m_SignalManager || now - m_iRL_RequestTick > RL_HOLD_TIMEOUT_MS)
		{
			RL_StopStepping();
			return;
		}

		float step = m_iRL_Direction * m_fRL_HeightSpeed * (now - m_iRL_StepTick) * 0.001;
		m_iRL_StepTick = now;
		m_fRL_Height = Math.Clamp(m_fRL_Height + step, m_iSignalMin, m_iSignalMax);
		RL_ApplyHeight();
		Replication.BumpMe();

		if ((m_iRL_Direction > 0 && m_fRL_Height >= m_iSignalMax) || (m_iRL_Direction < 0 && m_fRL_Height <= m_iSignalMin))
			RL_StopStepping();
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_StopStepping()
	{
		m_iRL_Direction = 0;
		GetGame().GetCallqueue().Remove(RL_StepHeight);
	}
}
