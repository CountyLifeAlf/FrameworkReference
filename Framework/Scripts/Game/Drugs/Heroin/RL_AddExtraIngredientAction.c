class RL_AddExtraIngredientAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Add Fentanyl", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (!cookComp || !cookComp.CanAddExtraIngredient())
			return;
			
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!inventoryManager)
			return;
			
		int fentanylInInventory = RL_InventoryUtils.GetAmount(inventoryManager, cookComp.GetExtraIngredientPrefab());
		if (fentanylInInventory <= 0)
			return;

		int actualAmountRemoved = RL_InventoryUtils.RemoveAmount(inventoryManager, cookComp.GetExtraIngredientPrefab(), 1, "cooking");
		if (actualAmountRemoved > 0)
		{
			bool fentanylAdded = cookComp.AddExtraIngredient();
			
			if (fentanylAdded)
			{
				string message = string.Format("Added %1 to batch, quality increased to 50%", cookComp.GetExtraIngredientName());
				character.Notify(message, "COOKING", 5, RL_NotificationType.SUCCESS);
			}
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
			return false;
			
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
			return false;
			
		return cookComp.CanAddExtraIngredient();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}
		
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
		{
			SetCannotPerformReason("No cooking component");
			return false;
		}
		
		if (!cookComp.CanAddExtraIngredient())
		{
			if (cookComp.HasExtraIngredient())
				SetCannotPerformReason(string.Format("Already added %1", cookComp.GetExtraIngredientName()));
			else if (cookComp.IsCookingComplete())
				SetCannotPerformReason("Cooking already finished");
			else if (cookComp.GetBaseIngredientCount() <= 0)
				SetCannotPerformReason("Add ingredients first");
			else
				SetCannotPerformReason(string.Format("Cannot add %1", cookComp.GetExtraIngredientName()));
			return false;
		}
		
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(user);
		if (!inventoryManager)
		{
			SetCannotPerformReason("No inventory");
			return false;
		}
		
		int fentanylInInventory = RL_InventoryUtils.GetAmount(inventoryManager, cookComp.GetExtraIngredientPrefab());
		if (fentanylInInventory <= 0)
		{
			SetCannotPerformReason("No fentanyl");
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if(!eOwner || eOwner.IsDeleted()) return false;
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (cookComp && cookComp.HasExtraIngredient())
		{
			outName = string.Format("%1 Added (50% Quality)", cookComp.GetExtraIngredientName());
		}
		else
		{
			outName = string.Format("Add %1 (+30% Quality)", cookComp.GetExtraIngredientName());
		}
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
