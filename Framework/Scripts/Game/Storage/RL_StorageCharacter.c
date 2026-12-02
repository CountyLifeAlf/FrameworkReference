modded class SCR_ChimeraCharacter
{
	private ref map<RplId, bool> m_mPendingStorageRequests = new map<RplId, bool>();
	
	void RequestOpenStorageBox(RplId storageRplId)
	{
		PrintFormat("[StorageCharacter] 1 Request open storage: %1", storageRplId);
		
		if (!storageRplId || storageRplId == Replication.INVALID_ID)
			return;
			
		if (m_mPendingStorageRequests.Contains(storageRplId))
		{
			RL_Utils.Notify("[StorageCharacter] Storage is already being loaded", "STORAGE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		m_mPendingStorageRequests.Set(storageRplId, true);
		Rpc(RpcAsk_OpenStorageBox, storageRplId);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OpenStorageBox(int storageRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_OpenStorageBox", this);
		if (IsDeleted()) return;
		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if (!storageEntity)
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}
			
		RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageEntity);
		if (!storageBox)
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}

		if (storageBox.GetOwnerId() != GetCharacterId())
		{
			Rpc(RpcDo_StorageAccessDenied, storageRplId);
			return;
		}
		
		/*if (storageBox.IsStorageLoaded())
		{
			PrintFormat("[StorageCharacter] 3 Already loaded sending ready");
			Rpc(RpcDo_StorageReady, storageRplId);
			return;
		}*/
		
		//PrintFormat("[StorageCharacter] 3 Loading from database");
		LoadStorageBoxWithCallback(storageBox, storageRplId);
	}
	
	private void LoadStorageBoxWithCallback(RL_StorageBox_Entity storageBox, RplId storageRplId)
	{
		if (!storageBox)
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}
			
		string storageType = storageBox.GetStorageType();
		if (storageType.IsEmpty())
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}
			
		RL_StorageHelperComponent storageHelper = RL_StorageHelperComponent.Cast(FindComponent(RL_StorageHelperComponent));
		if (GetGame().GetGameMode())
			storageHelper = RL_StorageHelperComponent.Cast(GetGame().GetGameMode().FindComponent(RL_StorageHelperComponent));
		
		if (!storageHelper)
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}
		
		storageHelper.LoadStorageDataIntoExisting(storageBox, GetCharacterId(), storageType, this, storageRplId);
	}
	
	void OnStorageLoadComplete(int storageRplId, bool success)
	{
		//PrintFormat("[StorageCharacter] 4 Load complete result success: %1", success);
		if (!success)
		{
			Rpc(RpcDo_StorageLoadFailed, storageRplId);
			return;
		}
		
		Rpc(RpcDo_StorageReady, storageRplId);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StorageReady(RplId storageRplId)
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("RpcDo_StorageReady: Dedicated server - not opening inventory");
			return;
		}
		PrintFormat("[StorageCharacter] 5 Opening inventory for storage: %1", storageRplId);
		
		m_mPendingStorageRequests.Remove(storageRplId);
		
		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if (!storageEntity)
			return;
		
		RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageEntity);
		if (storageBox)
		{
			SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(storageEntity);
			if (storageComp)
			{
				SCR_ItemAttributeCollection itemAttributes = SCR_ItemAttributeCollection.Cast(storageComp.GetAttributes());
				if (itemAttributes)
					itemAttributes.SetVisible(true);
			}
		}
		
		SCR_InventoryStorageManagerComponent invManager = SCR_InventoryStorageManagerComponent.Cast(FindComponent(SCR_InventoryStorageManagerComponent));
		if (!invManager)
			return;
		
		invManager.SetStorageToOpen(storageEntity);
		invManager.OpenInventory();
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StorageAccessDenied(RplId storageRplId)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		m_mPendingStorageRequests.Remove(storageRplId);
		RL_Utils.Notify("Storage is locked", "STORAGE", 5, RL_NotificationType.ERROR);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StorageLoadFailed(RplId storageRplId)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		m_mPendingStorageRequests.Remove(storageRplId);
		RL_Utils.Notify("Failed to load storage data", "STORAGE", 5, RL_NotificationType.ERROR);
	}
	
	void ResetStorageLoadedState(RL_StorageBox_Entity storageBox)
	{
		if (!storageBox)
			return;
			
		RplComponent rplComp = RL_Comp<RplComponent>.Find(storageBox);
		if (!rplComp)
			return;
			
		RplId storageRplId = rplComp.Id();
		
		if (!Replication.IsServer())
		{
			Rpc(RpcAsk_ResetStorageLoadedState, storageRplId);
			return;
		}
		
		if (storageBox.GetOwnerId() != GetCharacterId())
			return;
	
		storageBox.SetStorageLoaded(false);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ResetStorageLoadedState(RplId storageRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ResetStorageLoadedState", this);
		if (IsDeleted()) return;
		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if (!storageEntity)
			return;
		
		RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageEntity);
		if (!storageBox)
			return;
		
		if (storageBox.GetOwnerId() != GetCharacterId())
			return;
		
		storageBox.SetStorageLoaded(false);
	}
	
	void SaveStorageBox(int storageRplId, string storageType)
	{
		//Print("Server requesting SaveStorageBox");
		//RpcAsk_SaveStorageBox(storageRplId, storageType);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SaveStorageBox(int storageRplId, string storageType)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SaveStorageBox", this);
		if (IsDeleted()) return;
		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if(!storageEntity) return;
		Print(storageEntity);
		RL_StorageUtils.SaveStorage(storageEntity, storageType);
	}
}
