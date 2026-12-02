class RL_PickupSeizeAction : ScriptedUserAction
{
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Seize and Destroy", pUserEntity);
		
		if (!Replication.IsServer()) return;
		
		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(pOwnerEntity);
		if (!m_PickupComponent)
			return;

		// Pull the occupant out first (RL_PullOutSeatAction); deleting now would strand them.
		if (RL_SeatUtils.IsFurnitureOccupied(pOwnerEntity))
			return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (userCharacter && m_PickupComponent && m_PickupComponent.IsDynamicUpgrade())
		{
			
			m_PickupComponent.RemoveDynamicUpgrade(userCharacter);
		}
			
		Print("[DeleteDebug] RL_PickupSeizeAction");SCR_EntityHelper.DeleteEntityAndChildren(pOwnerEntity);
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Seize and Destroy";
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;

		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if (!m_PickupComponent)
			return false;
			
		if (m_PickupComponent.IsBeingPlaced())
			return false;
			
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);

		if (!character) return false;
		
		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if (!m_PickupComponent) return false;
		if (!character.IsPolice()) return false;

		if (RL_SeatUtils.IsFurnitureOccupied(eOwner))
		{
			SetCannotPerformReason("Someone is sitting on it");
			return false;
		}

		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}