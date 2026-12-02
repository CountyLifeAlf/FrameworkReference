class RL_AddBaseIngredientAction : ScriptedUserAction
{
	
	// Default quality for items without drug component
	protected const float DEFAULT_QUALITY = 0.20;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Add Ingredient", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (!cookComp || !cookComp.CanAddBaseIngredient())
			return;

		RL_EntityLocationManager npcManager = RL_EntityLocationManager.GetInstance();
        if (npcManager && cookComp.GetProcessorEntityType() != ELocationEntityType.GENERIC)
        {
            float distanceToDealer = npcManager.GetDistanceToEntityType(character.GetOrigin(), ELocationEntityType.DEALER);
            float distanceToProcessor = npcManager.GetDistanceToEntityType(character.GetOrigin(), cookComp.GetProcessorEntityType());
            if (distanceToDealer < 500 || distanceToProcessor < 500)
            {
        		character.Notify(string.Format("You cannot %1 within 500m of the processor or dealer.", cookComp.GetMethodName()), cookComp.GetMethodNameIng(), RL_NotificationType.ERROR);
                return;
            }
        }
		
		
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!inventoryManager)
			return;
			
		array<IEntity> inputItems = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, cookComp.GetBaseIngredientPrefab());
		if (inputItems.IsEmpty())
			return;
			
		int maxCanAdd = cookComp.GetMaxBaseIngredients() - cookComp.GetBaseIngredientCount();
		int actualAmountAdded = 0;
		
		for (int i = 0; i < inputItems.Count() && actualAmountAdded < maxCanAdd; i++)
		{
			IEntity item = inputItems[i];
			if (!item)
				continue;
				
			float quality = DEFAULT_QUALITY;
			RL_DrugComponent drugComp = RL_Comp<RL_DrugComponent>.Find(item);
			if (drugComp)
			{
				quality = drugComp.GetQuality();
			}
			EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(item);
			if(pComp) pComp.SetDeletionSource("cooking");
			// Remove the item from inventory
			if (inventoryManager.TryDeleteItem(item))
			{
				// Add to campfire with quality
				if (cookComp.AddBaseIngredients(1, quality) > 0)
				{
					actualAmountAdded++;
				}
			}
		}
		
		if (actualAmountAdded > 0)
		{
			string message = string.Format("Added %1 %2 to %3", actualAmountAdded, cookComp.GetBaseIngredientName(), cookComp.GetVesselName());
			character.Notify(message, "COOKING", 5, RL_NotificationType.PRIMARY);
		}

		int minNeeded = cookComp.GetMinBaseIngredients();
		if (minNeeded > 1 && cookComp.GetBaseIngredientCount() < minNeeded)
		{
			string minMessage = string.Format("Need at least %1 %2 to start (%3/%4)",
				minNeeded, cookComp.GetBaseIngredientName(), cookComp.GetBaseIngredientCount(), minNeeded);
			character.Notify(minMessage, "COOKING", 5, RL_NotificationType.PRIMARY);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
			return false;
		
		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if(m_PickupComponent && m_PickupComponent.IsBeingPlaced())
			return false;

		RL_CookingComponent m_cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!m_cookComp)
			return false;
			
		return m_cookComp.CanAddBaseIngredient();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}

		RL_CookingComponent m_cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!m_cookComp)
		{
			SetCannotPerformReason("No cooking component");
			return false;
		}
		
		if (!m_cookComp.CanAddBaseIngredient())
		{
			if (m_cookComp.IsCooking())
				SetCannotPerformReason(string.Format("Already %1", m_cookComp.GetMethodNameIng()));
			else if (m_cookComp.IsCookingComplete())
				SetCannotPerformReason(string.Format("Take %1 first", m_cookComp.GetProductName()));
			else if (m_cookComp.GetBaseIngredientCount() >= m_cookComp.GetMaxBaseIngredients())
				SetCannotPerformReason(string.Format("%1 is full", m_cookComp.GetVesselName()));
			else
				SetCannotPerformReason("Cannot add ingredients");
			return false;
		}

		
		
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(user);
		if (!inventoryManager)
		{
			SetCannotPerformReason("No inventory");
			return false;
		}
		int ingredientsInInventory = RL_InventoryUtils.GetAmount(inventoryManager, m_cookComp.GetBaseIngredientPrefab());
		if (ingredientsInInventory <= 0)
		{
			SetCannotPerformReason(string.Format("You have no %1",m_cookComp.GetBaseIngredientName()));
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if(!eOwner || eOwner.IsDeleted()) return false;
		
		RL_CookingComponent m_cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (m_cookComp)
		{
			int currentCount = m_cookComp.GetBaseIngredientCount();
			int maxCount = m_cookComp.GetMaxBaseIngredients();
			outName = string.Format("Add %1 (%2/%3)", m_cookComp.GetBaseIngredientName(), currentCount, maxCount);
		}
		else
		{
			outName = "Add Base Ingredients";
		}
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
