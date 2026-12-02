//! Aerial ladder requests (RL_AerialLadderComponent; the SPH 100 aerial platform fire truck).
//! Its own modded layer, beside the camera mast's (Vehicle/CameraMast/RL_CameraMastCharacter.c). This file must sort
//! before RL_AerialLadderComponent.c: the component calls RL_RequestAerialMove, which this layer adds.
modded class SCR_ChimeraCharacter
{
	protected int m_iRL_AerialRequestTick;	// server: last accepted request (rate guard)
	protected int m_iRL_AerialLightTick;	// server: last accepted work-light toggle (rate guard)

	//------------------------------------------------------------------------------------------------
	//! Operator client (the vehicle lights key while in an aerial's bucket seat): toggle the bucket work lights.
	void RL_RequestAerialWorkLights()
	{
		Rpc(RpcAsk_RL_AerialWorkLights);
	}

	//------------------------------------------------------------------------------------------------
	//! As the move request: the server takes the aerial from the caller's own seat, so only the operator toggles
	//! the lights of the bucket he stands in. Refusals are quiet (a seat change can race a request in flight).
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RL_AerialWorkLights()
	{
		if (IsDeleted())
			return;

		int now = System.GetTickCount();
		if (now - m_iRL_AerialLightTick < 300)
			return;

		m_iRL_AerialLightTick = now;

		if (!RL_Utils.CanPerformAction(this))
			return;

		CompartmentAccessComponent access = GetCompartmentAccessComponent();
		if (!access)
			return;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot || slot.GetOccupant() != this || slot.GetType() != ECompartmentType.TURRET)
			return;

		IEntity turret = slot.GetOwner();
		if (!turret || turret.IsDeleted() || !turret.FindComponent(RL_AerialLadderComponent))
			return;

		BaseLightManagerComponent lights = BaseLightManagerComponent.Cast(turret.FindComponent(BaseLightManagerComponent));
		if (lights)
			lights.SetLightsState(ELightType.Head, !lights.GetLightsState(ELightType.Head));
	}

	//------------------------------------------------------------------------------------------------
	//! Operator client: hold directions for the aerial this character operates.
	//! raiseDirection: -1 lower, 0 stop, 1 raise. extendDirection: -1 retract, 0 stop, 1 extend.
	void RL_RequestAerialMove(int raiseDirection, int extendDirection)
	{
		Rpc(RpcAsk_RL_AerialMove, raiseDirection, extendDirection);
	}

	//------------------------------------------------------------------------------------------------
	//! The server takes the aerial from the caller's own seat, so a request only ever moves the ladder its sender
	//! is operating. Refusals are quiet: leaving or switching seats can race a request already in flight.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RL_AerialMove(int raiseDirection, int extendDirection)
	{
		if (IsDeleted())
			return;

		// cheapest guard first: the operator's client polls every 100 ms
		int now = System.GetTickCount();
		if (now - m_iRL_AerialRequestTick < 20)
			return;

		m_iRL_AerialRequestTick = now;

		// dead, unconscious or restrained operators move nothing; the ladder stops on the hold timeout
		if (!RL_Utils.CanPerformAction(this))
			return;

		CompartmentAccessComponent access = GetCompartmentAccessComponent();
		if (!access)
			return;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot || slot.GetOccupant() != this || slot.GetType() != ECompartmentType.TURRET)
			return;

		IEntity turret = slot.GetOwner();
		if (!turret || turret.IsDeleted())
			return;

		RL_AerialLadderComponent aerial = RL_AerialLadderComponent.Cast(turret.FindComponent(RL_AerialLadderComponent));
		if (aerial)
			aerial.SetMoveDirection_S(Math.ClampInt(raiseDirection, -1, 1), Math.ClampInt(extendDirection, -1, 1));
	}
}
