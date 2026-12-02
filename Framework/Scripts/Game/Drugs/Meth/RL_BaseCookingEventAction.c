class RL_BaseCookingEventAction : ScriptedUserAction
{
	protected RL_MethCookingComponent m_cookComp;

    [Attribute("0", UIWidgets.ComboBox, "", enums: ParamEnumArray.FromEnum(RL_COOKING_REACTION))]
	private RL_COOKING_REACTION m_reactionType;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;

		RL_MethCookingComponent cookComp = RL_Comp<RL_MethCookingComponent>.Find(pOwnerEntity);
		if (!cookComp || cookComp.GetCurrentCookingEventIndex() == -1)
			return;
		
		RL_CookingEvent currentEvent = cookComp.GetCookingEventByIndex(cookComp.GetCurrentCookingEventIndex());
		if (!currentEvent)
			return;

		// Handle ADD_ITEM reaction type - takes item in hand
		if (m_reactionType == RL_COOKING_REACTION.ADD_ITEM)
		{
			IEntity heldItem;
			CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
			if (characterController)
			{
				heldItem = characterController.GetRightHandItem();
				if (!heldItem)
					heldItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			}
			
			if (!heldItem)
				return;
			
			// Check if the item matches the required prefab
			ResourceName heldItemPrefab = heldItem.GetPrefabData().GetPrefabName();
			bool itemMatches = (heldItemPrefab == currentEvent.m_InputPrefab);
			
			// Delete the item regardless
			InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
			if (inventoryManager)
			{
				EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(heldItem);
				if(pComp) pComp.SetDeletionSource("cooking");
				inventoryManager.TryDeleteItem(heldItem);
			}
			
			// If wrong item, force a fail
			if (!itemMatches)
			{
				cookComp.ReactToCookingEvent(RL_COOKING_REACTION.REDUCE_HEAT, pUserEntity);
				character.Notify("Ya just throw some random shit in there", "COOKING", 5, RL_NotificationType.WARNING);
				return;
			}
		}
		
		bool success = cookComp.ReactToCookingEvent(m_reactionType, pUserEntity);
		if (success)
		{
			character.Notify("It's lookin good buddy!", "COOKING", 5, RL_NotificationType.SUCCESS);
		}
		else
		{
			character.Notify("That didn't seem to help!", "COOKING", 5, RL_NotificationType.WARNING);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
			return false;

		if (!m_cookComp)
			return false;
			
		return m_cookComp.GetCurrentCookingEventIndex() != -1;
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}

		if (!m_cookComp)
		{
			SetCannotPerformReason("No cooking component");
			return false;
		}
		
		if (m_cookComp.GetCurrentCookingEventIndex() == -1)
		{
			SetCannotPerformReason("No active cooking event");
			return false;
		}
		
		RL_CookingEvent currentEvent = m_cookComp.GetCookingEventByIndex(m_cookComp.GetCurrentCookingEventIndex());
		if (!currentEvent)
		{
			SetCannotPerformReason("Invalid cooking event");
			return false;
		}
		
		// Check ADD_ITEM prefab in inventory (if current event matches)
		/*if (m_reactionType == RL_COOKING_REACTION.ADD_ITEM && currentEvent.GetReactionType() == RL_COOKING_REACTION.ADD_ITEM)
		{
			InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(user);
			if (!inventoryManager)
			{
				SetCannotPerformReason("No inventory");
				return false;
			}
			
			int itemCount = RL_InventoryUtils.GetAmount(inventoryManager, currentEvent.m_InputPrefab);
			if (itemCount < currentEvent.m_iInputAmount)
			{
				SetCannotPerformReason(string.Format("Need %1 items", currentEvent.m_iInputAmount));
				return false;
			}
		}*/
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || !m_cookComp || eOwner.IsDeleted())
			return false;
		
		switch (m_reactionType)
		{
			case RL_COOKING_REACTION.ADD_ITEM:
			{
				outName = "Add Item";
				return true;
			}
			case RL_COOKING_REACTION.RELEASE_PRESSURE:
			{
				outName = "Open Valve";
				return true;
			}
			case RL_COOKING_REACTION.ADD_HEAT:
			{
				outName = "Turn Valve Left";
				return true;
			}
			case RL_COOKING_REACTION.REDUCE_HEAT:
			{
				outName = "Turn Valve Right";
				return true;
			}
			default:
			{
				outName = "React";
				return true;
			}
		}
        return false;
	}
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_cookComp = RL_Comp<RL_MethCookingComponent>.Find(pOwnerEntity);
	}
	
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
