
class RL_OpenStorageBoxAction : SCR_InventoryAction
{

	//------------------------------------------------------------------------------------------------	
	override bool CanBePerformedScript(IEntity user)
 	{
		//Alawys allow admins
		//if(SCR_Global.IsAdmin(PlayerID))
		//	return true;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		IEntity eOwner = GetOwner();
		
		if (!character || !eOwner || eOwner.IsDeleted())
			return false;

		RL_StorageBox_Entity m_storageBox = RL_StorageBox_Entity.Cast(eOwner);
		if (!m_storageBox)
		{
			SetCannotPerformReason("Storage box not found");
			return false;
		}
		
		if(m_storageBox.GetOwnerId() == character.GetCharacterId())
		{
			return true;
		}
		SetCannotPerformReason("Locked");
		return false;
 	}
	//------------------------------------------------------------------------------------------------	
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "#AR-Inventory_OpenStorage";
		return true;
	}	
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity,pManagerComponent);
		
		SCR_UniversalInventoryStorageComponent storgeComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(pOwnerEntity);
		if (storgeComp)
		{
			SCR_ItemAttributeCollection itemAttributes = SCR_ItemAttributeCollection.Cast(storgeComp.GetAttributes());
			if(itemAttributes)
				itemAttributes.SetVisible(false);
		}
	}
	override protected void PerformActionInternal(SCR_InventoryStorageManagerComponent manager, IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if(RL_Utils.IsDedicatedServer())
			return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;
			

		RplComponent rplComp = RL_Comp<RplComponent>.Find(pOwnerEntity);
		if (!rplComp)
			return;
			
		RplId storageRplId = rplComp.Id();
		if (storageRplId == Replication.INVALID_ID)
			return;
		
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(eventManager && eventManager.IsStorageBlockedPreRestart())
		{
			RL_Utils.Notify("Storage access is temporarily disabled due to an upcoming server restart.", "BLOCKED", 5, RL_NotificationType.ERROR);
			return;
		}

		if(character.GetCharacterId() == "" || character.GetCharacterId() == "-1")
		{
			RL_Utils.Notify("You are glitched out, please relog and report this as a bug.", "CHARACTER BUG", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_CharacterVicinityComponent vicinity = RL_Comp<SCR_CharacterVicinityComponent>.Find(character);
		if(vicinity)
			vicinity.ForceVicinityUpdate();
		
		character.RequestOpenStorageBox(storageRplId);
	}
	
 	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) 
 	{
		RL_Utils.LogPerformAction("#AR-Inventory_OpenStorage", pUserEntity);

		SCR_InventoryStorageManagerComponent manager = RL_Comp<SCR_InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!manager)
			return;
			
		PerformActionInternal(manager, pOwnerEntity, pUserEntity);
 	}	
	
}

modded class SCR_ItemAttributeCollection: ItemAttributeCollection
{
	void SetVisible(bool state = true)
	{
		m_bVisible = state;
	}
}
