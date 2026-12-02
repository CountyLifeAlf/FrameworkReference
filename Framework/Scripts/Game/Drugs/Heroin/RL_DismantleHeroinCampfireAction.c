class RL_DismantleHeroinCampfireAction : ScriptedUserAction
{
	protected static const ResourceName HEROIN_CAMPFIRE_KIT_PREFAB = "{0E838910D88704DF}Prefabs/Heroin/HeroinCampfireKit.et";
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Dismantle Campfire", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_CookingComponent campfireComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (!campfireComp)
			return;
			
		if (!CanDismantleCampfire(campfireComp))
			return;
			
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!inventoryManager)
			return;
			
		int addedCount = RL_InventoryUtils.AddAmount(inventoryManager, HEROIN_CAMPFIRE_KIT_PREFAB, 1, true);
		
		if (addedCount > 0)
		{
			character.Notify("Dismantled heroin campfire", "HEROIN", 5, RL_NotificationType.SUCCESS);
			IEntity parentEntity = pOwnerEntity.GetParent();
			if (parentEntity)
			{
				Print("[DeleteDebug] RL_DismantleHeroinCampfireAction");SCR_EntityHelper.DeleteEntityAndChildren(parentEntity);
			}
		}
		else
		{
			character.Notify("Inventory full - cannot dismantle", "HEROIN", 5, RL_NotificationType.ERROR);
		}
	}
	
	protected bool CanDismantleCampfire(RL_CookingComponent campfireComp)
	{
		if (campfireComp.IsCooking())
			return false;
			
		if (campfireComp.GetBaseIngredientCount() > 0)
			return false;
			
		if (campfireComp.IsCookingComplete())
			return false;
			
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
			return false;
			
		RL_CookingComponent campfireComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!campfireComp)
			return false;
			
		return true;
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}
		
		RL_CookingComponent campfireComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!campfireComp)
		{
			SetCannotPerformReason("No campfire component");
			return false;
		}
		
		if (!CanDismantleCampfire(campfireComp))
		{
			if (campfireComp.IsCooking())
				SetCannotPerformReason("Cannot dismantle while cooking");
			else if (campfireComp.IsCookingComplete())
				SetCannotPerformReason("Take paste first");
			else if (campfireComp.GetBaseIngredientCount() > 0)
				SetCannotPerformReason("Remove poppies first");
			else
				SetCannotPerformReason("Cannot dismantle");
			return false;
		}
		
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(user);
		if (!inventoryManager)
		{
			SetCannotPerformReason("No inventory");
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Dismantle Campfire";
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
