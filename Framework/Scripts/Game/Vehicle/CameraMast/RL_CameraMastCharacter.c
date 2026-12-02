//! Camera mast height requests (FEN_AdjustableTurretComponent; the Cascadia Command Center camera mast).
modded class SCR_ChimeraCharacter
{
	protected int m_iRL_TurretHeightRequestTick;	// server: last accepted request (rate guard)
	protected int m_iRL_TurretSpotlightTick;	// server: last accepted spotlight toggle (rate guard)

	//------------------------------------------------------------------------------------------------
	//! Operator client (the lights key while in a camera turret seat): toggle that turret's spotlight.
	void RL_RequestTurretSpotlight()
	{
		Rpc(RpcAsk_RL_TurretSpotlight);
	}

	//------------------------------------------------------------------------------------------------
	//! Like the height request, the server takes the turret from the caller's own seat: only the operator toggles
	//! the light they are operating, and a refusal is quiet (a seat change can race a request in flight).
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RL_TurretSpotlight()
	{
		if (IsDeleted())
			return;

		int now = System.GetTickCount();
		if (now - m_iRL_TurretSpotlightTick < 300)
			return;

		m_iRL_TurretSpotlightTick = now;

		CompartmentAccessComponent access = GetCompartmentAccessComponent();
		if (!access)
			return;

		Fennek_Turretcompartmentslotcamera slot = Fennek_Turretcompartmentslotcamera.Cast(access.GetCompartment());
		if (!slot || slot.GetOccupant() != this)
			return;

		IEntity turret = slot.GetOwner();
		if (!turret || turret.IsDeleted())
			return;

		BaseLightManagerComponent lights = BaseLightManagerComponent.Cast(turret.FindComponent(BaseLightManagerComponent));
		if (lights)
			lights.SetLightsState(ELightType.Head, !lights.GetLightsState(ELightType.Head));
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client: hold direction for the camera turret this character sits in (-1 lower, 0 stop, 1 raise).
	void RL_RequestTurretHeight(int direction)
	{
		Rpc(RpcAsk_RL_TurretHeight, direction);
	}

	//------------------------------------------------------------------------------------------------
	//! The server takes the turret from the caller's own seat, so a request only ever moves the mast its sender
	//! is operating. Refusals are quiet: leaving or switching seats can race a request already in flight.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RL_TurretHeight(int direction)
	{
		if (IsDeleted())
			return;

		// cheapest guard first: the operator's client polls every 100 ms
		int now = System.GetTickCount();
		if (now - m_iRL_TurretHeightRequestTick < 20)
			return;

		m_iRL_TurretHeightRequestTick = now;

		CompartmentAccessComponent access = GetCompartmentAccessComponent();
		if (!access)
			return;

		Fennek_Turretcompartmentslotcamera slot = Fennek_Turretcompartmentslotcamera.Cast(access.GetCompartment());
		if (!slot || slot.GetOccupant() != this)
			return;

		IEntity turret = slot.GetOwner();
		if (!turret || turret.IsDeleted())
			return;

		FEN_AdjustableTurretComponent mast = FEN_AdjustableTurretComponent.Cast(turret.FindComponent(FEN_AdjustableTurretComponent));
		if (mast)
			mast.RL_SetHeightDirection_S(Math.ClampInt(direction, -1, 1));
	}
}
