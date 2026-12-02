class RL_TruckEventTakeLootAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Take Stolen Goods", pUserEntity);
		
		if (!Replication.IsServer())
			return;
		
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(pOwnerEntity);
		if (!dropoffComponent)
			return;
		
		if (!dropoffComponent.CanTakeLoot())
		{
			character.Notify("No goods available to take", "", 5, RL_NotificationType.ERROR);
			return;
		}
		
		bool success = dropoffComponent.TakeLoot(pUserEntity);
		
		if (success)
		{
			character.Notify("Stolen goods have been added to your inventory", "", 5, RL_NotificationType.SUCCESS);
		}
		else
		{
			character.Notify("Failed to take stolen goods", "", 5, RL_NotificationType.ERROR);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!super.CanBeShownScript(user) || !owner || owner.IsDeleted())
			return false;
		
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(owner);
		if (!dropoffComponent)
			return false;
		
		return dropoffComponent.IsDropoffActive() || dropoffComponent.IsDefendComplete() || dropoffComponent.CanTakeLoot();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!user || !owner || owner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}
		
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(owner);
		if (!dropoffComponent)
		{
			SetCannotPerformReason("No dropoff component");
			return false;
		}
		
		if (!dropoffComponent.CanTakeLoot())
		{
			if (dropoffComponent.IsDropoffActive())
			{
				int progress = Math.Floor(dropoffComponent.GetDefendProgress() * 100);
				SetCannotPerformReason(string.Format("Breaking into truck... %1%%", progress));
			}
			else if (dropoffComponent.IsDefendComplete())
			{
				SetCannotPerformReason("Breaking into truck...");
			}
			else
			{
				SetCannotPerformReason("No goods available");
			}
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;
		RL_TruckEventDropoffComponent dropoffComponent = RL_Comp<RL_TruckEventDropoffComponent>.Find(owner);
		if (dropoffComponent)
		{
			if (dropoffComponent.IsDropoffActive())
			{
				int progress = Math.Floor(dropoffComponent.GetDefendProgress() * 100);
				outName = string.Format("Breaking into truck... %1%%", progress);
			}
			else if (dropoffComponent.IsDefendComplete() && !dropoffComponent.CanTakeLoot())
			{
				outName = "Breaking into truck...";
			}
			else if (dropoffComponent.CanTakeLoot())
			{
				outName = "Take Stolen Goods";
			}
			else
			{
				outName = "Take Stolen Goods";
			}
		}
		else
		{
			outName = "Take Stolen Goods";
		}
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}