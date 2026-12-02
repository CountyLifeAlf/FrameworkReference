//! Aerial ladder trucks (RL_AerialTruckComponent): the engine does not start while the truck is set up (legs not
//! stowed, or the aerial not stowed). OnBeforeEngineStart is the controller's own start check ("called every time
//! the controller wants to start the engine"). Every machine can answer it: the leg signal is synced by its hold
//! action and the aerial's pose is replicated. The server also stops an engine that runs anyway
//! (RL_AerialTruckComponent.EnforceLock), so this file is the polite half of the rule, not the enforcing half.
//! A second modded layer of this class; the seatbelt layer (Vehicle/Seatbelt/RL_CarControllerComponent.c) does not
//! override OnBeforeEngineStart.
//! Run on a dedicated server with one and two clients (test sph100, 2026-11-15): start refused with the legs set.
modded class SCR_CarControllerComponent
{
	protected RL_AerialTruckComponent m_RL_AerialTruck;	// on this controller's own entity
	protected bool m_bRL_AerialTruckResolved;
	protected int m_iRL_AerialNoticeTick;

	//------------------------------------------------------------------------------------------------
	override bool OnBeforeEngineStart()
	{
		if (!m_bRL_AerialTruckResolved)
		{
			m_bRL_AerialTruckResolved = true;
			IEntity owner = GetOwner();
			if (owner)
				m_RL_AerialTruck = RL_AerialTruckComponent.Cast(owner.FindComponent(RL_AerialTruckComponent));
		}

		if (m_RL_AerialTruck && m_RL_AerialTruck.IsDriveLocked())
		{
			RL_NotifyAerialLock();
			return false;
		}

		return super.OnBeforeEngineStart();
	}

	//------------------------------------------------------------------------------------------------
	//! Tell the local driver why, at most once per 4 s (the start check can repeat while the key is held).
	protected void RL_NotifyAerialLock()
	{
		PilotCompartmentSlot pilot = GetPilotCompartmentSlot();
		if (!pilot)
			return;

		IEntity driver = pilot.GetOccupant();
		if (!driver || driver != SCR_PlayerController.GetLocalControlledEntity())
			return;

		int now = System.GetTickCount();
		if (now - m_iRL_AerialNoticeTick < 4000)
			return;

		m_iRL_AerialNoticeTick = now;
		RL_Utils.Notify("Stow the ladder and raise the legs before driving.", "Aerial ladder", 5, RL_NotificationType.WARNING);
	}
}
