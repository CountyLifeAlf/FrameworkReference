sealed modded class EPF_PersistenceComponent
{
	protected int m_bLessTracking = false;

	[Attribute(defvalue: "0", desc: "")]
	bool m_bTrackLessMoves;

	protected string m_sSpawnSrcType = string.Empty;
	protected int m_iSpawnSrcId = 0;
	protected string m_sDeletionSrcType = string.Empty;
	protected static ref map<string, IEntity> s_mDupeRegistry;

	void SetSpawnSource(string srcType, int srcId)
	{
		//Print("SetSpawnSource "+srcType);
		m_sSpawnSrcType = srcType;
		m_iSpawnSrcId = srcId;
	}
	void SetDeletionSource(string dstType)
	{
		m_sDeletionSrcType = dstType;
	}
	
	static bool DupeRegistryRegister(string persistentId, IEntity entity)
	{
		if (!persistentId || persistentId.Length() < 36 || !entity)
			return false;
		
		if (!s_mDupeRegistry)
			s_mDupeRegistry = new map<string, IEntity>();
		
		IEntity existing;
		if (s_mDupeRegistry.Find(persistentId, existing))
		{
			if (!existing || existing.IsDeleted())
			{
				s_mDupeRegistry.Set(persistentId, entity);
				return false;
			}
			
			if (existing != entity)
				return true;
		}
		
		s_mDupeRegistry.Set(persistentId, entity);
		return false;
	}
	
	static void DupeRegistryUnregister(string persistentId, IEntity entity)
	{
		if (!s_mDupeRegistry || !persistentId)
			return;
		
		IEntity existing;
		if (s_mDupeRegistry.Find(persistentId, existing))
		{
			if (existing == entity || !existing || existing.IsDeleted())
				s_mDupeRegistry.Remove(persistentId);
		}
	}
	
	protected void DeleteDuplicateEntity(RL_StorageBox_Entity parentStorageBox = null)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;
		Print("[DeleteDuplicateEntity] " + owner);
		
		string prefabGUID = "UNKNOWN";
		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(owner);
		if (prefab)
			prefabGUID = EPF_Utils.GetPrefabGUID(prefab);
		
		SetDeletionSource("dupe_deleted");
		
		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(owner);
		if (storageManager)
		{
			storageManager.TryDeleteItem(owner);
		}
		else
		{
			SCR_EntityHelper.DeleteEntityAndChildren(owner);
		}
		
		if (parentStorageBox && !parentStorageBox.IsDeleted() && parentStorageBox.GetOwnerId())
		{
			int storageOwner = parentStorageBox.GetOwnerId().ToInt();
			string storageType = parentStorageBox.GetStorageType();
			if (storageOwner > 0 && storageType != "")
				SaveStorageAfterMove(parentStorageBox, storageOwner, storageType);
		}
	}
	
	// Add buffering for detecting multi-step moves
	protected InventoryStorageSlot m_pendingOldSlot;
	protected InventoryStorageSlot m_pendingNewSlot;
	protected ref ScriptCallQueue m_moveBuffer;
	
    override protected void OnParentSlotChanged(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		//DEBUG
		/*
		IEntity itemMoved = GetOwner();
		if(itemMoved)
		{
			string prefabGUID = "UNKNOWN";
			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(itemMoved);
			if(prefab) prefabGUID = EPF_Utils.GetPrefabGUID(prefab);
			PrintFormat("[SpawnDebug] guid=%1 pos=%2", prefabGUID, itemMoved.GetOrigin());
			
		}
		*/
		//END DEBUG
		if (oldSlot)
			OnParentRemoved(oldSlot);

		if (newSlot)
			OnParentAdded(newSlot);


		if (GetGame().InPlayMode() && Replication.IsServer())
			BufferItemMove(oldSlot, newSlot);
    }
	
	// Buffer multi step moves bc when you move stuff sometimes it goes slot -> null -> slot
	protected void BufferItemMove(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		// Cancel any pending delayed log
		if (m_moveBuffer)
		{
			m_moveBuffer.Remove(LogBufferedMove);
			m_moveBuffer = null;
		}
		
		// Check if this is a continuation of a previous move
		if (m_pendingOldSlot && !oldSlot && newSlot)
		{
			// Log the complete transfer directly
			LogItemMove(m_pendingOldSlot, newSlot);
			m_pendingOldSlot = null;
			m_pendingNewSlot = null;
			return;
		}
		
		// If moving from a real slot to null, buffer it
		if (oldSlot && !newSlot)
		{
			m_pendingOldSlot = oldSlot;
			m_pendingNewSlot = newSlot;
			
			// Set a small delay to see if there's a follow up move
			m_moveBuffer = GetGame().GetCallqueue();
			m_moveBuffer.CallLater(LogBufferedMove, 50);
			return;
		}
		
		// For all other cases, log immediately
		LogItemMove(oldSlot, newSlot);
		m_pendingOldSlot = null;
		m_pendingNewSlot = null;
	}
	
	protected void LogItemMove(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		IEntity itemMoved = GetOwner();
		if(!itemMoved) return;
		IEntity oldSlotOwner = GetSlotOwner(oldSlot);
		IEntity newSlotOwner = GetSlotOwner(newSlot);

		// Log the main item move
		FinishLogItemMove(oldSlot, newSlot, oldSlotOwner, newSlotOwner);
		
		// Check if the moved item has storage and log sub items
		BaseInventoryStorageComponent storage = RL_Comp<BaseInventoryStorageComponent>.Find(itemMoved);
		if (storage)
		{
			array<IEntity> storageItems = {};
			storage.GetAll(storageItems);
			
			foreach (IEntity subItem : storageItems)
			{
				EPF_PersistenceComponent subItemPersistence = RL_Comp<EPF_PersistenceComponent>.Find(subItem);
				if (subItemPersistence)
				{
					subItemPersistence.FinishLogItemMove(oldSlot, newSlot, oldSlotOwner, newSlotOwner);
				}
			}
		}
	}
	
	protected void LogBufferedMove()
	{
		// Log the buffered move if no other move occured
		if (m_pendingOldSlot || m_pendingNewSlot)
		{
			LogItemMove(m_pendingOldSlot, m_pendingNewSlot);
		}
		
		m_pendingOldSlot = null;
		m_pendingNewSlot = null;
		m_moveBuffer = null;
	}
	
	protected void CheckItemMove(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		//PrintFormat("OnParentSlotChanged %1 oldslot %2 newslot %3", GetOwner(), oldSlot, newSlot);
		//IEntity itemMoved = GetOwner();
		IEntity oldSlotOwner = GetSlotOwner(oldSlot);
		IEntity newSlotOwner = GetSlotOwner(newSlot);
		FinishLogItemMove(oldSlot, newSlot, oldSlotOwner, newSlotOwner);
	}
	protected void FinishLogItemMove(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot, IEntity oldSlotOwner, IEntity newSlotOwner, bool deleted = false)
	{
		if (!Replication.IsServer()) return;
		IEntity itemMoved = GetOwner();
		if(!itemMoved) return;
		//PrintFormat("Owners oldslot %1 newslot %2", oldSlotOwner, newSlotOwner);


		JsonSaveContext jsonData = new JsonSaveContext();

		// General info
		string item_id = EPF_PersistenceComponent.GetPersistentId(itemMoved);
		if (!deleted && item_id && item_id.Length() >= 36)
		{
			if (DupeRegistryRegister(item_id, itemMoved))
			{
				RL_StorageBox_Entity dupeStorageBox = RL_StorageBox_Entity.Cast(oldSlotOwner);
				if (!dupeStorageBox)
					dupeStorageBox = RL_StorageBox_Entity.Cast(newSlotOwner);
				GetGame().GetCallqueue().CallLater(DeleteDuplicateEntity, 100, false, dupeStorageBox);
				return;
			}
		}
		jsonData.WriteValue("item_id", item_id);
		
		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(itemMoved);
		jsonData.WriteValue("prefab", EPF_Utils.GetPrefabGUID(prefab));
		
		RL_StorageBox_Entity storageBox;
		Vehicle vehicle;
		string storageType;
		
		// Source info
		int srcId;
		string srcType;
		GetEntityInfo(oldSlotOwner, oldSlot, srcType, srcId, storageBox, storageType, vehicle);
		
		jsonData.WriteValue("src_type", srcType);
		if(srcId)
			jsonData.WriteValue("src_id", srcId);
		
		// Destination info
		int dstId;
		string dstType;
		
		GetEntityInfo(newSlotOwner, newSlot, dstType, dstId, storageBox, storageType, vehicle);
		
		
		if(deleted)
		{
			dstType = "deleted";
			if(m_sDeletionSrcType != string.Empty)
				dstType = m_sDeletionSrcType;
			m_sDeletionSrcType = string.Empty;
		}
		jsonData.WriteValue("dst_type", dstType);
		if(dstId)
			jsonData.WriteValue("dst_id", dstId);
		
		if(vehicle && dstType != "deleted")
		{
			SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(itemMoved);
			if(garbageSystem) garbageSystem.ResetLifetime(vehicle);
		}

		// ----- START SKIPS
		if(!item_id || item_id.Length() < 36) //dont track the characters with custom id
			return;
		
		if(srcType == "ground" && dstType == "ground") // spawning on ground
			return;

		if(!srcId && !dstId) //no src id
			return;

		if(srcType == "ground" && dstType == "character" && dstId == -1) //to uninit character
		{
			return;
		}
		if(srcType == "character" && dstType == "character" && srcId == dstId) // to another slot in same storage
			return;

		//If tracking paused on parent 
		if(oldSlotOwner) 
		{
			//Print("PARENT "+oldSlotOwner);
			EPF_PersistenceComponent parentPersistence = EPF_Component<EPF_PersistenceComponent>.Find(oldSlotOwner);
			if(parentPersistence)
			{
				EPF_EPersistenceFlags flags = parentPersistence.GetFlags();
				if(flags && EPF_BitFlags.CheckFlags(flags, EPF_EPersistenceFlags.PAUSE_TRACKING))
				{
					//Print("TRACKING PAUSED ON PARENT "+oldSlotOwner);
					return;
				}
			}
		}
		// ----- END SKIPS

		// Save storage
		if(storageBox && storageType && storageBox.GetOwnerId() && (srcType == "character" || dstType == "character"))
		{
			int storageOwner = storageBox.GetOwnerId().ToInt();
			if(!storageOwner ||storageOwner < 1) return;
			SaveStorageAfterMove(storageBox, storageOwner, storageType);
		}

		IEntity entityToUseForLocation = newSlotOwner;
		if(!entityToUseForLocation)
			entityToUseForLocation = oldSlotOwner;

		if(entityToUseForLocation) {
			//Print("[RL_PersistenceComponent] FinishLogItemMove GetOrigin");
			jsonData.WriteValue("location", entityToUseForLocation.GetOrigin().ToString());
		}
		
		jsonData.WriteValue("timestamp", System.GetUnixTime());
		string jsonString = jsonData.SaveToString();
		//PrintFormat("Item move JSON: %1", jsonString);

		RL_LogDbHelper logHelper = GetLogHelper();
		if(logHelper)
			logHelper.QueueItemMoveLog(jsonString);
	}
	RL_LogDbHelper GetLogHelper()
	{
		RL_LogDbHelper logHelper;
		
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(!eventManager) return null;
		return eventManager.GetLogHelper();
	}
	
	protected void GetEntityInfo(IEntity owner, InventoryStorageSlot slot, out string entityType, out int entityId, out RL_StorageBox_Entity storageBox, out string storageType, out Vehicle vehicle)
	{
		entityType = "ground";
		//entityId;
		//Print("SPAWN SRC"+m_sSpawnSrcType);
		if(m_sSpawnSrcType != string.Empty || m_iSpawnSrcId != 0)
		{
			//Print("NOT EMPTY SPAWN SRC"+m_sSpawnSrcType);
			if(m_sSpawnSrcType != string.Empty)
			{
				entityType = m_sSpawnSrcType;
				m_sSpawnSrcType = string.Empty;
			}
			if(m_iSpawnSrcId != 0)
			{
				entityId = m_iSpawnSrcId;
				m_iSpawnSrcId = 0;
			}
			return;
		}
		
		if (!owner)
			return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character)
		{
			entityType = "character";
			entityId = character.GetCharacterId().ToInt();
			return;
		}
		
		if (Vehicle.Cast(owner))
		{
			vehicle = Vehicle.Cast(owner);
			entityType = "vehicle";
			RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if(vehicleMgr)
			{
				entityId = vehicleMgr.GetGarageId();
			}
			return;
		}
		if (RL_StorageBox_Entity.Cast(owner))
		{
			storageBox = RL_StorageBox_Entity.Cast(owner);
			entityType = "storage";
			string storageOwner = storageBox.GetOwnerId();
			if(storageOwner && storageOwner != "")
				entityId = storageBox.GetOwnerId().ToInt();
			storageType = storageBox.GetStorageType();
			if(storageType && storageType != "")
				entityType = string.Format("%1_%2", storageType, entityType);
			
			storageBox = storageBox;
			return;
		}
		
	}
	protected IEntity GetSlotOwner(InventoryStorageSlot slot)
	{
		//Print("-------GET SLOT OWNER");
		if(!slot) return null;
		BaseInventoryStorageComponent storage = slot.GetStorage();
		//Print("STORAGE "+storage);
		if(!storage || !storage.GetOwner()) return null;
		InventoryStorageSlot parentSlot = storage.GetParentSlot();
		//Print("parentSlot "+parentSlot);
		if(parentSlot && parentSlot.GetStorage() && parentSlot.GetStorage().GetOwner())
		{
			//Print("GetStorage() "+parentSlot.GetStorage());
			//Print("GetStorage().GetOwner() "+parentSlot.GetStorage().GetOwner());
			return parentSlot.GetStorage().GetOwner();
		} else {
			//Print("else GetOwner() "+storage.GetOwner());
			return storage.GetOwner();
		}
		//Print("=================== END");
	}
	void LogDelete(IEntity owner)
	{
		//Print("LogDelete FLAGS "+m_eFlags);
		//if(EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PAUSE_TRACKING))
		//{
		//	Print("Paused");
		//}
		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(owner);
		if(invManager && invManager.GetOwner())
			FinishLogItemMove(null, null, invManager.GetOwner(), null, true);
	}
	//Just change to not protected
	override event void OnDelete(IEntity owner)
	{
		//PrintFormat("EPF_PersistenceComponent OnDelete %1", owner);
		if (owner && GetGame().InPlayMode() && Replication.IsServer())
		{
			GetGame().GetCallqueue().Remove(DeleteDuplicateEntity);
			LogDelete(owner);
			DupeRegistryUnregister(m_sId, owner);
		}
		if (!owner) return;

		if (m_mLastSaveData)
			m_mLastSaveData.Remove(this);

		// Clean up storages
		EPF_StorageChangeDetection.Cleanup(owner);

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager)
			return;

		persistenceManager.Unregister(this);

		if (persistenceManager.GetState() == EPF_EPersistenceManagerState.SHUTDOWN)
			return; // No root entity collection updates or self delete during shutdown where they will all be destroyed.
		
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(owner));
		if (m_sId && !EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PAUSE_TRACKING))
		{
			persistenceManager.UpdateRootEntityCollection(this, m_sId, false);
			if (settings&& settings.m_bSelfDelete)
				Delete();
		}
	}

	protected void SaveStorageAfterMove(IEntity storageBox, int entityId, string storageType)
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if(!gameMode) return;
		
		if(!storageBox)
		{
			Print("[StorageDebug] SaveStorageAfterMove no storage box!");
			return;
		}
		RplId storageRplId = EPF_NetworkUtils.GetRplId(storageBox);
		if(!storageRplId || !storageRplId.IsValid()) return;
		RL_StorageUtils.BufferSaveStorageBox(storageRplId, storageType);

		//RL_StorageUtils.SaveStorage(storageEntity, storageType);
	}

	override string GetPersistentId()
	{
		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager) return string.Empty;
		bool wasNew = !m_sId;
		if (!m_sId) m_sId = persistenceManager.Register(this);
		if (wasNew && m_sId && Replication.IsServer())
		{
			if (DupeRegistryRegister(m_sId, GetOwner()))
				GetGame().GetCallqueue().CallLater(DeleteDuplicateEntity, 200, false, null);
		}
		return m_sId;
	}

	override EPF_EntitySaveData Save(out EPF_EReadResult readResult = EPF_EReadResult.ERROR)
	{
		GetPersistentId(); // Make sure the id has been assigned

		m_iLastSaved = System.GetUnixTime();

		IEntity owner = GetOwner();
		if (!owner)
		{
			//Debug.Error("Failed to save entity, because it was already deleted.");
			return null;
		}
		
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(owner));
		if (!settings || !settings.m_tSaveDataType) return null;
		EPF_EntitySaveData saveData = EPF_EntitySaveData.Cast(settings.m_tSaveDataType.Spawn());
		
		if (saveData)
			readResult = saveData.ReadFrom(owner, settings.m_pSaveData);

		if (!readResult)
		{
			//Debug.Error(string.Format("Failed to persist world entity '%1'@%2. Save-data could not be read.", EPF_Utils.GetPrefabName(owner), owner.GetOrigin()));
			return null;
		}

		if (m_pOnAfterSave && saveData)
			m_pOnAfterSave.Invoke(this, saveData);

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager)
			return null;

		bool isPersistent = EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD);

		// Save root entities unless they are baked AND only have default values,
		// cause then we do not need the record to restore - as the ids will be
		// known through the name mapping table instead.
		bool wasPersisted = false;
		if (EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.ROOT) &&
			(!EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.BAKED) || readResult == EPF_EReadResult.OK))
		{
			// Check if the update is really needed
			EPF_EntitySaveData lastData;
			if (settings.m_bUseChangeTracker && m_mLastSaveData)
				lastData = m_mLastSaveData.Get(this);

			if (!isPersistent || !lastData || (saveData && !lastData.Equals(saveData)))
			{
				persistenceManager.AddOrUpdateAsync(saveData);
				EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD);
				wasPersisted = true;
			}
		}
		else if (isPersistent)
		{
			// Was previously saved as storage root but now is not anymore, so the toplevel db entry has to be deleted.
			// The save-data will be present inside the storage parent instead.
			// Remove immediately so that on e.g. a web driver there is no delete call coming for an id that was previously saved as child
			persistenceManager.RemoveAsync(settings.m_tSaveDataType, m_sId);
			EPF_BitFlags.ClearFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD);
		}

		if (settings.m_bUseChangeTracker && m_mLastSaveData && saveData)
			m_mLastSaveData.Set(this, saveData);

		Vehicle parentVehicle = Vehicle.Cast(owner.GetParent());
		Vehicle isVehicle = Vehicle.Cast(owner);
		if (isVehicle) {
			SCR_BaseCompartmentManagerComponent m_CompartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(isVehicle);
			if (m_CompartmentManager) {
	  			array<BaseCompartmentSlot> compartments = {};
				m_CompartmentManager.GetCompartments(compartments);
				if (compartments) {
					foreach (BaseCompartmentSlot compartment : compartments) {
						if (compartment) {
							SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(compartment.GetOccupant());
							if (character && !character.IsDeleted()) {
								EPF_PersistenceComponent epfComp = RL_Comp<EPF_PersistenceComponent>.Find(character);
								if (epfComp && System.GetUnixTime() > epfComp.GetLastSaved() + 2) epfComp.Save();
							}
						}
					}
				}
			}
		} else if (parentVehicle) {
			EPF_PersistenceComponent epfComp = RL_Comp<EPF_PersistenceComponent>.Find(parentVehicle);
			if (epfComp && System.GetUnixTime() > epfComp.GetLastSaved() + 2) epfComp.Save();
		}

		if (m_pOnAfterPersist && wasPersisted && saveData)
			m_pOnAfterPersist.Invoke(this, saveData);
		if (!saveData) return null;
		return saveData;
	}

	override bool Load(notnull EPF_EntitySaveData saveData, bool isRoot = true)
	{
		if (m_pOnBeforeLoad)
			m_pOnBeforeLoad.Invoke(this, saveData);

		if (isRoot)
		{
			// Restore information if this entity has its own root record in db to avoid unreferenced junk entries.
			EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD);
		}
		else
		{
			// Supress registration as root to reduce map interactions in manager when entity is added as child next call anyway.
			EPF_BitFlags.ClearFlags(m_eFlags, EPF_EPersistenceFlags.ROOT);
		}

		// Restore transform info relevant for baked entity record trimming
		if (EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.BAKED) &&
			saveData.m_pTransformation &&
			!saveData.m_pTransformation.IsDefault())
		{
			FlagAsMoved();
		}

		SetPersistentId(saveData.GetId());
		if (Replication.IsServer() && m_sId)
		{
			if (DupeRegistryRegister(m_sId, GetOwner()))
				GetGame().GetCallqueue().CallLater(DeleteDuplicateEntity, 500, false, null);
		}

		IEntity owner = GetOwner();
		if (!owner) return false;
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(owner));
		if (!settings || !settings.m_pSaveData) return false;
		EPF_EApplyResult applyResult = saveData.ApplyTo(owner, settings.m_pSaveData);
		if (applyResult == EPF_EApplyResult.ERROR)
		{
			//Debug.Error(string.Format("Failed to apply save-data '%1:%2' to entity.", saveData.Type().ToString(), saveData.GetId()));
			return true;
		}

		if (settings.m_bUseChangeTracker && m_mLastSaveData)
			m_mLastSaveData.Set(this, saveData);

		if (applyResult == EPF_EApplyResult.AWAIT_COMPLETION)
		{
			EPF_DeferredApplyResult.GetOnApplied(saveData).Insert(DeferredApplyCallback)
		}
		else
		{
			if (settings.m_bUpdateNavmesh)
				UpdateNavesh();

			if (m_pOnAfterLoad)
				m_pOnAfterLoad.Invoke(this, saveData);
		}

		return true;
	}

	override void Delete()
	{
		// Only attempt to delete if there is a chance it was already saved as own entity in db
		if (m_sId && EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD))
		{
			EPF_BitFlags.ClearFlags(m_eFlags, EPF_EPersistenceFlags.PERSISTENT_RECORD);
			EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
			if (!persistenceManager)
				return;

			if (persistenceManager.GetState() == EPF_EPersistenceManagerState.SHUTDOWN)
				return; // Do not RemoveAsync during shutdown - manager is being torn down

			IEntity owner = GetOwner();
			if (!owner) return;

			EPF_PersistenceComponentClass settings = EPF_ComponentData<EPF_PersistenceComponentClass>.Get(owner);
			if (!settings || !settings.m_tSaveDataType) return;
			persistenceManager.RemoveAsync(settings.m_tSaveDataType, m_sId);
		}

		m_sId = string.Empty;
		m_iLastSaved = 0;
	}

	override protected event void OnPostInit(IEntity owner)
	{
		if (Replication.IsServer() && RplSession.Mode() == RplMode.Dedicated) {
			Print("[PersistenceComponent] OnPostInit");
			string dumpstring = string.Empty;
			//Debug.DumpStack();
			Debug.DumpStack(dumpstring);

			if (!dumpstring.Contains("RL_Utils.c") && !dumpstring.Contains("RL_WebProxyDbDriverCallback.c") && !dumpstring.Contains("RL_RespawnComponent.c") && !dumpstring.Contains("RL_RespawnSystemComponent.c") && !dumpstring.Contains("RL_StorageHelper.c") && !dumpstring.Contains("LightningContextAction.c")) {
				BaseWorld world = GetGame().GetWorld();
				if (!world) return;

				float currentTime = world.GetWorldTime();
				//Print("[PersistenceComponent] ServerTime = " + currentTime);
				if (currentTime > 1000) {
					Print(dumpstring);
					Print("[PersistenceComponent] SUS SPAWN DELETING " + this);
					GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 1, false, owner);

					vector origin = owner.GetOrigin();
					m_nearbySusPlayers = new array<IEntity>;
					GetGame().GetWorld().QueryEntitiesBySphere(origin, 6, InsertSusPlayer, RL_Utils.FilterCharacters);

					if (m_nearbySusPlayers && m_nearbySusPlayers.Count() > 0) {
						foreach (IEntity player : m_nearbySusPlayers) {
							if (!player) continue;
							SCR_ChimeraCharacter susCharacter = SCR_ChimeraCharacter.Cast(player);
							if (!susCharacter) continue;
							Print("[PersistenceComponent] SUS SPAWN NEARBY PLAYER cid=" + susCharacter.GetCharacterId() + " uid=" + susCharacter.GetIdentityId() + " origin=" + origin);
						}
					}
				}
//			} else {
//				Print(dumpstring);
			}
		}

		// Persistence logic only runs on the server
		if (!EPF_PersistenceManager.IsPersistenceMaster() || !owner)
			return;
	
		// Avoid tracking anything in preload/preview world
		if (!ChimeraWorld.CastFrom(owner.GetWorld()) || (GetGame().GetWorld() != owner.GetWorld()))
			return;

		// Init and validate settings on shared class-class instance once
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(owner));
		if (!settings) return;

		// Items don't need autosave — they're saved as part of their parent (character/storage).
		// Keeping them in INTERVAL_SHUTDOWN causes crashes when they're briefly root entities
		// (spawned but not yet inserted into inventory) during an autosave tick.
		/*
		if (settings.m_eSaveType == EPF_ESaveType.INTERVAL_SHUTDOWN)
		{
			Print("[PersistenceComponent] m_eSaveType=INTERVAL_SHUTDOWN " + owner);
			InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(owner);
			if (itemComp)
				settings.m_eSaveType = EPF_ESaveType.SHUTDOWN;
		}
		*/
		if (!settings.m_tSaveDataType)
		{
			if (!settings.m_pSaveData || settings.m_pSaveData.Type() == EPF_EntitySaveDataClass || !settings.m_pSaveData.m_aComponents)
			{
				//Debug.Error(string.Format("Missing or invalid save-data type in persistence component on entity '%1'@%2. Entity will not be persisted!", EPF_Utils.GetPrefabName(owner), owner.GetOrigin()));
				return;
			}

			settings.m_tSaveDataType = EPF_Utils.TrimEnd(settings.m_pSaveData.ClassName(), 5).ToType();

			// Collect and validate component save data types
			array<typename> componentSaveDataTypes();
			componentSaveDataTypes.Reserve(settings.m_pSaveData.m_aComponents.Count());
			foreach (EPF_ComponentSaveDataClass componentSaveData : settings.m_pSaveData.m_aComponents)
			{
				if (!componentSaveData || !componentSaveData.m_bEnabled)
					continue;

				typename componentSaveDataType = componentSaveData.Type();

				if (!componentSaveDataType || componentSaveDataType == EPF_ComponentSaveDataClass)
				{
					//Debug.Error(string.Format("Invalid save-data type '%1' in persistence component on entity '%2'@%3. Associated component data will not be persisted!", componentSaveDataType, EPF_Utils.GetPrefabName(owner), owner.GetOrigin()));
					continue;
				}

				componentSaveDataTypes.Insert(componentSaveDataType);
			}

			// Re-order save data class-classes in attribute instance by inheritance
			array<ref EPF_ComponentSaveDataClass> sortedComponents();
			sortedComponents.Reserve(settings.m_pSaveData.m_aComponents.Count());
			foreach (typename componentType : EPF_Utils.SortTypenameHierarchy(componentSaveDataTypes))
			{
				if (!componentType) continue;
				foreach (EPF_ComponentSaveDataClass componentSaveData : settings.m_pSaveData.m_aComponents)
				{
					if (componentSaveData && componentSaveData.Type() == componentType) sortedComponents.Insert(componentSaveData);
				}
			}
			settings.m_pSaveData.m_aComponents = sortedComponents;

			if (settings.m_bUseChangeTracker && !m_mLastSaveData)
				m_mLastSaveData = new map<EPF_PersistenceComponent, ref EPF_EntitySaveData>();
		}

		if (settings.m_bStorageRoot)
			EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.ROOT);

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance(true);
		if (!persistenceManager) return;
		if (persistenceManager.GetState() < EPF_EPersistenceManagerState.SETUP)
			EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.BAKED);

		persistenceManager.EnqueueRegistration(this);

/*
		bool isChar = ChimeraCharacter.Cast(owner);
		bool isTurret = EPF_Component<TurretControllerComponent>.Find(owner);
		if (isChar || isTurret)
		{
			// Weapon/Turret selected flag
			EventHandlerManagerComponent eventHandler = EPF_Component<EventHandlerManagerComponent>.Find(owner);
			if (eventHandler)
				eventHandler.RegisterScriptHandler("OnWeaponChanged", this, OnWeaponChanged, delayed: false);
		}
		if (isChar)
		{
			// Gadget selected flag
			SCR_CharacterControllerComponent characterController = EPF_Component<SCR_CharacterControllerComponent>.Find(owner);
			characterController.m_OnGadgetStateChangedInvoker.Insert(OnGadgetStateChanged);
		}
*/
		// For vehicles we want to get notified when they encounter their first contact or start to be driven
		if (settings.m_pSaveData.m_bTrimDefaults && (owner.FindComponent(VehicleControllerComponent)))
		{
			SetEventMask(owner, EntityEvent.CONTACT);
			EventHandlerManagerComponent ev = EPF_Component<EventHandlerManagerComponent>.Find(owner);
			if (ev) ev.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
		}

		// TODO remove after https://feedback.bistudio.com/T172461 has been fixed
		IEntity parent = owner.GetParent();
		if (parent)
			OnAddedToParent(owner, parent);
	}

	protected ref array<IEntity> m_nearbySusPlayers = new array<IEntity>;

	protected bool InsertSusPlayer(IEntity ent) {
		if (ent && m_nearbySusPlayers) {
			m_nearbySusPlayers.Insert(ent);
			return true;
		}
		return false;
	}

	override event protected void OnAddedToParent(IEntity child, IEntity parent)
	{
		// Todo: On 0.9.9 use this event to subscribe to entity slots and and inventory item invoker, remove postinit + eoninit workaround
		if (!EPF_PersistenceManager.IsPersistenceMaster() || !child || !parent || child.IsDeleted() || parent.IsDeleted())
			return;

		// TODO: Replace with subscribe to all parent slots after https://feedback.bistudio.com/T171945 is added.

		// Delay by a frame so we can know the actual slots they are in
		if (parent.FindComponent(SlotManagerComponent) || parent.FindComponent(BaseSlotComponent))
			GetGame().GetCallqueue().Call(StupidHackUntil099PleaseEndMySuffering, child, parent);

		InventoryItemComponent invItem = EPF_Component<InventoryItemComponent>.Find(child);
		if (invItem)
			invItem.m_OnParentSlotChangedInvoker.Insert(OnParentSlotChanged);
	}

	//! TODO: Refactor this stupid system of parent detection in 0.9.9
	override protected void StupidHackUntil099PleaseEndMySuffering(IEntity child, IEntity parent)
	{
		if (!parent || !child)
			return; // Maybe parent got deleted by the time this invokes on next frame

		array<Managed> outComponents();
		parent.FindComponents(SlotManagerComponent, outComponents);
		foreach (Managed componentRef : outComponents)
		{
			SlotManagerComponent slotManager = SlotManagerComponent.Cast(componentRef);
			if (!slotManager) continue;
			array<EntitySlotInfo> outSlotInfos();
			slotManager.GetSlotInfos(outSlotInfos);
			foreach (EntitySlotInfo slotInfo : outSlotInfos)
			{
				if (slotInfo && child == slotInfo.GetAttachedEntity())
				{
					OnParentAdded(slotInfo);
					return;
				}
			}
		}
		parent.FindComponents(BaseSlotComponent, outComponents);
		foreach (Managed componentRef : outComponents)
		{
			BaseSlotComponent baseSlot = BaseSlotComponent.Cast(componentRef);
			if (baseSlot && child == baseSlot.GetAttachedEntity())
			{
				OnParentAdded(baseSlot.GetSlotInfo());
				return;
			}
		}
		/*
		// For weapons rely on EquipedWeaponStorageComponent
		parent.FindComponents(WeaponSlotComponent, outComponents);
		foreach (Managed componentRef : outComponents)
		{
			WeaponSlotComponent weaponSlot = WeaponSlotComponent.Cast(componentRef);
			if (child && child == weaponSlot.GetWeaponEntity())
			{
				OnParentAdded(null); // Don't have that info here.
				return;
			}
		}
		*/
	}

	override protected void OnParentAdded(EntitySlotInfo newSlot)
	{
		// TODO: Remove this hack in 0.9.9, only needed because we manually trigger OnAddedToParent from OnPostInit
		if (!EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.ROOT))
			return;

		IEntity owner = GetOwner();
		if (!newSlot || !owner || owner.IsDeleted()) return;
		IEntity parent = newSlot.GetOwner();
		if (parent && parent.IsDeleted()) return;

		EPF_BitFlags.ClearFlags(m_eFlags, EPF_EPersistenceFlags.ROOT);
		FlagAsMoved();

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager)
			return;

		InventoryStorageSlot newInvSlot = InventoryStorageSlot.Cast(newSlot);
		if (newInvSlot)
		{
			BaseInventoryStorageComponent storage = newInvSlot.GetStorage();
			if (storage)
			{
				if (EPF_Utils.IsInstanceAnyInherited(storage, {EquipedLoadoutStorageComponent, BaseEquipmentStorageComponent, BaseEquipedWeaponStorageComponent}))
					EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.WAS_EQUIPPED);

				EPF_PersistenceComponent parentPersistence = EPF_Component<EPF_PersistenceComponent>.Find(parent);
				if (persistenceManager.GetState() == EPF_EPersistenceManagerState.ACTIVE &&
					parentPersistence && EPF_BitFlags.CheckFlags(parentPersistence.GetFlags(), EPF_EPersistenceFlags.BAKED))
				{
					EPF_BakedStorageChange.OnAdded(this, newInvSlot);
				}
			}
		}

		if (m_sId && !EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PAUSE_TRACKING))
			persistenceManager.UpdateRootStatus(this, m_sId, EPF_ComponentData<EPF_PersistenceComponentClass>.Get(owner), false);
	}

	override protected void OnParentRemoved(EntitySlotInfo oldSlot)
	{
		// TODO: For 0.9.9 entity slot detach event subscribe should fire this removed event too.
		IEntity owner = GetOwner();
		if (!owner || !oldSlot) return;

		if (!EPF_PersistenceManager.IsPersistenceMaster() ||
			EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.ROOT)) //Must have been non root, avoid event for remove from stuff like generic organizer layer entity
			return;

		EPF_PersistenceComponentClass settings = EPF_ComponentData<EPF_PersistenceComponentClass>.Get(owner);
		if (!settings.m_bStorageRoot)
			return;

		EPF_BitFlags.SetFlags(m_eFlags, EPF_EPersistenceFlags.ROOT);
		FlagAsMoved();

		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		if (!persistenceManager)
			return;

		InventoryStorageSlot oldInvSlot = InventoryStorageSlot.Cast(oldSlot);
		if (oldInvSlot && persistenceManager.GetState() == EPF_EPersistenceManagerState.ACTIVE)
		{
			// Some inv slots have no storages sometimes e.g. clothing attachments, so ignore those.
			BaseInventoryStorageComponent storage = oldInvSlot.GetStorage();
			if (storage)
			{
				EPF_PersistenceComponent parentPersistence = EPF_Component<EPF_PersistenceComponent>.Find(oldInvSlot.GetOwner());
				if (parentPersistence && EPF_BitFlags.CheckFlags(parentPersistence.GetFlags(), EPF_EPersistenceFlags.BAKED))
				{
					EPF_BakedStorageChange.OnRemoved(this, oldInvSlot);
				}
				else
				{
					EPF_StorageChangeDetection.SetDirty(storage);
				}
			}
		}

		if (m_sId && !EPF_BitFlags.CheckFlags(m_eFlags, EPF_EPersistenceFlags.PAUSE_TRACKING))
			persistenceManager.UpdateRootStatus(this, m_sId, settings, true);

		// We only needed to know which slot we got attached to, so unsubscribe again
		InventoryItemComponent invItem = EPF_Component<InventoryItemComponent>.Find(owner);
		if (invItem && invItem.m_OnParentSlotChangedInvoker)
			invItem.m_OnParentSlotChangedInvoker.Remove(OnParentSlotChanged);

		// TODO: Also unsubscribe any entity slots
	}

	override protected void OnWeaponChanged(BaseWeaponComponent weapon, BaseWeaponComponent prevWeapon)
	{
		if (!weapon)
			return;

		IEntity weaponEntity = weapon.GetOwner();
		if (!weaponEntity) return;
		WeaponSlotComponent weaponSlot = WeaponSlotComponent.Cast(weapon);
		if (weaponSlot)
			weaponEntity = weaponSlot.GetWeaponEntity();

		if (!weaponEntity) return;
		EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(weaponEntity);
		if (persistence)
			persistence.FlagAsSelected();
	}

	override protected event void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		// Somebody entered the vehicle to potentially drive it, start listening to physics movements
		if (!vehicle) return;
		EventHandlerManagerComponent eventHandler = EPF_Component<EventHandlerManagerComponent>.Find(vehicle);
		if (eventHandler)
			eventHandler.RemoveScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);

		SetEventMask(vehicle, EntityEvent.PHYSICSMOVE);
	}

	override event protected void EOnContact(IEntity owner, IEntity other, Contact contact)
	{
		if (!other) return;
		if (!GenericTerrainEntity.Cast(other))
			FlagAsMoved(); // Something moved the current vehicle via physics contact.
	}

	override event protected void EOnPhysicsMove(IEntity owner)
	{
		if (!owner) return;
		// Check for if engine is one as there is tiny jitter movement during engine startup we want to ignore.
		VehicleControllerComponent vehicleController = EPF_Component<VehicleControllerComponent>.Find(owner);
		if (vehicleController && vehicleController.IsEngineOn())
			FlagAsMoved();
	}

	//! Get the instance of the save-data or component save-data class-class that was configured in the prefab/world editor.
	//! \param saveDataClassType typename of the entity or component save-data which should be returned
	//! \return instance of the save-data or null if not found
	override Managed GetAttributeClass(typename saveDataClassType)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || !saveDataClassType) return null;
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(eOwner));
		if (!settings || !settings.m_pSaveData)
			return null;

		if (settings.m_pSaveData.IsInherited(saveDataClassType))
		{
			return settings.m_pSaveData;
		}
		else
		{
			// Find the first inheritance match. The typename array itereated is ordered by inheritance.
			if (!settings.m_pSaveData.m_aComponents) return null;
			foreach (EPF_ComponentSaveDataClass componentSaveDataClass : settings.m_pSaveData.m_aComponents)
			{
				if (componentSaveDataClass && componentSaveDataClass.IsInherited(saveDataClassType)) return componentSaveDataClass;
			}
		}

		return null;
	}

	override protected void DeferredApplyCallback(EPF_EntitySaveData saveData)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner) return;
		EPF_PersistenceComponentClass settings = EPF_PersistenceComponentClass.Cast(GetComponentData(eOwner));
		if (settings && settings.m_bUpdateNavmesh)
			UpdateNavesh();

		if (m_pOnAfterLoad && saveData)
			m_pOnAfterLoad.Invoke(this, saveData);
	}

	override protected void UpdateNavesh()
	{
		IEntity eOwner = GetOwner();
		SCR_AIWorld aiworld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
		if (aiworld && eOwner)
			aiworld.RequestNavmeshRebuildEntity(eOwner);
	}

}
