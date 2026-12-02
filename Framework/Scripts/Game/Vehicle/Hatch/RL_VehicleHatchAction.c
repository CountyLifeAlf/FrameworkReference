//! Narcos: open / close the roof hatch (RL_VehicleHatchComponent on the same vehicle). Only occupants of this vehicle
//! see it, and nobody sees it while a turret, gunner seat or the roof ramps keep the hatch shut. Runs on the server
//! for whoever pressed it (not local-only, not broadcast), which re-checks both; the state replicates through the
//! component.
[BaseContainerProps()]
class RL_VehicleHatchAction : ScriptedUserAction
{
	protected RL_VehicleHatchComponent m_Hatch;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Hatch = RL_VehicleHatchComponent.Cast(pOwnerEntity.FindComponent(RL_VehicleHatchComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Hatch || !Replication.IsServer() || !RL_IsOccupant(pUserEntity))
			return;

		m_Hatch.RL_SetOpen_S(!m_Hatch.RL_IsOpen());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Hatch || m_Hatch.RL_IsBlocked() || !RL_IsOccupant(user))
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		return !character || !SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return m_Hatch && !m_Hatch.RL_IsBlocked();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Hatch)
			return false;

		if (m_Hatch.RL_IsOpen())
			outName = "Close hatch";
		else
			outName = "Open hatch";

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The user sits in a compartment of this vehicle (or of a part slotted on it). One static engine call.
	protected bool RL_IsOccupant(IEntity user)
	{
		if (!user)
			return false;

		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(user);
		return vehicle && vehicle.GetRootParent() == GetOwner().GetRootParent();
	}
}
