sealed class RL_ShopUtils
{
	
	
	// Cache management
	private static ref map<ResourceName, ref UIInfo> m_itemInfoCache = new map<ResourceName, ref UIInfo>();
	private static ref map<ResourceName, ref Managed> m_vehicleInfoCache = new map<ResourceName, ref Managed>();
	// ENTITY AND PREFAB UTILITIES
	
	//! Retrieves the root prefab resource name from an entity
	static ResourceName ExtractEntityPrefabName(IEntity targetEntity)
	{
		if (!targetEntity)
			return string.Empty;
		
		EntityPrefabData prefabData = targetEntity.GetPrefabData();
		if (!prefabData)
			return string.Empty;
			
		ResourceName foundPrefabName;
		BaseContainer currentPrefab = prefabData.GetPrefab();
		
		while (foundPrefabName.IsEmpty() && currentPrefab)
		{
			//Print("[ShopUtils] ExtractEntityPrefabName while loop");
			foundPrefabName = currentPrefab.GetResourceName();
			currentPrefab = currentPrefab.GetAncestor();
		}
		
		return foundPrefabName;
	}
	
	//! Generic method to extract component data from entity source
	static BaseContainer ExtractComponentData(IEntitySource entitySource, typename componentType, string attributePath)
	{
		if (!entitySource)
			return null;
			
		int componentCount = entitySource.GetComponentCount();
		for (int componentIndex = 0; componentIndex < componentCount; componentIndex++)
		{
			//Print("[ShopUtils] ExtractComponentData for loop");
			IEntityComponentSource componentSource = entitySource.GetComponent(componentIndex);
			if (!componentSource)
				continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(componentType))
				continue;
			
			BaseContainer attributesContainer = componentSource.GetObject("Attributes");
			if (attributesContainer)
			{
				BaseContainer targetContainer = attributesContainer.GetObject(attributePath);
				if (targetContainer)
					return targetContainer;
			}
		}
		
		return null;
	}
	
	//! Generic method to extract UI info from component
	private static BaseContainer ExtractUIInfoFromComponent(IEntitySource entitySource, typename componentType, string uiInfoPath)
	{
		if (!entitySource)
			return null;
			
		int componentCount = entitySource.GetComponentCount();
		for (int componentIndex = 0; componentIndex < componentCount; componentIndex++)
		{
			//Print("[ShopUtils] ExtractUIInfoFromComponent for loop");
			IEntityComponentSource componentSource = entitySource.GetComponent(componentIndex);
			if (!componentSource)
				continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(componentType))
				continue;
			
			BaseContainer uiInfoContainer = componentSource.GetObject(uiInfoPath);
			if (uiInfoContainer)
				return uiInfoContainer;
		}
		
		return null;
	}
	
	// UI INFO RETRIEVAL
	
	//! Retrieves cached or loads item UI information
	static UIInfo GetItemDisplayInfo(ResourceName prefabResource)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! GetItemDisplayInfo running server side");
		}
		UIInfo cachedInfo = m_itemInfoCache.Get(prefabResource);
		if (cachedInfo)
			return cachedInfo;
		
		Resource entityResource = Resource.Load(prefabResource);
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		
		if (entitySource)
		{
			BaseContainer itemDisplayContainer = ExtractComponentData(entitySource, InventoryItemComponent, "ItemDisplayName");
			if (itemDisplayContainer)
			{
				cachedInfo = UIInfo.Cast(BaseContainerTools.CreateInstanceFromContainer(itemDisplayContainer));
			}
		}
		
		m_itemInfoCache.Set(prefabResource, cachedInfo);
		return cachedInfo;
	}
	
	//! Retrieves cached or loads vehicle UI information
	static Managed GetVehicleDisplayInfo(ResourceName prefabResource)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! GetVehicleDisplayInfo running server side");
		}
		Managed cachedInfo = m_vehicleInfoCache.Get(prefabResource);
		if (cachedInfo)
			return cachedInfo;
		
		Resource entityResource = Resource.Load(prefabResource);
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		
		if (entitySource)
		{
			BaseContainer vehicleUIContainer = ExtractUIInfoFromComponent(entitySource, SCR_EditableVehicleComponent, "m_UIInfo");
			if (vehicleUIContainer)
			{
				cachedInfo = BaseContainerTools.CreateInstanceFromContainer(vehicleUIContainer);
			}
		}
		
		m_vehicleInfoCache.Set(prefabResource, cachedInfo);
		return cachedInfo;
	}
	
	//! Gets display name for any prefab (vehicle or item)
	static string GetEntityDisplayName(ResourceName prefabResource)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! GetEntityDisplayName running server side");
		}
		// Try vehicle info first
		Managed vehicleDisplayInfo = GetVehicleDisplayInfo(prefabResource);
		
		UIInfo standardVehicleInfo = UIInfo.Cast(vehicleDisplayInfo);
		if (standardVehicleInfo)
			return standardVehicleInfo.GetName();
		
		SCR_EditableEntityUIInfo editableVehicleInfo = SCR_EditableEntityUIInfo.Cast(vehicleDisplayInfo);
		if (editableVehicleInfo)
			return editableVehicleInfo.GetName();
		
		// Fallback to item info
		UIInfo itemDisplayInfo = GetItemDisplayInfo(prefabResource);
		if (itemDisplayInfo)
			return itemDisplayInfo.GetName();
		
		// Return prefab name as last resort
		return prefabResource;
	}
	
	static string GetEntityDescription(ResourceName prefabResource)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! GetEntityDescription running server side");
		}
		Managed vehicleDisplayInfo = GetVehicleDisplayInfo(prefabResource);
		
		UIInfo standardVehicleInfo = UIInfo.Cast(vehicleDisplayInfo);
		if (standardVehicleInfo)
			return standardVehicleInfo.GetDescription();
		
		SCR_EditableEntityUIInfo editableVehicleInfo = SCR_EditableEntityUIInfo.Cast(vehicleDisplayInfo);
		if (editableVehicleInfo)
			return editableVehicleInfo.GetDescription();
		
		UIInfo itemDisplayInfo = GetItemDisplayInfo(prefabResource);
		if (itemDisplayInfo)
			return itemDisplayInfo.GetDescription();
		
		return string.Empty;
	}
	
	static float CalculatePopFactor(int currentPlayers, int popThreshold, float popMinFactor)
	{
		if (popMinFactor >= 1.0) return 1.0;
		if (popThreshold <= 0) return 1.0;
		float popRatio = currentPlayers / (float)popThreshold;
		return Math.Clamp(popRatio, popMinFactor, 1.0);
	}
	
	static float CalculatePoliceFactor(int currentPolice, int policeThreshold, float policeMinFactor, float policeMaxFactor)
	{
		if (policeMinFactor >= 1.0 && policeMaxFactor <= 1.0)
			return 1.0;
		if (policeThreshold <= 0) return 1.0;
		
		float policeRatio = currentPolice / (float)policeThreshold;
		
		if (policeRatio <= 1.0)
		{
			return policeMinFactor + (1.0 - policeMinFactor) * policeRatio;
		}
		else
		{
			float bonusRatio = Math.Min(1.0, policeRatio - 1.0);
			return 1.0 + (policeMaxFactor - 1.0) * bonusRatio;
		}
	}
	
	static int CalculateDynamicSellPrice(RL_BaseShopItem shopItem, int currentPlayers, int currentPolice)
	{
		if (!shopItem) return 0;
		
		int baseSellPrice = shopItem.GetSellPrice();
		if (baseSellPrice <= 0) return 0;
		
		float supplyFactor = shopItem.GetSupplyFactor();
		float popFactor = CalculatePopFactor(currentPlayers, shopItem.GetPopThreshold(), shopItem.GetPopMinFactor());
		float policeFactor = CalculatePoliceFactor(currentPolice, shopItem.GetPoliceThreshold(), shopItem.GetPoliceMinFactor(), shopItem.GetPoliceMaxFactor());
		
		float combinedFactor = supplyFactor * popFactor * policeFactor;
		int finalPrice = Math.Round(baseSellPrice * combinedFactor);
		
		return finalPrice;
	}

	static int GetCurrentPlayerCount()
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return 128;
		return playerManager.GetPlayerCount();
	}
	
	// DRUG PRICE CALCULATION
	
	static float CalculateQualityAdjustedPrice(float basePrice, IEntity itemEntity)
	{
		if (!itemEntity)
			return basePrice;
		
		RL_DrugComponent drugComponent = RL_Comp<RL_DrugComponent>.Find(itemEntity);
		if (!drugComponent)
			return basePrice;
		
		float qualityMultiplier = 1.0 + drugComponent.GetQuality();
		return basePrice * qualityMultiplier;
	}
	protected static const int DRUG_QUALITY_BONUS_MIN_POLICE = 5;

	static int CalculateTotalQualityAdjustedSellPrice(SCR_ChimeraCharacter character, ResourceName prefab, int quantity, int baseSellPrice)
	{
		if (!character || character.IsDeleted() || quantity <= 0 || baseSellPrice <= 0)
			return 0;
		
		int ogTotal = (baseSellPrice * quantity);
		InventoryStorageManagerComponent inventoryManager = InventoryStorageManagerComponent.Cast(
			character.FindComponent(InventoryStorageManagerComponent)
		);
		if (!inventoryManager)
			return ogTotal;
		
		array<IEntity> prefabItems = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, prefab);
		if (!prefabItems || prefabItems.Count() == 0)
			return 0;
		
		int adjustedTotal = 0;
		int itemsToProcess = Math.Min(quantity, prefabItems.Count());
		
		for (int i = 0; i < itemsToProcess; i++)
		{
			//Print("[ShopUtils] CalculateTotalQualityAdjustedSellPrice for loop");
			adjustedTotal += CalculateQualityAdjustedPrice(baseSellPrice, prefabItems[i]);
		}

		if(adjustedTotal > ogTotal && RL_Utils.GetPoliceOnlineCount() < DRUG_QUALITY_BONUS_MIN_POLICE)
		{
			Print("CalculateTotalQualityAdjustedSellPrice, not enough police online, returning base price");
			if(character)
				character.Notify("Supply is high right now, no quality bonus added.", "DRUG DEALER", 5, RL_NotificationType.WARNING);
			return (baseSellPrice * quantity);
		}
		
		
		return adjustedTotal;
	}

	static bool ValidateMajorItem(SCR_ChimeraCharacter character, ResourceName prefab, int quantity, inout JsonSaveContext jsonData) {
		if (!prefab || prefab == string.Empty) return false;
		if (!character || character.IsDeleted() || quantity <= 0) return false;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;

		array<IEntity> prefabItems = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, prefab);
		if (!prefabItems || prefabItems.Count() == 0) return false;
		int i = 0;

		foreach (IEntity item : prefabItems) {
			i++;
			RL_BankMoneyComponent moneyComp = RL_Comp<RL_BankMoneyComponent>.Find(item);
			if (!moneyComp) return false;

			if (i > 1) {
				jsonData.WriteValue("moneyBagTs" + i, moneyComp.GetTimeStamp());
				jsonData.WriteValue("moneyBagGBCid" + i, moneyComp.GetGrabbedByCid());
				jsonData.WriteValue("moneyBagLocation" + i, moneyComp.GetLocation());
				jsonData.WriteValue("moneyBagDrawer" + i, moneyComp.GetDrawer());
				jsonData.WriteValue("moneyBagGBGid" + i, moneyComp.GetGrabbedByGangId());
			} else {
				jsonData.WriteValue("moneyBagTs", moneyComp.GetTimeStamp());
				jsonData.WriteValue("moneyBagGBCid", moneyComp.GetGrabbedByCid());
				jsonData.WriteValue("moneyBagLocation", moneyComp.GetLocation());
				jsonData.WriteValue("moneyBagDrawer", moneyComp.GetDrawer());
				jsonData.WriteValue("moneyBagGBGid", moneyComp.GetGrabbedByGangId());
			}

			if (moneyComp.GetTimeStamp() < 1793738666 || moneyComp.GetGrabbedByCid() <= 0 || moneyComp.GetLocation() == vector.Zero || moneyComp.GetDrawer() == string.Empty) return false;
		}

		return true;
	}

	// INVENTORY MANAGEMENT
	
	//! Automatically equips item to appropriate slot
	static bool AutoEquipItemToInventory(SCR_InventoryStorageManagerComponent inventoryManager, IEntity itemEntity)
	{
		if (!inventoryManager || !itemEntity)
			return false;
		
		EStoragePurpose targetPurpose = DetermineItemStoragePurpose(itemEntity);
		
		// Try specific purpose first
		bool itemInserted = inventoryManager.TryInsertItem(itemEntity, targetPurpose, null);
		
		// Fallback to any available slot
		if (!itemInserted)
			itemInserted = inventoryManager.TryInsertItem(itemEntity, EStoragePurpose.PURPOSE_ANY, null);
		
		return itemInserted;
	}
	
	//! Determines appropriate storage purpose for an item
	private static EStoragePurpose DetermineItemStoragePurpose(IEntity itemEntity)
	{
		if (itemEntity.FindComponent(WeaponComponent))
			return EStoragePurpose.PURPOSE_WEAPON_PROXY;
		
		if (itemEntity.FindComponent(BaseLoadoutClothComponent))
			return EStoragePurpose.PURPOSE_LOADOUT_PROXY;
		
		if (itemEntity.FindComponent(SCR_GadgetComponent))
			return EStoragePurpose.PURPOSE_GADGET_PROXY;
		
		return EStoragePurpose.PURPOSE_ANY;
	}
	
	// SPAWN VALIDATION
	
	static bool ValidateSpawnLocation(ResourceName prefabResource, EntitySpawnParams spawnParameters, vector positionOffset = vector.Zero)
	{
		if (!prefabResource || prefabResource.IsEmpty())
			return false;
		PrintFormat("ValidateSpawnLocation prefab=%1", prefabResource);
		// Adjust spawn position to surface height
		if (spawnParameters && spawnParameters.Transform)
		{
			vector targetPos = spawnParameters.Transform[3];
			float oldHeight = targetPos[1];
			BaseWorld world = GetGame().GetWorld();
			float height = world.GetSurfaceY(targetPos[0], targetPos[2]);
			//spawnParameters.Transform[3][1] = height;
			
			if (oldHeight != height)
			{
				PrintFormat("ValidateSpawnLocation adjusted height: %1 -> %2", oldHeight, height);
			}
		}

		vector transformMatrix[4];
		array<vector> entityBounds = GetOrCreateEntityBounds(prefabResource, spawnParameters);
		if (!entityBounds)
			return false;
		
		return PerformCollisionCheck(entityBounds, spawnParameters, positionOffset);
	}
	private static array<vector> GetOrCreateEntityBounds(ResourceName prefabResource, EntitySpawnParams spawnParameters)
	{
		array<vector> hardcodedBounds;
		
		// Check for HaulHogan
		if (prefabResource && (prefabResource.Contains("HaulHogan") || prefabResource.Contains("TowHogan")))
		{
			//Print("Using HaulHogan Bounds");
			hardcodedBounds = {
				Vector(-1.43606, -0.767732, -5.40648),
				Vector(1.4353, 2.87911, 5.37534)
			};
			return hardcodedBounds;
		}
		
		// Default bounds for other vehicles (S105 size)
		hardcodedBounds = {
			Vector(-0.944883, -0.868196, -2.23144),
			Vector(0.944884, 1.43971, 2.2079)
		};
		return hardcodedBounds;
	}
	
	//! Performs actual collision detection
	private static bool PerformCollisionCheck(array<vector> entityBounds, EntitySpawnParams spawnParameters, vector offset)
	{
		if (!spawnParameters)
			return false;
		
		TraceOBB collisionTrace = new TraceOBB();
		Math3D.MatrixIdentity3(collisionTrace.Mat);
		
		vector transformMatrix[4] = spawnParameters.Transform;
		
		collisionTrace.Mat[0] = transformMatrix[0];
		collisionTrace.Mat[1] = transformMatrix[1];
		collisionTrace.Mat[2] = transformMatrix[2];
		collisionTrace.Start = transformMatrix[3] + offset;
		collisionTrace.Flags = TraceFlags.ENTS;
		collisionTrace.LayerMask = EPhysicsLayerPresets.VehicleSimple;
		collisionTrace.Mins = entityBounds[0];
		collisionTrace.Maxs = entityBounds[1];


		GetGame().GetWorld().TracePosition(collisionTrace, null);

		if (collisionTrace.TraceEnt)
		{
			//Print("PerformCollisionCheck Detected Collision");
		
			return false;
		}
		//Print("PerformCollisionCheck Detected NO Collision");
		return true;
	}
	// WEAPON AND LOADOUT UTILITIES
	
	//! Gets weapon slot type in lowercase
	static string GetWeaponSlotType(BaseWeaponComponent weaponComponent) 
	{
		if (!weaponComponent)
			return string.Empty;
			
		string slotType = weaponComponent.GetWeaponSlotType();
		slotType.ToLower();
		return slotType;
	}
	
	//! Extracts loadout area type from inventory slot
	static bool ExtractLoadoutAreaType(InventoryStorageSlot inventorySlot, out typename areaType) 
	{
		LoadoutSlotInfo loadoutSlotInfo = LoadoutSlotInfo.Cast(inventorySlot);
		if (!loadoutSlotInfo)
			return false;
		
		LoadoutAreaType slotAreaType = loadoutSlotInfo.GetAreaType();
		if (!slotAreaType)
			return false;
		
		areaType = slotAreaType.Type();
		return true;
	}

	//! True when the character has no loadout slot of its own for this area, so an item for it only fits a
	//! garment's slot (hi-vis vest, badge, NVG, pouch). Worn garments add their slots to the character's loadout,
	//! owned by the garment's storage; those don't count, so the answer doesn't change with what is worn.
	static bool IsAttachmentArea(IEntity character, typename areaType)
	{
		if (!character || !areaType)
			return false;

		EquipedLoadoutStorageComponent loadout = EquipedLoadoutStorageComponent.Cast(character.FindComponent(EquipedLoadoutStorageComponent));
		if (!loadout)
			return false;

		array<ref LoadoutSlotInfo> slots = {};
		loadout.GetSlotsFromArea(areaType, slots);
		foreach (LoadoutSlotInfo slot : slots)
		{
			BaseInventoryStorageComponent storage = slot.GetStorage();
			if (storage && storage.GetOwner() == character)
				return false;
		}
		return true;
	}

	// CLOTHING MANAGEMENT
	
	//! Replaces clothing item on entity
	static void SwapEntityClothing(IEntity targetEntity, ResourceName clothingPrefab, bool useLocalSpawn = true)
	{
		if (!targetEntity || !clothingPrefab)
			return;

		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(targetEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return;

        IEntity newClothingEntity = CreateClothingEntity(clothingPrefab, targetEntity, useLocalSpawn);
        if (!newClothingEntity)
        	return;
        	
        BaseLoadoutClothComponent newClothingComponent = BaseLoadoutClothComponent.Cast(
        	newClothingEntity.FindComponent(BaseLoadoutClothComponent)
        );
        if (!newClothingComponent)
        	return;

        SCR_InventoryStorageManagerComponent entityInventory = SCR_InventoryStorageManagerComponent.Cast(
        	targetEntity.FindComponent(SCR_InventoryStorageManagerComponent)
        );
        if (!entityInventory)
        	return;
 
        LoadoutAreaType newAreaType = newClothingComponent.GetAreaType();
        if (!newAreaType)
        	return;
        
        // Remove existing clothing in same slot
        RemoveConflictingClothing(targetEntity, newAreaType.Type(), entityInventory);
        
        // Equip new clothing
        EquipClothingItem(targetEntity, newClothingEntity, useLocalSpawn, entityInventory);
	}
	
	//! Creates new clothing entity
	private static IEntity CreateClothingEntity(ResourceName clothingPrefab, IEntity targetEntity, bool useLocalSpawn)
	{
		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(targetEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return null;

		EntitySpawnParams spawnParameters();
		if (!targetEntity) return null;
        spawnParameters.Transform[3] = targetEntity.GetOrigin();
        
        if (useLocalSpawn) 
        {
			Resource clothingResource = Resource.Load(clothingPrefab);
			if(!clothingResource || !clothingResource.IsValid()) return null;
			return RL_Utils.SpawnEntityPrefabLocal(clothingResource, spawnParameters);
		} 
		else 
		{
			return RL_Utils.SpawnEntityPrefab(clothingPrefab, false, spawnParameters);
		}
	}
	
	//! Removes clothing that conflicts with new item
	private static void RemoveConflictingClothing(IEntity targetEntity, typename newClothingAreaType,
		SCR_InventoryStorageManagerComponent entityInventory)
	{
		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(targetEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return;

		array<IEntity> currentClothing = GetEntityClothing(targetEntity);
        foreach (IEntity clothingItem : currentClothing)
		{
            BaseLoadoutClothComponent clothingComponent = BaseLoadoutClothComponent.Cast(
            	clothingItem.FindComponent(BaseLoadoutClothComponent)
            );
            if (!clothingComponent)
                continue;

            LoadoutAreaType areaType = clothingComponent.GetAreaType();
            if (!areaType)
                continue;

            if (areaType.Type() == newClothingAreaType)
            {
				InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(clothingItem);
				if (itemComp)
				{
					InventoryStorageSlot parentSlot = itemComp.GetParentSlot();
					if (parentSlot)
					{
						BaseInventoryStorageComponent storage = parentSlot.GetStorage();
						if (storage)
							entityInventory.TryRemoveItemFromStorage(clothingItem, storage);
					}
				}
				RL_Utils.DeleteRplEntity(clothingItem, 0, "ClothingSwap");
                break;
            }
        }
	}
	
	private static void EquipClothingItem(IEntity targetEntity, IEntity clothingEntity, bool useLocalSpawn, 
		SCR_InventoryStorageManagerComponent entityInventory)
	{
		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(targetEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return;

		BaseLoadoutClothComponent clothingComponent = BaseLoadoutClothComponent.Cast(
			clothingEntity.FindComponent(BaseLoadoutClothComponent)
		);
		if (!clothingComponent || !clothingComponent.GetAreaType()) return;
		typename itemAreaType = clothingComponent.GetAreaType().Type();
		
		EquipedLoadoutStorageComponent loadoutStorage = EquipedLoadoutStorageComponent.Cast(
			targetEntity.FindComponent(EquipedLoadoutStorageComponent)
		);
		
		// A worn garment's slots show up here too; those items take the accessory path below so they go into
		// that garment, not wherever TryInsertItem finds room (it picked the backpack).
		if (loadoutStorage && !IsAttachmentArea(targetEntity, itemAreaType))
		{
			InventoryStorageSlot targetSlot = loadoutStorage.GetSlotFromArea(itemAreaType);
			if (targetSlot)
			{
				if (useLocalSpawn)
				{
					targetSlot.AttachEntity(clothingEntity);
				}
				else
				{
					entityInventory.TryInsertItem(clothingEntity);
				}
				return;
			}
		}
		
		IEntity parentClothing = FindParentClothingForAccessory(targetEntity, itemAreaType);
		if (parentClothing)
		{
			Print(string.Format("[RL_ShopUtils] Inserting accessory %1 into parent clothing", itemAreaType.ToString()));
			InsertAccessoryIntoClothing(parentClothing, clothingEntity, useLocalSpawn);
		}
		else
		{
			Print(string.Format("[RL_ShopUtils] WARNING: No parent clothing found for accessory %1", itemAreaType.ToString()));
			if (useLocalSpawn)
				SCR_EntityHelper.DeleteEntityAndChildren(clothingEntity);
			else
				RL_Utils.DeleteRplEntity(clothingEntity, 0, "ClothingEquipFail");
		}
	}
	
	static IEntity FindParentClothingForAccessory(IEntity targetEntity, typename accessoryAreaType)
	{
		array<IEntity> equippedClothing = GetEntityClothing(targetEntity);
		
		foreach (IEntity clothing : equippedClothing)
		{
			ResourceName clothingPrefab = ExtractEntityPrefabName(clothing);
			if (clothingPrefab.IsEmpty()) continue;
			array<typename> slotAreaTypes = {};
			if (GetClothingSlotAreaTypes(clothingPrefab, slotAreaTypes))
			{
				if (slotAreaTypes.Contains(accessoryAreaType))
					return clothing;
			}
			
			IEntity nestedParent = FindParentClothingForAccessoryRecursive(clothing, accessoryAreaType);
			if (nestedParent)
				return nestedParent;
		}
		
		return null;
	}
	
	private static IEntity FindParentClothingForAccessoryRecursive(IEntity parentClothing, typename accessoryAreaType)
	{
		BaseInventoryStorageComponent storage = GetClothingStorageAny(parentClothing);
		if (!storage) return null;
		
		array<IEntity> storedItems = {};
		storage.GetAll(storedItems);
		
	foreach (IEntity item : storedItems)
	{
		if (!item)
			continue;
		
		ResourceName itemPrefab = ExtractEntityPrefabName(item);
		if (itemPrefab.IsEmpty()) continue;
	
		array<typename> slotAreaTypes = {};
		if (GetClothingSlotAreaTypes(itemPrefab, slotAreaTypes))
		{
			if (slotAreaTypes.Contains(accessoryAreaType))
				return item;
		}
		
		IEntity nestedParent = FindParentClothingForAccessoryRecursive(item, accessoryAreaType);
		if (nestedParent)
			return nestedParent;
	}
		
		return null;
	}
	
	//! Retrieves all clothing items from entity
	static array<IEntity> GetEntityClothing(IEntity targetEntity)
    {
        array<IEntity> clothingItems();
        
        if (!targetEntity)
        	return clothingItems;
        	
        EquipedLoadoutStorageComponent loadoutStorage = EquipedLoadoutStorageComponent.Cast(
        	targetEntity.FindComponent(EquipedLoadoutStorageComponent)
        );
        if (!loadoutStorage)
            return clothingItems;
        
        int totalSlots = loadoutStorage.GetSlotsCount();
        for (int slotIndex = 0; slotIndex < totalSlots; slotIndex++)
        {
			//Print("[ShopUtils] GetEntityClothing for loop");
            InventoryStorageSlot currentSlot = loadoutStorage.GetSlot(slotIndex);
            if (!currentSlot)
                continue;
            
            IEntity attachedEntity = currentSlot.GetAttachedEntity();
            if (!attachedEntity)
                continue;
            
            if (!attachedEntity.FindComponent(BaseLoadoutClothComponent))
                continue;

            clothingItems.Insert(attachedEntity);
        }
        
        return clothingItems;
    }
	static void RemoveAllClothing(IEntity playerEntity)
	{
		if (!playerEntity) return;
		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(playerEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return;

		SCR_InventoryStorageManagerComponent entityInventory = SCR_InventoryStorageManagerComponent.Cast(
        	playerEntity.FindComponent(SCR_InventoryStorageManagerComponent)
        );
        if (!entityInventory)
        	return;
		
		EquipedLoadoutStorageComponent loadoutStorage = EquipedLoadoutStorageComponent.Cast(
        	playerEntity.FindComponent(EquipedLoadoutStorageComponent)
        );
        if (!loadoutStorage)
            return;
        
        int totalSlots = loadoutStorage.GetSlotsCount();
        for (int slotIndex = 0; slotIndex < totalSlots; slotIndex++)
        {
			//Print("[ShopUtils] RemoveAllClothing for loop");
            InventoryStorageSlot currentSlot = loadoutStorage.GetSlot(slotIndex);
            if (!currentSlot)
                continue;
            
			
            IEntity attachedEntity = currentSlot.GetAttachedEntity();
            if (!attachedEntity)
                continue;
            
			Print("[DeleteDebug] RemoveAllClothing_1");SCR_EntityHelper.DeleteEntityAndChildren(attachedEntity);
        }
		/*
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if(!character || character.IsDeleted()) return;
		SCR_CharacterControllerComponent cc = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		
		IEntity leftItem = cc.GetAttachedGadgetAtLeftHandSlot();
		if(leftItem)
			Print("[DeleteDebug] RemoveAllClothing_2");SCR_EntityHelper.DeleteEntityAndChildren(leftItem);
		
		IEntity rightItem = cc.GetRightHandItem();
		if(rightItem)
			Print("[DeleteDebug] RemoveAllClothing_3");SCR_EntityHelper.DeleteEntityAndChildren(rightItem);
		*/
 
	}
	//! Gets clothing area type from prefab without spawning
	static bool GetClothingAreaType(ResourceName clothingPrefab, out typename areaType)
	{
		if (!clothingPrefab)
			return false;
		
		Resource entityResource = Resource.Load(clothingPrefab);
		if (!entityResource || !entityResource.IsValid())
			return false;
		
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource)
			return false;
		
		int componentCount = entitySource.GetComponentCount();
		for (int i = 0; i < componentCount; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (!componentSource)
				continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(BaseLoadoutClothComponent))
				continue;
			
			LoadoutAreaType loadoutAreaType;
			if (componentSource.Get("AreaType", loadoutAreaType) && loadoutAreaType)
			{
				areaType = loadoutAreaType.Type();
				return true;
			}
		}
		
		return false;
	}
	
	static bool GetClothingSlotAreaTypes(ResourceName clothingPrefab, out array<typename> outAreaTypes)
	{
		outAreaTypes = {};
		if (!clothingPrefab)
			return false;
		
		Resource entityResource = Resource.Load(clothingPrefab);
		if (!entityResource || !entityResource.IsValid())
			return false;
		
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource)
			return false;
		
		int componentCount = entitySource.GetComponentCount();
		for (int i = 0; i < componentCount; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (!componentSource)
				continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(BaseLoadoutClothComponent))
				continue;
			
			BaseContainerList slots = componentSource.GetObjectArray("Slots");
			if (!slots)
				continue;
			
			int slotCount = slots.Count();
			for (int j = 0; j < slotCount; j++)
			{
				BaseContainer slotContainer = slots.Get(j);
				if (!slotContainer)
					continue;
				
				LoadoutAreaType slotAreaType;
				if (slotContainer.Get("AreaType", slotAreaType) && slotAreaType)
					outAreaTypes.Insert(slotAreaType.Type());
			}
			
			return outAreaTypes.Count() > 0;
		}
		
		return false;
	}
	
	static ClothNodeStorageComponent GetClothingStorage(IEntity clothingEntity)
	{
		if (!clothingEntity)
			return null;
		
		return ClothNodeStorageComponent.Cast(clothingEntity.FindComponent(ClothNodeStorageComponent));
	}
	
	static BaseInventoryStorageComponent GetClothingStorageAny(IEntity clothingEntity)
	{
		if (!clothingEntity)
			return null;
		
		ClothNodeStorageComponent clothStorage = GetClothingStorage(clothingEntity);
		if (clothStorage)
			return clothStorage;
		
		return SCR_UniversalInventoryStorageComponent.Cast(
			clothingEntity.FindComponent(SCR_UniversalInventoryStorageComponent)
		);
	}
	
	static bool InsertAccessoryIntoClothing(IEntity clothingEntity, IEntity accessoryEntity, bool useLocalSpawn = true)
	{
		if (!clothingEntity || !accessoryEntity)
			return false;
		
		BaseInventoryStorageComponent storage = GetClothingStorageAny(clothingEntity);
		if (!storage)
		{
			Print("[RL_ShopUtils] InsertAccessoryIntoClothing: No storage found on clothing");
			return false;
		}
		
		if (useLocalSpawn)
		{
			InventoryStorageSlot slot = storage.FindSuitableSlotForItem(accessoryEntity);
			if (slot)
			{
				slot.AttachEntity(accessoryEntity);
				return true;
			}
			
			int slotCount = storage.GetSlotsCount();
			for (int i = 0; i < slotCount; i++)
			{
				InventoryStorageSlot testSlot = storage.GetSlot(i);
				if (testSlot && !testSlot.GetAttachedEntity())
				{
					testSlot.AttachEntity(accessoryEntity);
					return true;
				}
			}
			
			Print("[RL_ShopUtils] InsertAccessoryIntoClothing: No suitable slot found");
			return false;
		}
		else
		{
			InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(clothingEntity);
			if (storageManager)
				return storageManager.TryInsertItemInStorage(accessoryEntity, storage);
			
			return false;
		}
	}
	
	static IEntity FindAccessoryInClothing(IEntity clothingEntity, typename accessoryAreaType)
	{
		if (!clothingEntity)
			return null;
		
		BaseInventoryStorageComponent storage = GetClothingStorageAny(clothingEntity);
		if (!storage)
			return null;
		
		int slotCount = storage.GetSlotsCount();
		for (int i = 0; i < slotCount; i++)
		{
			InventoryStorageSlot slot = storage.GetSlot(i);
			if (!slot)
				continue;
			
			IEntity item = slot.GetAttachedEntity();
			if (!item)
				continue;
			
			typename itemAreaType;
			if (GetClothingAreaType(ExtractEntityPrefabName(item), itemAreaType))
			{
				if (itemAreaType == accessoryAreaType)
					return item;
			}
		}
		
	array<IEntity> storedItems = {};
	storage.GetAll(storedItems);
	
	foreach (IEntity item : storedItems)
	{
		if (!item)
			continue;
		
		typename itemAreaType;
		if (GetClothingAreaType(ExtractEntityPrefabName(item), itemAreaType))
		{
			if (itemAreaType == accessoryAreaType)
				return item;
		}
	}
	
	return null;
	}
	
	static bool RemoveAccessoryFromClothing(IEntity clothingEntity, typename accessoryAreaType, bool useLocalSpawn = true)
	{
		SCR_ChimeraCharacter character = RL_Comp<SCR_ChimeraCharacter>.Find(clothingEntity);
     	if (character && character.GetCharacterId() != "-1" && !Replication.IsServer()) return false;

		IEntity accessory = FindAccessoryInClothing(clothingEntity, accessoryAreaType);
		if (!accessory)
			return false;
		
		if (useLocalSpawn)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(accessory);
			return true;
		}
		else
		{
			InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(clothingEntity);
			if (storageManager)
			{
				InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(accessory);
				if (itemComp)
				{
					InventoryStorageSlot parentSlot = itemComp.GetParentSlot();
					if (parentSlot)
					{
						BaseInventoryStorageComponent storage = parentSlot.GetStorage();
						if (storage)
							storageManager.TryRemoveItemFromStorage(accessory, storage);
					}
				}
				RL_Utils.DeleteRplEntity(accessory, 0, "AccessorySwap");
				return true;
			}
		}
		
		return false;
	}
	
	static bool IsAccessorySlotOccupied(IEntity clothingEntity, typename accessoryAreaType)
	{
		return FindAccessoryInClothing(clothingEntity, accessoryAreaType) != null;
	}

	// probably a method in base game  to do this?
	static bool IsItemInAreaSlot(IEntity character, typename areaType)
	{
		array<IEntity> clothing = GetEntityClothing(character);
		foreach (IEntity clothingItem : clothing)
		{
			BaseInventoryStorageComponent storage = GetClothingStorageAny(clothingItem);
			if (!storage) continue;

			int slotCount = storage.GetSlotsCount();
			for (int i = 0; i < slotCount; i++)
			{
				InventoryStorageSlot slot = storage.GetSlot(i);
				if (!slot || !slot.GetAttachedEntity()) continue;

				typename slotAreaType;
				if (ExtractLoadoutAreaType(slot, slotAreaType) && slotAreaType == areaType)
					return true;
			}
		}
		return false;
	}
	
	static void GetWeaponCompatibilityData(ResourceName weaponPrefab, out array<typename> outMagazineWellTypes, out array<typename> outAttachmentTypes)
	{
		outMagazineWellTypes = {};
		outAttachmentTypes = {};
		if (!weaponPrefab) return;
		
		Resource entityResource = Resource.Load(weaponPrefab);
		if (!entityResource || !entityResource.IsValid()) return;
		
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource) return;
		
		int componentCount = entitySource.GetComponentCount();
		for (int i = 0; i < componentCount; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (!componentSource) continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass) continue;
			
			if (componentClass.IsInherited(WeaponComponent))
			{
				BaseContainerList subComponents = componentSource.GetObjectArray("components");
				if (subComponents)
				{
					int subCount = subComponents.Count();
					for (int j = 0; j < subCount; j++)
					{
						BaseContainer subComp = subComponents.Get(j);
						if (!subComp) continue;
						typename subClass = subComp.GetClassName().ToType();
						if (!subClass) continue;
						
						if (subClass.IsInherited(BaseMuzzleComponent))
						{
							BaseMagazineWell magWell;
							if (subComp.Get("MagazineWell", magWell) && magWell)
							{
								typename magWellType = magWell.Type();
								if (magWellType && !outMagazineWellTypes.Contains(magWellType))
									outMagazineWellTypes.Insert(magWellType);
							}
							
							BaseContainerList muzzleSubComponents = subComp.GetObjectArray("components");
							if (muzzleSubComponents)
							{
								int muzzleSubCount = muzzleSubComponents.Count();
								for (int k = 0; k < muzzleSubCount; k++)
								{
									BaseContainer muzzleSubComp = muzzleSubComponents.Get(k);
									if (!muzzleSubComp) continue;
									typename muzzleSubClass = muzzleSubComp.GetClassName().ToType();
									if (!muzzleSubClass) continue;
									
									if (muzzleSubClass.IsInherited(AttachmentSlotComponent))
									{
										BaseAttachmentType muzzleAttachType;
										if (muzzleSubComp.Get("AttachmentType", muzzleAttachType) && muzzleAttachType)
										{
											typename muzzleAttachmentType = muzzleAttachType.Type();
											if (muzzleAttachmentType && !outAttachmentTypes.Contains(muzzleAttachmentType))
												outAttachmentTypes.Insert(muzzleAttachmentType);
										}
									}
								}
							}
						}
						
						if (subClass.IsInherited(AttachmentSlotComponent))
						{
							BaseAttachmentType attachType;
							if (subComp.Get("AttachmentType", attachType) && attachType)
							{
								typename attachmentType = attachType.Type();
								if (attachmentType && !outAttachmentTypes.Contains(attachmentType))
									outAttachmentTypes.Insert(attachmentType);
							}
						}
					}
				}
			}
			
			if (componentClass.IsInherited(BaseMuzzleComponent))
			{
				BaseMagazineWell magWell;
				if (componentSource.Get("MagazineWell", magWell) && magWell)
				{
					typename magWellType = magWell.Type();
					if (magWellType && !outMagazineWellTypes.Contains(magWellType))
						outMagazineWellTypes.Insert(magWellType);
				}
			}
			
			if (componentClass.IsInherited(AttachmentSlotComponent))
			{
				BaseAttachmentType attachType;
				if (componentSource.Get("AttachmentType", attachType) && attachType)
				{
					typename attachmentType = attachType.Type();
					if (attachmentType && !outAttachmentTypes.Contains(attachmentType))
						outAttachmentTypes.Insert(attachmentType);
				}
			}
		}
	}
	
	static bool GetMagazineWellType(ResourceName magazinePrefab, out typename outMagazineWellType)
	{
		outMagazineWellType = typename.Empty;
		if (!magazinePrefab) return false;
		
		Resource entityResource = Resource.Load(magazinePrefab);
		if (!entityResource || !entityResource.IsValid()) return false;
		
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource) return false;
		
		int componentCount = entitySource.GetComponentCount();
		for (int i = 0; i < componentCount; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (!componentSource) continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(BaseMagazineComponent)) continue;
			
			BaseMagazineWell magWell;
			if (componentSource.Get("MagazineWell", magWell) && magWell)
			{
				outMagazineWellType = magWell.Type();
				return true;
			}
		}
		
		return false;
	}
	
	static bool GetAttachmentType(ResourceName attachmentPrefab, out typename outAttachmentType)
	{
		outAttachmentType = typename.Empty;
		if (!attachmentPrefab) return false;
		
		Resource entityResource = Resource.Load(attachmentPrefab);
		if (!entityResource || !entityResource.IsValid()) return false;
		
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource) return false;
		
		int componentCount = entitySource.GetComponentCount();
		for (int i = 0; i < componentCount; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (!componentSource) continue;
			
			typename componentClass = componentSource.GetClassName().ToType();
			if (!componentClass || !componentClass.IsInherited(InventoryItemComponent)) continue;
			
			BaseContainer attributesContainer = componentSource.GetObject("Attributes");
			if (!attributesContainer) continue;
			
			BaseContainerList customAttributes = attributesContainer.GetObjectArray("CustomAttributes");
			if (!customAttributes) continue;
			
			int attrCount = customAttributes.Count();
			for (int j = 0; j < attrCount; j++)
			{
				BaseContainer attrContainer = customAttributes.Get(j);
				if (!attrContainer) continue;
				
				typename attrClass = attrContainer.GetClassName().ToType();
				if (!attrClass || !attrClass.IsInherited(WeaponAttachmentAttributes)) continue;
				
				BaseAttachmentType attachType;
				if (attrContainer.Get("AttachmentType", attachType) && attachType)
				{
					outAttachmentType = attachType.Type();
					return true;
				}
			}
		}
		
		return false;
	}
	
	static RL_BaseShopItem GetShopItemFromCache(SCR_ChimeraCharacter character, int shopId, int shopItemId, string shopType)
	{
		if(!character || character.IsDeleted()) return null;
		string shopCache = character.GetShopCache(shopId, shopType);
		if(shopCache == "")
		{
			Print("[RL_ShopUtils] GetShopItemFromCache, Empty shop cache");
			return null;
		}
		if(shopItemId < 1) return null;
		RL_BaseShopArray castedResults = new RL_BaseShopArray();
		castedResults.ExpandFromRAW(shopCache);
		if(!castedResults || !castedResults.data) return null;
		array<ref RL_BaseShopItem> shopData = castedResults.data;
		if(!shopData || shopData.Count() < 1) return null;
		foreach (RL_BaseShopItem shopItem : shopData)
        {
			if(shopItem && shopItem.GetId() == shopItemId)
				return shopItem;
		}
		return null;
	}
}