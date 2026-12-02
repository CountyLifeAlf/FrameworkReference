class RL_TruckEventStartDropoffAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Start Breaking Into Truck", pUserEntity);
		
		if (!Replication.IsServer())
			return;
		
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(pOwnerEntity);
		if (!dropoffComponent)
			return;
		
		if (!dropoffComponent.CanStartDefend())
		{
			character.Notify("Cannot break into truck at this time", "", 5, RL_NotificationType.ERROR);
			return;
		}
		
		array<IEntity> trucksInBounds = dropoffComponent.GetTrucksInBounds();
		if (trucksInBounds.Count() == 0)
		{
			character.Notify("No truck inside", "", 5, RL_NotificationType.ERROR);
			return;
		}
		
		IEntity truck = FindEventTruckInBounds(trucksInBounds);
		if (!truck)
		{
			character.Notify("Could not find Chem Truck in bounds", "", 5, RL_NotificationType.ERROR);
			return;
		}
		
		string errorMessage = ValidateTruckForDropoff(truck, pOwnerEntity);
		if (errorMessage != "")
		{
			character.Notify(errorMessage, "", 5, RL_NotificationType.ERROR);
			return;
		}
		
		bool success = dropoffComponent.StartDefend(truck);

		if (success)
		{
			int defendTime = dropoffComponent.GetDefendTimeSeconds();
			int minutes = defendTime / 60;
			character.Notify(string.Format("Started breaking into the truck! Defend for %1 minutes", minutes), "", 5, RL_NotificationType.PRIMARY);
		}
		else
		{
			character.Notify("Failed to start breaking into the truck", "", 5, RL_NotificationType.ERROR);
		}
	}
	
	protected IEntity FindEventTruckInBounds(array<IEntity> trucksInBounds)
	{
		foreach (IEntity truck : trucksInBounds)
		{
			if (!truck) continue;
			RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
			if (truckEventComponent && truckEventComponent.HasDropoffLocation())
				return truck;
		}
		return null;
	}
	
	protected string ValidateTruckForDropoff(IEntity truck, IEntity dropoffEntity)
	{
		if (!truck)
			return "No truck found";
		
		if (!dropoffEntity)
			return "Invalid dropoff entity";
			
		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
		if (!truckEventComponent || !truckEventComponent.HasDropoffLocation())
			return "This truck is not part of an active event";
		
		RL_TruckEventDropoffLocationComponent currentDropoffLocation = RL_Comp<RL_TruckEventDropoffLocationComponent>.Find(dropoffEntity);
		if (!currentDropoffLocation)
			return "Invalid dropoff location";
		
		if (!currentDropoffLocation.IsActiveDropoff())
			return "This dropoff location is not currently active";
		
		vector truckAssignedDropoff = truckEventComponent.GetDropoffLocation();
		vector currentDropoffPosition = currentDropoffLocation.GetWorldPosition();
		float distance = vector.Distance(truckAssignedDropoff, currentDropoffPosition);
		
		if (distance > 50.0)
			return "This truck must be delivered to a different location";
			
		return "";
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!super.CanBeShownScript(user) || !owner || owner.IsDeleted())
			return false;
		
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(owner);
		if (!dropoffComponent)
			return false;
		
		return dropoffComponent.CanStartDefend();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!user || !owner || owner.IsDeleted())
			return false;
		
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(owner);
		if (!dropoffComponent)
			return false;
		
		if (!dropoffComponent.CanStartDefend())
		{
			SetCannotPerformReason("Cannot break into truck at this time");
			return false;
		}
		
		array<IEntity> trucksInBounds = dropoffComponent.GetTrucksInBounds();
		if (trucksInBounds.Count() == 0)
		{
			SetCannotPerformReason("No truck inside");
			return false;
		}
		
		IEntity truck = FindEventTruckInBounds(trucksInBounds);
		if (!truck)
		{
			SetCannotPerformReason("Could not find Chem Truck in bounds");
			return false;
		}
		
		string errorMessage = ValidateTruckForDropoff(truck, GetOwner());
		if (errorMessage != "")
		{
			SetCannotPerformReason(errorMessage);
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Start Breaking Into Truck";
		return true;
	}
}