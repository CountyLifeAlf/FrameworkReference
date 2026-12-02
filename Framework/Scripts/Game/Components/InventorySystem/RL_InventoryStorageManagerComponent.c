modded class SCR_InventoryStorageManagerComponent
{
	private IEntity m_CurrentOpenedStorage;
	
	IEntity GetCurrentOpenedStorage()
	{
		return m_CurrentOpenedStorage;
	}
	override void SetStorageToOpen(IEntity storage)
	{
		super.SetStorageToOpen(storage);
		m_CurrentOpenedStorage = storage;
	}

	override void OnInventoryMenuClosed()
	{
		if (m_CurrentOpenedStorage)
		{
			RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(m_CurrentOpenedStorage);
			if (storageBox)
			{
				SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(m_CurrentOpenedStorage);
				if (storageComp)
				{
					SCR_ItemAttributeCollection itemAttributes = SCR_ItemAttributeCollection.Cast(storageComp.GetAttributes());
					if (itemAttributes)
						itemAttributes.SetVisible(false);
				}
				SaveStorageBox(storageBox);
				ResetStorageLoadedState(storageBox);
				//Trigger but dont return so they get cant open again quick
				SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
				if(character)
					character.IsSpamming();
			}
			m_CurrentOpenedStorage = null;
		}
		
		super.OnInventoryMenuClosed();
	}
	
	private void SaveStorageBox(RL_StorageBox_Entity storageBox)
	{
		if (!m_Storage)
			return;
			
		IEntity owner = m_Storage.GetOwner();
		if (!owner || owner.IsDeleted())
			return;
			
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (!character)
			return;
			
		string storageType = storageBox.GetStorageType();
		if (storageType.IsEmpty())
			return;


		if (storageBox.GetOwnerId() != character.GetCharacterId())
			return;
			
		//PrintFormat("[StorageDebug] Saving storage box %1 for character %2", storageType, character.GetCharacterId());
		character.SaveStorageBox(EPF_NetworkUtils.GetRplId(storageBox), storageType);
	}
	
	private void ResetStorageLoadedState(RL_StorageBox_Entity storageBox)
	{
		if (!storageBox || !m_Storage)
			return;
			
		IEntity owner = m_Storage.GetOwner();
		if (!owner || owner.IsDeleted())
			return;
			
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (!character)
			return;
		
		character.ResetStorageLoadedState(storageBox);
	}
	
	
	protected bool IsRecordingRelevantItem(IEntity item)
	{
		ResourceName prefab = SCR_ResourceNameUtils.GetPrefabName(item);
		return (prefab == RL_Hud.BODYCAM_PREFAB || prefab == RL_Hud.CIV_RADIO_PREFAB || prefab == RL_Hud.MEDIC_RADIO_PREFAB);
	}

	override protected void OnItemAdded(BaseInventoryStorageComponent storageOwner, IEntity item)
	{
		super.OnItemAdded(storageOwner, item);
		if (IsRecordingRelevantItem(item))
		{
			RL_Hud hud = RL_Hud.GetCurrentInstance();
			if (hud)
				hud.UpdateRecordingState();
		}
	}

	override protected void OnItemRemoved(BaseInventoryStorageComponent storageOwner, IEntity item)
	{
		super.OnItemRemoved(storageOwner, item);
		if (IsRecordingRelevantItem(item))
		{
			RL_Hud hud = RL_Hud.GetCurrentInstance();
			if (hud)
				hud.UpdateRecordingState();
		}
	}

	// Anti dupe
	override void Action_OpenInventory()
	{
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(eventManager && eventManager.IsStorageBlockedPreRestart())
		{
			RL_Utils.Notify("Storage access is temporarily disabled due to an upcoming server restart.", "BLOCKED", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) {
			if (character.IsSpamming()) return;
			SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
			ELoiteringType currentLoiterType;
			SCR_CharacterCommandHandlerComponent handler = SCR_CharacterCommandHandlerComponent.Cast(character.GetCommandHandler());
			if (cController && handler && handler.IsLoitering(currentLoiterType) && currentLoiterType != ELoiteringType.SIT) cController.StopLoitering(true);
		}

		super.Action_OpenInventory();
	}
	
	// Reason for this and the above is because some things like opening trunk go straight to this method but want the instant ness of the top one also
	override void OpenInventory()
	{
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(eventManager && eventManager.IsStorageBlockedPreRestart())
		{
			RL_Utils.Notify("Storage access is temporarily disabled due to an upcoming server restart.", "BLOCKED", 5, RL_NotificationType.ERROR);
			return;
		}

		super.OpenInventory();
	}
}

