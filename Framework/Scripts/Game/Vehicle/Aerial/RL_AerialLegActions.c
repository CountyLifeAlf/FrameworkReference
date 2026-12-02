//! Leg (outrigger) hold actions for a truck with RL_AerialTruckComponent. They are the key-gated signal hold
//! actions the Cascadia slide-outs use (Vehicle/Keys/RL_VehicleKeySignalActions.c) with one more rule each:
//!  - the legs go out only while the truck stands still (rule 2 puts the parking brake on as soon as they move);
//!  - the legs come in only while the aerial is stowed.
//! These actions are not local-only, so the server checks CanBePerformed too (BaseUserAction docs), as it does for
//! the keys. The prompt checks run every frame: they read cached values only (the truck component caches the
//! aerial and the signal index, misses included).
//! On a truck without RL_AerialTruckComponent they behave like their parents.
//! Run on a dedicated server with one and two clients (test sph100 modes legs and aerial, 2026-11-15). The engine
//! adds at most 1/30 s of travel per frame of a hold, so a player below 30 fps moves the legs slower (run 20).
class RL_AerialLegExtendAction : RL_VehicleKeySignalIncreaseAction
{
	//! End of travel for the prompt (the signal runs 0 stowed to 1 down). Tighter than the truck component's
	//! "legs down" threshold on purpose: a hold must be able to finish its travel before the prompt goes.
	protected static const float LEGS_FULLY_DOWN = 0.999;

	protected RL_AerialTruckComponent m_AerialTruck;
	protected bool m_bAerialTruckResolved;

	//------------------------------------------------------------------------------------------------
	//! The component sits on the action's own entity, so it lives exactly as long as the action.
	protected RL_AerialTruckComponent GetAerialTruck()
	{
		if (!m_bAerialTruckResolved)
		{
			m_bAerialTruckResolved = true;
			IEntity owner = GetOwner();
			if (owner)
				m_AerialTruck = RL_AerialTruckComponent.Cast(owner.FindComponent(RL_AerialTruckComponent));
		}

		return m_AerialTruck;
	}

	//------------------------------------------------------------------------------------------------
	//! Listed only while there is travel left: hidden once the legs are fully down, so the panel never offers
	//! a move that cannot happen. Frame code: one cached signal read.
	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;

		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && truck.GetLegPhase() >= LEGS_FULLY_DOWN)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && !truck.IsStationary())
		{
			SetCannotPerformReason("Stop the truck first");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The same rule while the key is held, on whichever machine steps the signal.
	override void PerformContinuousAction(IEntity pOwnerEntity, IEntity pUserEntity, float timeSlice)
	{
		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && !truck.IsStationary())
			return;

		super.PerformContinuousAction(pOwnerEntity, pUserEntity, timeSlice);
	}
}

class RL_AerialLegRetractAction : RL_VehicleKeySignalDecreaseAction
{
	protected static const float LEGS_FULLY_STOWED = 0.001;

	protected RL_AerialTruckComponent m_AerialTruck;
	protected bool m_bAerialTruckResolved;

	//------------------------------------------------------------------------------------------------
	protected RL_AerialTruckComponent GetAerialTruck()
	{
		if (!m_bAerialTruckResolved)
		{
			m_bAerialTruckResolved = true;
			IEntity owner = GetOwner();
			if (owner)
				m_AerialTruck = RL_AerialTruckComponent.Cast(owner.FindComponent(RL_AerialTruckComponent));
		}

		return m_AerialTruck;
	}

	//------------------------------------------------------------------------------------------------
	//! Listed only while there is travel left: hidden while the legs are fully stowed, so a stowed truck's panel
	//! offers Extend. Frame code: one cached signal read.
	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;

		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && truck.GetLegPhase() <= LEGS_FULLY_STOWED)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && !truck.IsAerialStowed())
		{
			SetCannotPerformReason("Stow the ladder first");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The same rule while the key is held: the legs stop coming in the moment the ladder leaves its rest.
	override void PerformContinuousAction(IEntity pOwnerEntity, IEntity pUserEntity, float timeSlice)
	{
		RL_AerialTruckComponent truck = GetAerialTruck();
		if (truck && !truck.IsAerialStowed())
			return;

		super.PerformContinuousAction(pOwnerEntity, pUserEntity, timeSlice);
	}
}
