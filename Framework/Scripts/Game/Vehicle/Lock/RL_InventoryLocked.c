modded class SCR_UniversalInventoryStorageComponent {
	
	[RplProp(), Attribute(defvalue: "0", category: "Group", desc: "Enabled")]
    protected bool m_bStorageLocked;
	
	protected RL_VehicleManagerComponent m_vehicleManager;
	protected IEntity m_player;
	
	protected static const ref array<string> m_aStorageBlacklist = {
		"AB91088C0EEF4181", // Money bags
		"4B2B64395CFF15AC",  // License plates
		"A223B4A0278B825B" // COP RADIO
	};
	protected static const ref array<string> m_aLootBlacklist = {
		"35B962BFBC9E750D" // Invisible backpack
	};
	protected static const ref array<string> m_aLiquidStorageWhitelist = {
		"C6EC407968412364", // RL_Plastic
		"7A6CA1111C6CCFAD"  // RL_FuelStock
	};

	bool checkedForVehicleManager = false;
	bool IsStorageLocked() {
		if(!checkedForVehicleManager && GetOwner())
		{
			Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(GetOwner(), true));
				if(vehicle)
				{
					m_vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
					m_player = EntityUtils.GetPlayer();
			}
			checkedForVehicleManager = true;
		}
		//  FUCK IT JUST YOLO AND TRUST THE CLIENT
		//  GIMME THE FUCKING PLAYER OR EXPOSE THE DAMM CODE
		if(m_vehicleManager && RL_Utils.IsDedicatedServer())
			return false;

		SCR_ChimeraCharacter m_character = SCR_ChimeraCharacter.Cast(m_player);
		if (m_vehicleManager && m_character && m_character.IsPolice() && m_vehicleManager.HavePoliceSearched())
			return false;

		if(m_vehicleManager && m_player && m_vehicleManager.HasVehicleAccess(m_player))
			return false;
		
		return m_bStorageLocked;
	}
	void SetStorageLock(bool value){
		if (m_bStorageLocked == value) return;
		m_bStorageLocked = value;
		Replication.BumpMe();
	}
	
	string GetItemPrefabGUID(IEntity item)
	{
		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
		if (!prefab || prefab.IsEmpty())
			return "NULL";
		
		string prefabName = EPF_Utils.GetPrefabGUID(prefab);
		if (!prefabName || prefabName.IsEmpty())
			return "NULL";
		
		return prefabName;
	}

    override bool CanStoreItem(IEntity item, int slotID) {
        if (!super.CanStoreItem(item, slotID)) return false;
		
		string prefabGUID = GetItemPrefabGUID(item);
		IEntity storageOwner = GetOwner();
		//PrintFormat("CAN store %1 %2", prefabGUID, storageOwner);
		if (storageOwner && !storageOwner.IsDeleted() && RL_StorageBox_Entity.Cast(storageOwner) && !prefabGUID.IsEmpty() && m_aStorageBlacklist.Contains(prefabGUID))
		{
			Print("CAN store NO---------------------------------------");
			return false;
		}
		
		// whitelist for liquid storage
		if (storageOwner)
		{
			RL_LiquidStorageComponent liquidStorage;
			IEntity checkEntity = storageOwner;
			while (checkEntity && !liquidStorage)
			{
				liquidStorage = RL_Comp<RL_LiquidStorageComponent>.Find(checkEntity);
				if (!liquidStorage)
					checkEntity = checkEntity.GetParent();
			}
			if (liquidStorage && !m_aLiquidStorageWhitelist.Contains(prefabGUID))
			{
				return false;
			}
		}
		
        if (IsStorageLocked()) return false;
        return true;
    }
	override bool CanRemoveItem(IEntity item) {
		if (!super.CanRemoveItem(item) || !GetOwner()) return false;
		
		string prefabGUID = GetItemPrefabGUID(item);
		IEntity storageOwner = GetOwner();
		//bool isStorageBox = storageOwner && RL_StorageBox_Entity.Cast(storageOwner);
		bool isBody = storageOwner && SCR_ChimeraCharacter.Cast(storageOwner);
		bool isDownedBody = storageOwner && isBody && !SCR_AIDamageHandling.IsConscious(storageOwner);

		//if (!prefabGUID.IsEmpty() && m_aLootBlacklist.Contains(prefabGUID) && isDownedBody)
		if (!prefabGUID.IsEmpty() && isDownedBody)
			return false;
		
		if (IsStorageLocked()) return false;
		return true;
	}

 }
modded class SCR_InventorySlotUI {

	protected bool IsStorageLocked() {
		if(!m_pItem) return false;
		IEntity eOwner = m_pItem.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		SCR_UniversalInventoryStorageComponent comp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(eOwner);
		return (comp && comp.IsStorageLocked());
	}
	
	override void UpdateReferencedComponent( InventoryItemComponent pComponent, SCR_ItemAttributeCollection attributes = null )
	{
		if ( m_widget )
			Destroy();
		m_pItem = pComponent;
		
		if (attributes)
			m_Attributes = attributes;
		
		if (m_pItem && m_pItem.GetAttributes())
			m_Attributes = SCR_ItemAttributeCollection.Cast( m_pItem.GetAttributes() );
		if (!m_Attributes)
			return;
		if (m_pItem && !m_Attributes.IsVisible(m_pItem))
			return;
		
		if (IsStorageLocked()) return;

		m_workspaceWidget = GetGame().GetWorkspace();
		Widget wGrid = m_pStorageUI.GetStorageGrid();
		
		if (!wGrid)
			return;
		
		m_widget = m_workspaceWidget.CreateWidgets( SetSlotSize(), wGrid );
		m_widget.AddHandler( this );
	}

	//------------------------------------------------------------------------------------------------	
	override void UseItem(IEntity player, SCR_EUseContext context)
	{
		if (!m_pItem)
			return;
		
		IEntity item = m_pItem.GetOwner();
		if (!item || item.IsDeleted())
			return;
		
		SCR_CharacterInventoryStorageComponent storage = GetCharacterStorage(player);
		if (!storage)
			return;
		
		if (storage.UseItem(item, m_eSlotFunction, context))
			Refresh();
		
		//if (!item) return; // if item gets deleted in UseItem then item becomes null here
		// if we are using a bandage from inventory, inform analytics.
		//SCR_ConsumableItemComponent consumableComp = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
		//if (consumableComp && consumableComp.GetConsumableType() == SCR_EConsumableType.BANDAGE && context == SCR_EUseContext.FROM_INVENTORY)
		//	SCR_AnalyticsApplication.GetInstance().UseHealingFromInventory();
	}

 }
