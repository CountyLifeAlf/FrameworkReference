/*
sealed modded class SCR_PlayerXPHandlerComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_CheatRank(int playerID, bool demote)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_CheatRank", eOwner);
		//super.RpcAsk_CheatRank(playerID, demote);
	}
}
*/

sealed modded class SCR_ItemPlacementComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskSetPlacementPosition(vector right, vector up, vector forward, vector position, RplId placeableId, RplId characterId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskSetPlacementPosition", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.RPC_AskSetPlacementPosition(right, up, forward, position, placeableId, characterId);
		} else {
			Print("[RPC_AskSetPlacementPosition] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM AskSetPlacementPosition Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskPlaceItem(RplId placeableId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskPlaceItem", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.RPC_AskPlaceItem(placeableId);
		} else {
			Print("[RPC_AskPlaceItem] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM AskPlaceItem Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskPlaceItemWithParentChange(RplId placeableId, RplId targetId, int nodeId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskPlaceItemWithParentChange", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.RPC_AskPlaceItemWithParentChange(placeableId, targetId, nodeId);
		} else {
			Print("[RPC_AskPlaceItemWithParentChange] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM AskPlaceItemWithParentChange Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
}
sealed modded class SCR_TaskSystemNetworkComponent
{
	sealed override void EOnInit(IEntity owner) {
		Print("SCR_TaskSystemNetworkComponent EOnInit disabled " + owner);
		return;
	}

	sealed override void OnPostInit(IEntity owner) {
		Print("SCR_TaskSystemNetworkComponent OnPostInit disabled " + owner);
		return;
	}

	sealed override void AssignTask(SCR_Task task, SCR_TaskExecutor executor, bool force = false, int requesterID = 0) {	
		Print("SCR_TaskSystemNetworkComponent AssignTask disabled " + this);
		return;
	}

	sealed override protected void AssignTask_S(string taskID, SCR_TaskExecutor executor, bool force, int requesterID) {
		Print("SCR_TaskSystemNetworkComponent AssignTask_S disabled " + this);
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_AssignTaskPlayer_S(string taskID, SCR_TaskExecutorPlayer executor, bool force, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_AssignTaskPlayer_S", eOwner);
		//super.Rpc_AssignTaskPlayer_S(taskID, executor, force, requesterID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_AssignTaskEntity_S(string taskID, SCR_TaskExecutorEntity executor, bool force, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_AssignTaskEntity_S", eOwner);
		//super.Rpc_AssignTaskEntity_S(taskID, executor, force, requesterID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_AssignTaskGroup_S(string taskID, SCR_TaskExecutorGroup executor, bool force, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_AssignTaskGroup_S", eOwner);
		//super.Rpc_AssignTaskGroup_S(taskID, executor, force, requesterID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_UnassignTaskPlayer_S(string taskID, SCR_TaskExecutorPlayer executor, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_UnassignTaskPlayer_S", eOwner);
		//super.Rpc_UnassignTaskPlayer_S(taskID, executor, requesterID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_UnassignTaskEntity_S(string taskID, SCR_TaskExecutorEntity executor, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_UnassignTaskEntity_S", eOwner);
		//super.Rpc_UnassignTaskEntity_S(taskID, executor, requesterID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_UnassignTaskGroup_S(string taskID, SCR_TaskExecutorGroup executor, int requesterID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_UnassignTaskGroup_S", eOwner);
		//super.Rpc_UnassignTaskGroup_S(taskID, executor, requesterID);
	}
}
sealed modded class SCR_PlayerLoadoutComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_RequestLoadout_S(int loadoutIndex)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_RequestLoadout_S", eOwner);
		//super.Rpc_RequestLoadout_S(loadoutIndex);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_CanRequestLoadout_S(int loadoutIndex)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_CanRequestLoadout_S", eOwner);
		//super.Rpc_CanRequestLoadout_S(loadoutIndex);
	}
}
sealed modded class SCR_PlayerFactionAffiliationComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_RequestFaction_S(int factionIndex)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_RequestFaction_S", eOwner);
		//super.Rpc_RequestFaction_S(factionIndex);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_CanRequestFaction_S(int factionIndex)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_CanRequestFaction_S", eOwner);
		//super.Rpc_CanRequestFaction_S(factionIndex);
	}
}
sealed modded class SCR_MapMarkerSyncComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
   	sealed override protected void RPC_AskAddStaticMarker(SCR_MapMarkerBase markerData)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskAddStaticMarker", eOwner);
		//super.RPC_AskAddStaticMarker(markerData);
	}
			
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
   	sealed override protected void RPC_AskRemoveStaticMarker(int markerID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskRemoveStaticMarker", eOwner);
		//super.RPC_AskRemoveStaticMarker(markerID);
	}	
}
sealed modded class SCR_FiringRangeNetworkEntity
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_RemoveIndicatorsServer(RplId controllerReplicationId, RplId firingRangeManager)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RemoveIndicatorsServer", this);
		super.RpcAsk_RemoveIndicatorsServer(controllerReplicationId, firingRangeManager);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_CalculateTargetDistance(RplId controllerReplicationId, bool increase)
	{
		RL_Utils.LogRpcAsk("RpcAsk_CalculateTargetDistance", this);
		super.RpcAsk_CalculateTargetDistance(controllerReplicationId, increase);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_ClearPlayerScore(int playerID, RplId firingRangeManager)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ClearPlayerScore", this);
		super.RpcAsk_ClearPlayerScore(playerID, firingRangeManager);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_ErectRandomTargets(RplId targetReplicationId, int playerID)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ErectRandomTargets", this);
		super.RpcAsk_ErectRandomTargets(targetReplicationId, playerID);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_BackToDefaultTarget(RplId targetReplicationId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_BackToDefaultTarget", this);
		super.RpcAsk_BackToDefaultTarget(targetReplicationId);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_SetMaxLineScore(int playerID, int maxScore, RplId firingRangeManager)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SetMaxLineScore", this);
		super.RpcAsk_SetMaxLineScore(playerID, maxScore, firingRangeManager);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_CountPlayerScore(int playerID, int hitValue, RplId firingRangeManager)
	{
		RL_Utils.LogRpcAsk("RpcAsk_CountPlayerScore", this);
		super.RpcAsk_CountPlayerScore(playerID, hitValue, firingRangeManager);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_AddTarget(RplId controllerReplicationId, bool increase)
	{
		RL_Utils.LogRpcAsk("RpcAsk_AddTarget", this);
		super.RpcAsk_AddTarget(controllerReplicationId, increase);
	}
}
sealed modded class SCR_DestructionSynchronizationComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_RequestDestructibleState(RplId rplId, int index)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_RequestDestructibleState", eOwner);
		//super.RPC_RequestDestructibleState(rplId, index);
	}
}
modded class SCR_PossessSpawnRequestComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override private void Rpc_CanRequestRespawn_S(RplId entityRplId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_CanRequestRespawn_S", eOwner);
		//super.Rpc_CanRequestRespawn_S(entityRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override private void Rpc_RequestRespawn_S(RplId entityRplId, bool skipPreload)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("Rpc_RequestRespawn_S", eOwner);
		//super.Rpc_RequestRespawn_S(entityRplId, skipPreload);
	}
}
sealed modded class SCR_EditorManagerEntity
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RequestAllAuthorsServer()
	{
		RL_Utils.LogRpcAsk("RequestAllAuthorsServer", m_iPlayerID);
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(m_iPlayerID);
		if (!playerEntity) {
			Print("[RequestAllAuthorsServer] Failed to find player entity");
			return;
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.RequestAllAuthorsServer();
		} else {
			Print("[RequestAllAuthorsServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			jsonData.WriteValue("uid", EPF_Utils.GetPlayerUID(m_iPlayerID));
			jsonData.WriteValue("type", "GM RequestAllAuthorsServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void SetCurrentModeServer(EEditorMode mode)
	{
		RL_Utils.LogRpcAsk("SetCurrentModeServer", m_iPlayerID);

		if (mode < 0) {
			super.SetCurrentModeServer(mode);
			return;
		}

		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(m_iPlayerID);
		if (!playerEntity) {
			Print("[SetCurrentModeServer] Failed to find player entity");
			return;
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.SetCurrentModeServer(mode);
		} else {
			Print("[SetCurrentModeServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			jsonData.WriteValue("uid", EPF_Utils.GetPlayerUID(m_iPlayerID));
			jsonData.WriteValue("type", "GM SetCurrentModeServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RemoveModeServer(EEditorMode mode)
	{
		RL_Utils.LogRpcAsk("RemoveModeServer", m_iPlayerID);
		super.RemoveModeServer(mode);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void SetCanClose(bool canClose, EEditorCanClose accessType)
	{
		RL_Utils.LogRpcAsk("SetCanClose", m_iPlayerID);
		super.SetCanClose(canClose, accessType);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void SetCanOpen(bool canOpen, EEditorCanOpen accessType)
	{
		RL_Utils.LogRpcAsk("SetCanOpen", m_iPlayerID);
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(m_iPlayerID);
		if (!playerEntity) {
			Print("[SetCanOpen] Failed to find player entity");
			return;
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.SetCanOpen(canOpen, accessType);
		} else {
			Print("[SetCanOpen] player not admin canOpen=" + canOpen);

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			jsonData.WriteValue("uid", EPF_Utils.GetPlayerUID(m_iPlayerID));
			jsonData.WriteValue("value", canOpen.ToString());
			jsonData.WriteValue("type", "GM SetCanOpen Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void ToggleOwnerServerCallback(bool open)
	{
		RL_Utils.LogRpcAsk("ToggleOwnerServerCallback", m_iPlayerID);
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(m_iPlayerID);
		if (!playerEntity) {
			Print("[ToggleOwnerServerCallback] Failed to find player entity");
			return;
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.ToggleOwnerServerCallback(open);
		} else {
			Print("[ToggleOwnerServerCallback] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			jsonData.WriteValue("uid", EPF_Utils.GetPlayerUID(m_iPlayerID));
			jsonData.WriteValue("type", "GM ToggleOwner Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void ToggleServer(bool open, bool restoreCamera)
	{
		RL_Utils.LogRpcAsk("ToggleServer", m_iPlayerID);
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(m_iPlayerID);
		if (!playerEntity) {
			Print("[ToggleServer] Failed to find player entity");
			return;
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.ToggleServer(open, restoreCamera);
		} else {
			Print("[ToggleServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			jsonData.WriteValue("uid", EPF_Utils.GetPlayerUID(m_iPlayerID));
			jsonData.WriteValue("type", "GM Toggle Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	sealed override SCR_EditorModeEntity CreateEditorMode(EEditorMode mode, bool isInit, ResourceName prefab = "") {
		if (prefab != "") {
			Print("[CreateEditorMode] no prefab=" + prefab);
			return null;
		}
		Print("[CreateEditorMode] prefab=" + prefab);
		return super.CreateEditorMode(mode, isInit, prefab);
	}

	void SCR_EditorModeEntity(IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		Print("SCR_EditorModeEntity init " + this);
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		string dumpstring = string.Empty;
		Debug.DumpStack(dumpstring);
		if (!dumpstring.Contains("OnPlayerRoleChange() Scripts/Game/GameMode/SCR_BaseGameMode.c")) {
			float currentTime = world.GetWorldTime();
			if (currentTime > 1000) {
				Print("[SCR_EditorModeEntity] SUS SPAWN DELTING " + this);
				GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
			}
			Print(dumpstring);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	override protected void InitOwner(int playerID) {
		Print("SCR_EditorModeEntity InitOwner " + playerID);
		if (RL_Utils.IsDedicatedServer()) return;
		super.InitOwner(playerID);
	}
}

sealed modded class SCR_CampaignBuildingTransformingEditorComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void StartEditingServer(int pivotId, array<int> entityIds, vector dummyVector, vector transform[4], bool isUnderwater, EEditorTransformVertical verticalMode)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("StartEditingServer", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.StartEditingServer(pivotId, entityIds, dummyVector, transform, isUnderwater, verticalMode);
		} else {
			Print("[StartEditingServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM StartEditingServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void ConfirmEditingServer(SCR_EditorPreviewParams params, int playerID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("ConfirmEditingServer", eOwner);
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.ConfirmEditingServer(params, playerID);
		} else {
			Print("[ConfirmEditingServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM ConfirmEditingServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void CancelEditingServer()
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("CancelEditingServer", eOwner);
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.CancelEditingServer();
		} else {
			Print("[CancelEditingServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM CancelEditingServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
}
sealed modded class SCR_LayersEditorComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void MoveToLayerServer(notnull array<RplId> entityIDs, RplId layerID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("MoveToLayerServer", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.MoveToLayerServer(entityIDs, layerID);
		} else {
			Print("[MoveToLayerServer] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM MoveToLayerServer Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void CreateNewLayerWithSelectedRpl(notnull array<RplId> entityIDs, vector transform[4], RplId currentLayerID)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("CreateNewLayerWithSelectedRpl", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.CreateNewLayerWithSelectedRpl(entityIDs, transform, currentLayerID);
		} else {
			Print("[CreateNewLayerWithSelectedRpl] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM CreateNewLayerWithSelectedRpl Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
}
sealed modded class SCR_CleanSweepNetworkComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_ChooseArea(int areaID, bool swapSides)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_ChooseArea", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {
			super.RPC_ChooseArea(areaID, swapSides);
		} else {
			Print("[RPC_ChooseArea] player not admin");

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM ChooseArea Failure");

			string cid = "0";
			if (character) cid = character.GetCharacterId();

			if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
		}
	}
}

sealed modded class SCR_GadgetManagerComponent {
	override void AskToggleGadget(SCR_GadgetComponent gadgetComp, bool state) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		Print("[SCR_GadgetManagerComponent] AskToggleGadget");

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if (!character || character.IsSpamming()) return;

		RplId id = Replication.FindItemId(gadgetComp);

		if (id && id.IsValid()) Rpc(RPC_AskToggleGadget, id, state);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_AskToggleGadget(RplId id, bool state) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_AskToggleGadget", eOwner);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if (!character || (character.IsSpamming() && RplSession.Mode() == RplMode.Dedicated)) return;

		super.RPC_AskToggleGadget(id, state);
	}
}


modded class SCR_CharacterControllerComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_AskSetShellChargeRing(RplId replicationId, int configId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterControllerComponent] RPC_AskSetShellChargeRing", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	sealed override protected void RPC_DoSetShellChargeRing(RplId replicationId, int configId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterControllerComponent] RPC_DoSetShellChargeRing", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_AskSyncSightState(bool newState, RplId sightId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterControllerComponent] RPC_AskSyncSightState", eOwner);
		super.RPC_AskSyncSightState(newState, sightId);
	}
/*
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void Rpc_StartLoitering_S(RplId entityRplId, int loiteringType, bool holsterWeapon, bool allowRootMotion, bool alignToPosition, vector targetPosition[4], SCR_LoiterCustomAnimData customAnimData) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterControllerComponent] Rpc_StartLoitering_S", eOwner);
		// Client-sent: refuse it for anyone in a seat or vehicle (the owner-side guards are bypassable),
		// and refuse null anim data (the loiter command clones it). Without this the server stores the
		// request, retries it every frame and re-broadcasts it to every client while it stays blocked.
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if (!character || character.IsInVehicle()) return;

		if (customAnimData && character) {
			SCR_EAnimationItemID loiterItemID = customAnimData.GetLoiterItemPresetID();
			if (loiterItemID == SCR_EAnimationItemID.JOINT || loiterItemID == SCR_EAnimationItemID.BLUNT) {
				Print("someones smoking weed");
				character.WeedSmell();
			}
		}

		super.Rpc_StartLoitering_S(entityRplId, loiteringType, holsterWeapon, allowRootMotion, alignToPosition, targetPosition, customAnimData);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_StopLoitering_S(bool terminateFast, SCR_LoiterCustomAnimData customAnimData) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterControllerComponent] RPC_StopLoitering_S", eOwner);
		super.RPC_StopLoitering_S(terminateFast, customAnimData);
	}
*/
}

[BaseContainerProps()]
modded class SCR_LoiterCustomAnimData {
	override static bool Extract(SCR_LoiterCustomAnimData instance, ScriptCtx ctx, SSnapSerializerBase snapshot) {
		if (!instance) return false;
		return super.Extract(instance, ctx, snapshot);
	}

	override static bool Inject(SSnapSerializerBase snapshot, ScriptCtx ctx, SCR_LoiterCustomAnimData instance) {
		return super.Inject(snapshot, ctx, instance);
	}

	override static void Encode(SSnapSerializerBase snapshot, ScriptCtx ctx, ScriptBitSerializer packet) {
		super.Encode(snapshot, ctx, packet);
	}

	override static bool Decode(ScriptBitSerializer packet, ScriptCtx ctx, SSnapSerializerBase snapshot) {
		return super.Decode(packet, ctx, snapshot);
	}
	
	override static bool SnapCompare(SSnapSerializerBase lhs, SSnapSerializerBase rhs , ScriptCtx ctx) {
		return super.SnapCompare(lhs, rhs, ctx);
	}
	
	override static bool PropCompare(SCR_LoiterCustomAnimData instance, SSnapSerializerBase snapshot, ScriptCtx ctx) {
		return super.PropCompare(instance, snapshot, ctx);
	}

	SCR_EAnimationItemID GetLoiterItemPresetID() {
		return m_eItemPresetID;
	}
}

sealed modded class SCR_ResourcePlayerControllerInventoryComponent {
	sealed override void RequestSubscription(RplId resourceComponentRplId, typename interactorType, EResourceType resourceType, EResourceGeneratorID resourceIdentifier) {
		//Rpc(RpcAsk_RequestSubscription, resourceComponentRplId, interactorType.ToString(), resourceType, resourceIdentifier);
	}

	sealed override void RequestUnsubscription(RplId resourceComponentRplId, typename interactorType, EResourceType resourceType, EResourceGeneratorID resourceIdentifier) {
		//Rpc(RpcAsk_RequestUnsubscription, resourceComponentRplId, interactorType.ToString(), resourceType, resourceIdentifier);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_RequestSubscription(RplId resourceComponentRplId, string interactorType, EResourceType resourceType, EResourceGeneratorID resourceIdentifier) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(eOwner);
		if (pc) {
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
			if (character && !character.IsDeleted()) {
				Print("RpcAsk_RequestSubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " cid=" + character.GetCharacterId() + " controlledEntity=" + character);
				eOwner = character;
			} else {
				Print("RpcAsk_RequestSubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " owner=" + eOwner);
			}
		} else {
			Print("RpcAsk_RequestSubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " owner=" + eOwner);
		}

		super.RpcAsk_RequestSubscription(resourceComponentRplId, interactorType, resourceType, resourceIdentifier);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_RequestUnsubscription(RplId resourceComponentRplId, string interactorType, EResourceType resourceType, EResourceGeneratorID resourceIdentifier) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(eOwner);
		if (pc) {
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
			if (character && !character.IsDeleted()) {
				Print("RpcAsk_RequestUnsubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " cid=" + character.GetCharacterId() + " controlledEntity=" + character);	
				eOwner = character;
			} else {
				Print("RpcAsk_RequestUnsubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " owner=" + eOwner);
			}
		} else {
			Print("RpcAsk_RequestUnsubscription interactorType=" + interactorType + " resourceType=" + resourceType + " resourceIdentifier=" + resourceIdentifier + " owner=" + eOwner);
		}

		super.RpcAsk_RequestUnsubscription(resourceComponentRplId, interactorType, resourceType, resourceIdentifier);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_ArsenalRequestItem_(RplId resourceComponentRplId, RplId storageComponentRplId, ResourceName resourceNameItem, EResourceType resourceType) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_ArsenalRequestItem_", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_ArsenalRefundItem_(RplId resourceComponentRplId, RplId inventoryItemRplId, EResourceType resourceType) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_ArsenalRefundItem_", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_MergeContainerWithContainer(RplId rplIdFrom, RplId rplIdTo, EResourceType resourceType) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_MergeContainerWithContainer", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_MergeContainerWithContainerPartial_(RplId rplIdFrom, RplId rplIdTo, EResourceType resourceType, float requestedResources) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_MergeContainerWithContainerPartial_", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override	protected void RpcAsk_CreatePhysicalContainerWithContainer_(RplId resourceComponentRplId, RplId inventoryManagerRplId, RplId storageComponentRplId, EResourceType resourceType, float requestedResources) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_CreatePhysicalContainerWithContainer_", eOwner);
	}
}


sealed modded class SCR_SpawnerRequestComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_DoEnableSpawning(RplId defenderSpawnerID, bool enable, int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_DoEnableSpawning", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_DoRequestCatalogSpawn(RplId rplCompId, int index, int userId, RplId slotRplId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_DoRequestCatalogSpawn", eOwner);
	}
}

sealed modded class SCR_CampaignFastTravelComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_CheckSpawnpointAvailability(RplId spawnpointId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_CheckSpawnpointAvailability", eOwner);
	}
}

modded class SCR_FastTravelComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_FastTravel(RplId destinationId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_FastTravel", eOwner);
	}
}

modded class SCR_EditableEntityComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void OnAuthorChangedServer(string authorUID, int authorID, string authorPlatformID, int platform, int lastUpdated) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("OnAuthorChangedServer", eOwner);

		super.OnAuthorChangedServer(authorUID, authorID, authorPlatformID, platform, lastUpdated);
	}

	override bool SetTransform(vector transform[4], bool changedByUser = false) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_Utils.LogRpcAsk("[SCR_EditableEntityComponent] SetTransform changedByUser=" + changedByUser + " newOrigin=" + transform[3] + " ent=" + eOwner, eOwner);

		return super.SetTransform(transform, changedByUser);
	}
}

sealed modded class SCR_PlayerTeleportedFeedbackComponent {
	override void PlayerTeleported(IEntity character, bool isLongFade, SCR_EPlayerTeleportedReason teleportReason) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerTeleportedFeedbackComponent] PlayerTeleported teleportReason=" + teleportReason + " character=" + character, eOwner);

		super.PlayerTeleported(character, isLongFade, teleportReason);
	}
}

sealed modded class SCR_PlayersManagerEditorComponent {
	override void OnDisconnectedServer(int playerID)
	{
		SCR_EditorManagerEntity editorManager = GetManager();
		if (!editorManager) return;
		super.OnDisconnectedServer(playerID);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_TeleportPlayerToPositionServer(vector position) {
		// Verify player has editor open
		SCR_EditorManagerEntity editorManager = GetManager();
		if (!editorManager || !editorManager.IsOpened() || !position)
			return;

		IEntity player = SCR_PossessingManagerComponent.GetPlayerMainEntity(editorManager.GetPlayerID());
		if (!player || player.IsDeleted())
			return;

		RL_Utils.LogRpcAsk("RPC_TeleportPlayerToPositionServer", player);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
		JsonSaveContext jsonData = new JsonSaveContext();

		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() != RplMode.Dedicated) {

			IEntity parent = player.GetRootParent();
			if (parent == player)
				// Player not attached to anything, execute where the player is local
				Rpc(TeleportPlayerToPositionOwner, editorManager.GetPlayerID(), position); 
			else
				// Player attached to something, execute on the server
				TeleportPlayerToPositionServer(player, editorManager.GetPlayerID(), position);

			jsonData.WriteValue("type", "TeleportPlayerToPosition");
		} else {
			Print("[RPC_TeleportPlayerToPositionServer] player not admin");

			if (character) jsonData.WriteValue("uid", character.GetIdentityId());
			jsonData.WriteValue("type", "GM TeleportPlayerToPositionServer Failure");
		}

		jsonData.WriteValue("position", position.ToString());
		string cid = "0";
		if (character) cid = character.GetCharacterId();
		RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();
		if (m_characterHelper) m_characterHelper.PlayerLog(cid, "GM Action", jsonData.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override void TeleportPlayerToPositionBroadcast(int playerId, vector position) {
		Print("[TeleportPlayerToPositionBroadcast]");
		if (RL_Utils.IsDedicatedServer()) return;
		super.TeleportPlayerToPositionBroadcast(playerId, position);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	override void TeleportPlayerToPositionOwner(int playerId, vector position) {
		Print("[TeleportPlayerToPositionOwner]");
		if (RL_Utils.IsDedicatedServer()) return;
		super.TeleportPlayerToPositionOwner(playerId, position);
	}
}

sealed modded class SCR_FreeSpawnRequestComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_CanRequestRespawn_S(vector position, vector angles, ResourceName prefab) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_FreeSpawnRequestComponent] Rpc_CanRequestRespawn_S", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_RequestRespawn_S(vector position, vector angles, ResourceName prefab) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_FreeSpawnRequestComponent] Rpc_RequestRespawn_S", eOwner);
	}
}

sealed modded class SCR_PossessSpawnRequestComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_CanRequestRespawn_S(RplId entityRplId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PossessSpawnRequestComponent] Rpc_CanRequestRespawn_S", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_RequestRespawn_S(RplId entityRplId, bool skipPreload) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PossessSpawnRequestComponent] Rpc_RequestRespawn_S", eOwner);
	}
}

sealed modded class SCR_SpawnPointRespawnRequestComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_CanRequestRespawn_S(int spawnPointId, ResourceName prefab) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_SpawnPointRespawnRequestComponent] Rpc_CanRequestRespawn_S", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override private void Rpc_RequestRespawn_S(int spawnPointId, ResourceName prefab) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_SpawnPointRespawnRequestComponent] Rpc_RequestRespawn_S", eOwner);
	}
}

/*
modded class SCR_PlayerController {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RAY_RPC_SetupSwappedPrefab(RplId entityID, int configId) {
		if (!entityID || !entityID.IsValid())
			return;

		const RplComponent rpl = RplComponent.Cast(Replication.FindItem(entityID));
		if (!rpl || rpl.IsProxy())
			return;

		const IEntity oldPrefab = rpl.GetEntity();
		if (!oldPrefab || oldPrefab.IsDeleted())
			return;

		if (Replication.IsServer()) PrintFormat("[RAYZIFIX] RAY_RPC_SetupSwappedPrefab configId=%1", configId);

		const RAY_ModularScopeComponentV2 modularComp = RAY_ModularScopeComponentV2.Cast(oldPrefab.FindComponent(RAY_ModularScopeComponentV2));
		if (!modularComp)
			return;

		ResourceName swapPrefab = modularComp.GetSwapPrefab(configId);
		if (!swapPrefab || swapPrefab.IsEmpty())
			return;

		const IEntity playerEntity = GetControlledEntity();
		if (!playerEntity || playerEntity.IsDeleted())
			return;

		RL_Utils.LogRpcAsk("RAY_RPC_SetupSwappedPrefab", playerEntity);

		const SCR_InventoryStorageManagerComponent manager = SCR_InventoryStorageManagerComponent.Cast(playerEntity.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!manager)
			return;

		const bool bIsDetaching = modularComp.IsDetaching();
		IEntity requiredItem;
		const ResourceName requiredResourceName = modularComp.GetRequiredPrefab(configId);
		if (requiredResourceName && !requiredResourceName.IsEmpty() && !bIsDetaching) {
			SCR_ResourceNamePredicate requiredItemPredicate = new SCR_ResourceNamePredicate(requiredResourceName);
			requiredItem = manager.FindItem(requiredItemPredicate);
			if (!requiredItem && !bIsDetaching)
				return;
		}

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		playerEntity.GetTransform(params.Transform);

		const Resource res = Resource.Load(swapPrefab);
		if (!res || !res.IsValid())
			return;

		const IEntity newPrefab = RL_Utils.SpawnEntityPrefab(res, params);
		if (!newPrefab)
			return;

		const RAY_ModularScopeComponentV2 newPrefabModularComp = RAY_ModularScopeComponentV2.Cast(newPrefab.FindComponent(RAY_ModularScopeComponentV2));
		if (!newPrefabModularComp) {
			RL_Utils.DeleteEntity(newPrefab, 100, "RayziScopeSwapFail");
			return;
		}

		// Delete old optic through safe chokepoint
		RL_Utils.DeleteEntity(oldPrefab, 0, "RayziScopeSwapOld");

		if (requiredResourceName && !requiredResourceName.IsEmpty()) {
			if (!bIsDetaching) {
				// Split TryDeleteItem into remove-from-storage + deferred delete
				if (requiredItem && !requiredItem.IsDeleted()) {
					InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(requiredItem);
					if (itemComp) {
						InventoryStorageSlot parentSlot = itemComp.GetParentSlot();
						if (parentSlot) {
							BaseInventoryStorageComponent storage = parentSlot.GetStorage();
							if (storage)
								manager.TryRemoveItemFromStorage(requiredItem, storage);
						}
					}
					RL_Utils.DeleteRplEntity(requiredItem, 0, "RayziScopeConsume");
				}
			} else {
				const Resource restoreItemRes = Resource.Load(requiredResourceName);
				if (restoreItemRes && restoreItemRes.IsValid()) {
					const IEntity restoreItem = RL_Utils.SpawnEntityPrefab(restoreItemRes, params);
					if (restoreItem)
						manager.TryInsertItem(restoreItem);
				}
			}
		}

		manager.EquipWeaponAttachment(newPrefab, playerEntity);
	}
}
*/

modded class SCR_CatalogEntitySpawnerComponent {
	override protected IEntity SpawnEntity(ResourceName entityResourceName, notnull IEntity slotOwner) {
		Print("[SCR_CatalogEntitySpawnerComponent] SpawnEntity");
		return null;
	}
	override protected void OnChimeraCharacterSpawned(notnull SCR_ChimeraCharacter ai, notnull IEntity user, SCR_EntityLabelPointComponent rallyPoint = null) {
		Print("[SCR_CatalogEntitySpawnerComponent] OnChimeraCharacterSpawned");
		return;
	}
}

modded class SCR_PlayerControllerGroupComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskCreateSlaveGroup(RplId rplCompID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskCreateSlaveGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_PlayerRequestToJoinPrivateGroup(RplId groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_PlayerRequestToJoinPrivateGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_ConfirmJoinPrivateGroup(int playerID, int groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_ConfirmJoinPrivateGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_CancelJoinPrivateGroup(int playerID, int groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_CancelJoinPrivateGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskInvitePlayer(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskInvitePlayer", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskCreateGroup() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskCreateGroup", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_CreateGroupWithData(SCR_EGroupRole groupRole, bool isPrivate, string name, string description, bool joinGroup) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcAsk_CreateGroupWithData", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskKickPlayer(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskKickPlayer", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskPromoteLeader(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskPromoteLeader", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_ChangePrivateGroup(bool isPrivate) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_ChangePrivateGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskJoinGroup(int groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskJoinGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_RemovePlayer(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcAsk_RemovePlayer", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RpcAsk_RemoveGroup(int groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcAsk_RemoveGroup", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskSetCustomDescription(int groupID, string desc) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskSetCustomDescription", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskSetCustomName(int groupID, string name) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskSetCustomName", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskSetFrequency(int groupID, int frequency) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskSetFrequency", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskSetGroupFlag(int groupID, int flagIndex, bool isFromImageset) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskSetGroupFlag", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_ClearAllRequesters(RplId groupID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_ClearAllRequesters", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskAddAIAgent(RplId characterID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskAddAIAgent", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override void RPC_AskRemoveAIAgent(RplId characterID,) { 
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RPC_AskRemoveAIAgent", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcDo_SetGroupLeader(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcDo_SetGroupLeader", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_SetRallyPoint(int callsignId, bool force) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcAsk_SetRallyPoint", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcAsk_RemoveRallyPoint() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcAsk_RemoveRallyPoint", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RpcDo_AskSetTransportUnitSourceBase(int baseCallsign, RplId rplIdTransportUnitComponent) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerGroupComponent] RpcDo_AskSetTransportUnitSourceBase", eOwner);
	}
}

modded class SCR_BasePreviewEntity {
	sealed override static SCR_BasePreviewEntity SpawnPreview(notnull array<ref SCR_BasePreviewEntry> entries, ResourceName previewPrefab, BaseWorld world = null, EntitySpawnParams spawnParams = null, ResourceName material = ResourceName.Empty, EPreviewEntityFlag flags = 0) {
		Print("[SCR_BasePreviewEntity] SpawnPreview");
		if (entries.IsEmpty())
		{
			Print("No entries defined!", LogLevel.WARNING);
			return null;
		}
		
		if (!world)
			world = GetGame().GetWorld();
		
		EntitySpawnParams spawnParamsLocal = spawnParams;
		if (!spawnParamsLocal)
		{
			spawnParamsLocal = new EntitySpawnParams();
			spawnParamsLocal.Transform[3] = entries[0].m_vPosition;
		}
		
		bool applyMesh = !material.IsEmpty();

		//--- Create root entity
		string ext;
		FilePath.StripExtension(previewPrefab, ext);
		Resource previewResource;
		typename previewType;
		bool spawnFromResource;
		if (!ext.IsEmpty())
		{
			previewResource = Resource.Load(previewPrefab);
			spawnFromResource = previewResource.IsValid();
		}
		
		SCR_BasePreviewEntity rootEntity;
		if (spawnFromResource)
		{
			//--- From prefab
			rootEntity = SCR_BasePreviewEntity.Cast(RL_Utils.SpawnEntityPrefab(previewResource, spawnParamsLocal));
		}
		else
		{
			//--- From class name
			previewType = previewPrefab.ToType();
			if (!previewType)
				previewType = SCR_BasePreviewEntity;
			rootEntity = SCR_BasePreviewEntity.Cast(RL_Utils.SpawnEntity(previewType, spawnParamsLocal));
		}
		
		if (!rootEntity)
		{
			Print(string.Format("[SCR_BasePreviewEntity] Unable to create preview entity from prefab/type '%1'!", previewPrefab));
			return null;
		}
		
		vector rootTransform[4];
		Math3D.MatrixCopy(spawnParamsLocal.Transform, rootTransform);
		
		rootEntity.m_Flags = flags;
		
		vector rootBoundMin = vector.One * float.MAX;
		vector rootBoundMax = -rootBoundMin;
		
		int editableEntityCount;
		
		array<SCR_BasePreviewEntity> children = {};
		SCR_BasePreviewEntity entity, parent;
		foreach (int i, SCR_BasePreviewEntry entry: entries)
		{
			//entry.Log(i);
			
			//--- Get local transformation matrix
			spawnParamsLocal = new EntitySpawnParams();
			entry.LoadTransform(spawnParamsLocal.Transform);
			
			if (entry.m_Shape != EPreviewEntityShape.ELLIPSE && entry.m_Shape != EPreviewEntityShape.RECTANGLE) //--- Don't scale area meshes; instead, the scale is applied on the actual area
				Math3D.MatrixScale(spawnParamsLocal.Transform, entry.GetScale()); //--- Apply scale on matrix, SetScale() doesn't work reliably
			
			//--- Get parent (don't apply it to spawn params, it doesn't create true hierarchy link)
			if (entry.m_iParentID == -1)
				parent = rootEntity;
			else
				parent = children[entry.m_iParentID];
			
			//--- Count how manuy editable entities are inside. When more than 1, editing along geometry is disabled.
			if (entry.m_Flags & EPreviewEntityFlag.EDITABLE)
				editableEntityCount++;
			
			if (applyMesh && entry.m_Shape == EPreviewEntityShape.PREFAB && entry.m_Mesh)
			{
				//--- Use preview prefab
				entity = SCR_BasePreviewEntity.Cast(RL_Utils.SpawnEntityPrefabLocal(Resource.Load(entry.m_Mesh), spawnParamsLocal));
			}
			else
			{
				//--- Create entity
				if (spawnFromResource)
					entity = SCR_BasePreviewEntity.Cast(RL_Utils.SpawnEntityPrefabLocal(previewResource, spawnParamsLocal));
				else
					entity = SCR_BasePreviewEntity.Cast(RL_Utils.SpawnEntity(previewType, spawnParamsLocal));
				
				if (entity && applyMesh)
				{
					switch (entry.m_Shape)
					{
						case EPreviewEntityShape.MESH:
						{
							//--- Set mesh from a file
							if (entry.m_Mesh)
							{
								Resource meshResource = Resource.Load(entry.m_Mesh);
								if (meshResource)
								{
									BaseResourceObject res = meshResource.GetResource();
									
									if (res)
										entity.SetPreviewObject(res.ToVObject(), material);
								}
							}
							break;
						}
						case EPreviewEntityShape.ELLIPSE:
						case EPreviewEntityShape.RECTANGLE:
						{
							int resolution = SCR_BaseAreaMeshComponent.PREVIEW_RESOLUTION;
							vector dimensions = entry.m_vScale;
							
							if (resolution <= 0 || dimensions[0] <= 0 || dimensions[1] <= 0 || dimensions[2] <= 0)
							{
								break;
							}
							
							array<vector> positions = {};
							
							if (entry.m_Shape == EPreviewEntityShape.ELLIPSE)
							{
								float dirStep = Math.PI2 / resolution;
							
								//--- Get positions
								for (int v = 0; v < resolution; v++)
								{
									float dir = dirStep * v;
									vector pos = Vector(Math.Sin(dir) * dimensions[0], -dimensions[1], Math.Cos(dir) * dimensions[2]);
									positions.Insert(pos);
								}
							}
							else if (entry.m_Shape == EPreviewEntityShape.RECTANGLE)
							{
								//~ Resulution is always 4 for Rectangles
								resolution = 4;
								
								//~ Make sure it uses half of the width and lenght
								float width = dimensions[0] / 2;
								float lenght = dimensions[2] / 2;
								
								array<vector> corners = {
									Vector(-width, -dimensions[1], -lenght),
									Vector(width, -dimensions[1], -lenght),
									Vector(width, -dimensions[1], lenght),
									Vector(-width, -dimensions[1], lenght)
								};
								
								//~ Set positions
								for (int p = 0; p < resolution; p++)
								{
									vector start = corners[p];
									vector end = corners[(p + 1) % resolution];
									
									for (float s = 0; s < 4; s++)
									{
										vector pos = vector.Lerp(start, end, s / resolution);
										positions.Insert(pos);
									}
								}
							}

							Resource res = SCR_Shape.CreateAreaMesh(positions, dimensions[1] * 2, material, true);
							MeshObject meshObject = res.GetResource().ToMeshObject();
							if (meshObject)
								entity.SetObject(meshObject, "");
						}
							
					}
				}
			}
			children.Insert(entity);
			
			//--- Update root bounding box
			vector boundMin, boundMax;
			entity.GetBounds(boundMin, boundMax);
			boundMin += entry.m_vPosition;
			boundMax += entry.m_vPosition;
			
			rootBoundMin[0] = Math.Min(rootBoundMin[0], boundMin[0]);
			rootBoundMin[1] = Math.Min(rootBoundMin[1], boundMin[1]);
			rootBoundMin[2] = Math.Min(rootBoundMin[2], boundMin[2]);
			
			rootBoundMax[0] = Math.Max(rootBoundMax[0], boundMax[0]);
			rootBoundMax[1] = Math.Max(rootBoundMax[1], boundMax[1]);
			rootBoundMax[2] = Math.Max(rootBoundMax[2], boundMax[2]);
			
			//--- Add to parent (spawn params won't do that on their own)
			int pivot = -1;
			if (!entry.m_iPivotID.IsEmpty() && parent.GetAnimation())
				pivot = parent.GetAnimation().GetBoneIndex(entry.m_iPivotID);
			parent.AddChild(entity, pivot, EAddChildFlags.AUTO_TRANSFORM);
			
			//--- Cache the child in parent's array
			if (!parent.m_aChildren)
				parent.m_aChildren = {};
			parent.m_aChildren.Insert(entity);
			
			//--- Set coordinates local to terrain
			Math3D.AnglesToMatrix(entry.m_vAnglesTerrain, entity.m_vTerrainTransform);
			entity.m_fHeightTerrain = entry.m_fHeightTerrain;
			
			//--- Make a copy of local transform for use in SetPreviewTransform()
			Math3D.MatrixCopy(spawnParamsLocal.Transform, entity.m_vLocalTransform);
			
			//--- Initialize
			entity.m_Flags |= entry.m_Flags;
			entity.m_Entity = entry.m_Entity;
			
			entity.EOnPreviewInit(entry, rootEntity);
		}
		rootEntity.m_vBounds[0] = rootBoundMin;
		rootEntity.m_vBounds[1] = rootBoundMax;
			
		//--- When there is more than one editable entity, mark it. Editing along geometry is disallowed in such case.
		rootEntity.m_bHasMultipleEditableEntities = editableEntityCount > 1;
		
		rootEntity.EOnRootPreviewInit(entries);
		
		Print(string.Format("Preview entity created from %1 entries, at %2, using '%3' with material '%4'", entries.Count(), rootTransform, previewPrefab, material), LogLevel.VERBOSE);
		
		return rootEntity;
	}
}

modded class SCR_CampaignBuildingEditorComponent {
	sealed override ScriptedGameTriggerEntity SpawnClientTrigger() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_CampaignBuildingEditorComponent] SpawnClientTrigger", eOwner);
		return null;
	}
}

modded class SCR_EditableCharacterComponent {
	sealed override SCR_EditableEntityComponent CreateGroupForCharacter() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_EditableCharacterComponent] CreateGroupForCharacter", eOwner);
		return null;
	}
}

sealed modded class SCR_EditableGroupComponent {
	sealed override void EnableCycledWaypoints(bool enable) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_EditableGroupComponent] EnableCycledWaypoints", eOwner);
	}
}

[BaseContainerProps(), SCR_Spawnable_PrefabTitle()]
sealed modded class SCR_PrefabSpawnable {
	sealed override IEntity Spawn(IEntity owner, Physics parentPhysics, SCR_HitInfo hitInfo, bool snapToTerrain = false) {
		if (!owner || owner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_PrefabSpawnable] Spawn " + owner, owner);
		return super.Spawn(owner, parentPhysics, hitInfo, snapToTerrain);
	}
}

sealed modded class SCR_WeaponRackSlotEntity {
	sealed override void SpawnNewItem(Resource itemResource, SCR_ArsenalItem arsenalData, SCR_ArsenalItemDisplayData itemDisplayData = null, bool deleteExisting = false) {
		Print("[SCR_WeaponRackSlotEntity] SpawnNewItem");
	}
}

sealed modded class SCR_CampaignNetworkComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_RepairComposition(int index, int repairCost, int destructibleID, RplId slotID, RplId baseID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignNetworkComponent] RpcAsk_RepairComposition", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_HandleRadioRespawnTimer(RplId selectedSpawnPointId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignNetworkComponent] RpcAsk_HandleRadioRespawnTimer", eOwner);
	}
}

modded class SCR_CampaignBuildingManagerComponent {
	sealed override void SpawnCustomResourceHolder(IEntity entityOwner, out SCR_ResourceComponent component) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignBuildingManagerComponent] SpawnCustomResourceHolder", eOwner);
	}
}

sealed modded class SCR_AISpawnMagazines {
	sealed override ENodeResult EOnTaskSimulate(AIAgent owner, float dt) {
		return ENodeResult.FAIL;			
	}	
}

modded class SCR_CampaignBuildingCompositionComponent {
	sealed override void SpawnCompositionLayout(int prefabId, SCR_EditableEntityComponent entity) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignBuildingCompositionComponent] SpawnCompositionLayout", eOwner);
	}
}

modded class SCR_CampaignMobileAssemblyComponent {
	override void CreateSpawnpoint() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignMobileAssemblyComponent] CreateSpawnpoint", eOwner);
	}
}


sealed modded class SCR_EntityCatalogManagerComponent {
	sealed override SCR_EntityCatalog GetFactionEntityCatalogOfType(EEntityCatalogType catalogType, FactionKey factionKey, bool printNotFound = true) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_EntityCatalogManagerComponent] GetFactionEntityCatalogOfType", eOwner);
		return null;
	}

	sealed override SCR_EntityCatalogEntry GetEntryWithPrefabFromAnyCatalog(EEntityCatalogType catalogType, ResourceName prefabToFind, SCR_Faction priorityFaction = null, bool prioritizeGeneralOfPriorityFaction = false) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_EntityCatalogManagerComponent] GetEntryWithPrefabFromAnyCatalog", eOwner);
		return null;
	}

	sealed override protected bool GetArsenalItems(out array<SCR_ArsenalItem> arsenalItems, notnull SCR_EntityCatalog itemCatalog, SCR_EArsenalItemType typeFilter = -1, SCR_EArsenalItemMode modeFilter = -1, SCR_EArsenalGameModeType arsenalGameModeType = -1, EArsenalItemDisplayType requiresDisplayType = -1) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_Utils.LogRpcAsk("[SCR_EntityCatalogManagerComponent] GetArsenalItems", eOwner);
		return false;
	}

	sealed override int GetAllArsenalItems(out array<SCR_ArsenalItem> allArsenalItems, SCR_EArsenalItemType typeFilter = -1, SCR_EArsenalItemMode modeFilter = -1, SCR_EArsenalGameModeType arsenalGameModeType = -1, EArsenalItemDisplayType requiresDisplayType = -1) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return 0;
		RL_Utils.LogRpcAsk("[SCR_EntityCatalogManagerComponent] GetAllArsenalItems", eOwner);
		return 0;
	}
	
	sealed override static void InitCatalogs(notnull array<ref SCR_EntityCatalog> entityCatalogArray, notnull map<EEntityCatalogType, ref SCR_EntityCatalog> entityCatalogMap) {
		Print("[SCR_EntityCatalogManagerComponent] InitCatalogs");
		return;
	}
}

sealed modded class SCR_CampaignMobileAssemblyComponent {
	sealed override void CreateSpawnpoint() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignMobileAssemblyComponent] CreateSpawnpoint", eOwner);
	}
}

sealed modded class SCR_EffectsModuleComponent {
	sealed override void SpawnEffectEntity() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_EffectsModuleComponent] SpawnEffectEntity", eOwner);
	}
}

modded class SCR_CatalogEntitySpawnerComponent {
	sealed override protected IEntity SpawnEntity(ResourceName entityResourceName, notnull IEntity slotOwner) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_CatalogEntitySpawnerComponent] SpawnEntity", eOwner);
		return null;
	}

	sealed override protected void OnChimeraCharacterSpawned(notnull SCR_ChimeraCharacter ai, notnull IEntity user, SCR_EntityLabelPointComponent rallyPoint = null) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CatalogEntitySpawnerComponent] OnChimeraCharacterSpawned", eOwner);
	}
}

modded class SCR_DefenderSpawnerComponent {
	sealed override protected void SpawnUnit(ResourceName unitResource, bool consumeSupplies = true) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_DefenderSpawnerComponent] SpawnUnit", eOwner);
	}

	sealed override protected void SpawnGroup() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_DefenderSpawnerComponent] SpawnGroup", eOwner);
	}
}

sealed modded class SCR_VehicleWeaponSupportStationComponent {
	sealed override void OnExecutedServer(notnull IEntity actionOwner, notnull IEntity actionUser, notnull SCR_BaseUseSupportStationAction action) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_VehicleWeaponSupportStationComponent] OnExecutedServer", eOwner);
	}
}

modded class SCR_AdditionalDeployablePart {
	sealed override bool SpawnPrefabs(int authorPlayerId, IEntity user, notnull EntitySpawnParams params) {
		RL_Utils.LogRpcAsk("[SCR_AdditionalDeployablePart] SpawnPrefabs", authorPlayerId);
		return false;
	}
}

sealed modded class SCR_MultiPartDeployableItemComponent {
	sealed override void VisualizeReplacementEntity(inout vector transform[4], vector direction = vector.Zero) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_MultiPartDeployableItemComponentClass] VisualizeReplacementEntity", eOwner);
	}

	sealed override void Deploy(int variantId, IEntity userEntity = null, vector direction = vector.Zero, bool reload = false, bool state = true) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_MultiPartDeployableItemComponentClass] Deploy", eOwner);
	}
}

[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
modded class SCR_BaseRocketPodsContextAction {
	sealed override IEntity AddWeaponsRackToSlot(notnull SCR_WeaponRackSlotInfo weaponRackSlot) {
		Print("[SCR_BaseRocketPodsContextAction] AddWeaponsRackToSlot");
		return null;
	}

	sealed override void ReloadRocketPod(notnull IEntity rocketPod) {
		Print("[SCR_BaseRocketPodsContextAction] ReloadRocketPod");
	}
}

[BaseContainerProps(), SCR_BaseContainerCustomTitleResourceName("m_Prefab", true, "ENT: \"%1\"")]
sealed modded class SCR_EntityEditorEffect {
	sealed override bool EOnActivate(SCR_BaseEditorComponent editorComponent, vector position = vector.Zero, set<SCR_EditableEntityComponent> entities = null) {
		return false;
	}
}

modded class SCR_GridSpawnerEntity {
	override protected bool Spawn(int index, out vector centerPoint) {
		return false;
	}

}

modded class SCR_AIGroup {
	void SCR_AIGroup (IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_AIGroup] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
		}
	}

	override protected override void EOnFrame(IEntity owner, float timeSlice) {
		return;
	}

	override void AddRequester(int playerID) {
		return;
	}

	override	void SetPrivate(bool isPrivate) {
		return;
	}

	override void SetPrivacyChangeable(bool IsPrivacyChangeable) {
		return;
	}

	override void SetGroupRole(SCR_EGroupRole groupRole) {
		return;
	}

	override bool IsFull() {
		return true;
	}

	override	void SetGroupFlag(int flagIndex, bool isFromImageset) {
		return;
	}

	override void SetCreatedByCommander(bool isCreatedByCommander) {
		return;
	}

	override void AddAgentFromControlledEntity(notnull IEntity controlledEntity) {
		return;
	}

	override void ListenToMemberDeath(notnull IEntity groupMember) {
		return;
	}

	override void QueueAddAgent(int playerID) {
		return;
	}

	override void AddPlayer(int playerID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override void RPC_DoAddRequester(int playerID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override void RPC_DoAddDeniedRequester(int playerID) {
		return;
	}

	override void RemovePlayer(int playerID) {
		return;
	}

	override protected void CreateUnitEntities(bool editMode, array<ResourceName> entityResourceNames) {
		return;
	}

	override protected bool SpawnGroupMember(bool snapToTerrain, int index, ResourceName res, bool editMode, bool isLast) {
		return false;
	}

	override	void SetWaypointParams(out AIWaypoint wp, SCR_WaypointPrefabLocation prefabParams) {
		return;
	}

	override void AddWaypointsDynamic(out array<IEntity> entityInstanceList, array<ref SCR_WaypointPrefabLocation> prefabs) {
		return;
	}

	override	void AddWaypointsStatic(array<string> aWaypointNames) {
		return;
	}

	override	void AddVehiclesStatic(array<string> aVehicleNames) {
		return;
	}

	override protected void DestroyEntities(out array<IEntity> entityList) {
		return;
	}

	override bool AddAIEntityToGroup(IEntity entity) {
		return false;
	}

	override void EOnInit(IEntity owner) {
		return;
	}

	override void RequestSpawn(int slotsWanted = -1, float observerRange = 0) {
		return;
	}

	override bool ExpandOneMember() {
		return false;
	}

	override void SpawnMembers() {
		return;
	}

	override void SpawnUnits() {
		return;
	}

	override void SetLifecyclePolicy(SCR_EAIGroupLifecyclePolicy policy, float spawnDistance = -1, float despawnDistance = -1, float veryNearBlockDistance = -1) {
		return;
	}
}

sealed modded class SCR_AirstrikePrototype {
	sealed override void FireProjectile(Resource prefab, EntitySpawnParams spawnParams, vector direction) {
		return;
	}
}

sealed modded class SCR_ExplosionGenerator {
	sealed override protected void CreateExplosion(IEntity owner) {
		return;
	}
}

sealed modded class SCR_FiringRangeManager {
	sealed override void SpawnCommunicationPrefab(int playerID) {
		return;
	}
}

[BaseContainerProps(configRoot: true)]
sealed modded class SCR_DebugCameraCore {
	sealed override void CreateCamera(vector transform[4]) {
		return;
	}
}

sealed modded class SCR_PlayerSpawnPointManagerComponent {
	sealed override protected void AddSpawnPoint(int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerSpawnPointManagerComponent] AddSpawnPoint", eOwner);
	}
}

modded class SCR_TutorialGamemodeComponent {
	override IEntity SpawnAsset(string name, ResourceName type, IEntity spawnpoint = null, bool respawn = true) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_TutorialGamemodeComponent] SpawnAsset", eOwner);
		return null;
	}
}

[BaseContainerProps()]
sealed modded class SCR_TutorialLogic_ShootingRange {
	sealed override void RestockAmmoBox() {
		return;
	}

}

modded class SCR_GroupsManagerComponent {
	sealed override SCR_AIGroup CreateNewPlayableGroup(Faction faction, SCR_EGroupRole groupRole = SCR_EGroupRole.NONE) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_GroupsManagerComponent] CreateNewPlayableGroup", eOwner);
		return null;
	}
}

sealed modded class SCR_IdentityManagerComponent {
	sealed override protected void SpawnIdentityItemInInventory_S(ChimeraCharacter character, bool checkIfHadSpawnedIdentityItem = true) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_IdentityManagerComponent] SpawnIdentityItemInInventory_S", eOwner);
	}
}

sealed modded class SCR_MapMarkerManagerComponent {
	sealed override SCR_MapMarkerEntity InsertDynamicMarker(SCR_EMapMarkerType type, IEntity entity, int configId = -1) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_IdentityManagerComponent] SpawnIdentityItemInInventory_S", eOwner);
		return null;
	}
}

modded class SCR_SpawnHandlerComponent {
	override protected SCR_ESpawnResult SpawnEntity_S(SCR_SpawnRequestComponent requestComponent, notnull SCR_SpawnData data, out IEntity spawnedEntity) {
		Print("whoop");
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return SCR_ESpawnResult.UNKNOWN_ERROR;
		RL_Utils.LogRpcAsk("[SCR_SpawnHandlerComponent] SpawnEntity_S", eOwner);
		return SCR_ESpawnResult.UNKNOWN_ERROR;
	}
}

sealed modded class SCR_ResupplyTaskSolver {
	sealed override protected SCR_AIWaypoint SpawnWaypoint(Resource waypointPrefab, vector origin) {
		return null;
	}
}

modded class SCR_BasePrefabSpawner {
	sealed override protected bool Spawn() {
		return false;
	}
}

sealed modded class SCR_DebugShootComponent {
	sealed override void CallbackFunc() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_DebugShootComponent] CallbackFunc", eOwner);
	}
}

modded class SCR_DamageManagerComponent {
	sealed override void SecondaryExplosion(ResourceName prefabName, notnull Instigator instigator, notnull EntitySpawnParams spawnParams) {
		IEntity eOwner = GetOwner();
		IEntity eDamageOwner = instigator.GetInstigatorEntity();
		if (!eOwner || eOwner.IsDeleted()) return;

		if (eDamageOwner && !eDamageOwner.IsDeleted()) {
			RL_Utils.LogRpcAsk("[SCR_DamageManagerComponent] SecondaryExplosion " + prefabName + " " + eOwner, eDamageOwner);
		} else {
			RL_Utils.LogRpcAsk("[SCR_DamageManagerComponent] SecondaryExplosion " + prefabName + " " + eOwner, eOwner);
		}

		super.SecondaryExplosion(prefabName, instigator, spawnParams);
	}
}

sealed modded class BaseCompartmentSlot {
	sealed override IEntity SpawnCharacterInCompartment(ResourceName characterPrefab, inout AIGroup group, ResourceName groupPrefab = "{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et") {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[BaseCompartmentSlot] SpawnCharacterInCompartment", eOwner);
		return null;
	}
}

modded class SCR_BaseDeployableInventoryItemComponent {
	override void Deploy(IEntity userEntity = null, bool reload = false) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_BaseDeployableInventoryItemComponent] Deploy", eOwner);
	}
}

modded class SCR_BaseDeployableSpawnPointComponent {
	override protected SCR_DeployableSpawnPoint CreateSpawnPoint() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_BaseDeployableSpawnPointComponent] CreateSpawnPoint", eOwner);
		return null;
	}
}

modded class SCR_RestrictedDeployableSpawnPointComponent {
	sealed override protected SCR_DeployableSpawnPoint CreateSpawnPoint() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		RL_Utils.LogRpcAsk("[SCR_BaseDeployableSpawnPointComponent] CreateSpawnPoint", eOwner);
		return null;
	}
}

[BaseContainerProps(configRoot: true)]
sealed modded class SCR_BuildingSetup {
	sealed override void SpawnDebrisForRegion(IEntity buildingEnt, int region, vector baseLinVel, vector baseAngVel) {
		Print("[SCR_BuildingSetup] SpawnDebrisForRegion");
	}
}

[BaseContainerProps(), SCR_ContainerMedicalActionTitle()]
sealed modded class SCR_ScenarioFrameworkMedicalActionSetSalineBaggedGroup {
	sealed override void OnActivate() {
		super.OnActivate();
		
		Resource resource = Resource.Load(m_sSalineBagPrefab);
		if (!resource)
			return;
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		m_DamageManager.GetOwner().GetWorldTransform(spawnParams.Transform);
		spawnParams.TransformMode = ETransformMode.WORLD;
		
		IEntity salineBag = RL_Utils.SpawnEntityPrefab(resource, spawnParams);
		if (!salineBag)
			return;
		
		SCR_ConsumableItemComponent consumableItemComp = SCR_ConsumableItemComponent.Cast(salineBag.FindComponent(SCR_ConsumableItemComponent));
		if (!consumableItemComp)
			return;
		
		SCR_ConsumableEffectBase consumableEffect = consumableItemComp.GetConsumableEffect();
		if (!consumableEffect)
			return;
		
		consumableEffect.ApplyEffect(m_DamageManager.GetOwner(), m_DamageManager.GetOwner(), salineBag, null);
	}
}

[BaseContainerProps(), SCR_ContainerMedicalActionTitle()]
sealed modded class SCR_ScenarioFrameworkMedicalActionSetTourniquettedGroup {
	sealed override void OnActivate()
	{
		super.OnActivate();
		
		if (!m_bTourniquetted)
		{
			SCR_TourniquetStorageComponent tourniquetStorage = SCR_TourniquetStorageComponent.Cast(m_DamageManager.GetOwner().FindComponent(SCR_TourniquetStorageComponent));
			if (!tourniquetStorage)
			{
				Print(string.Format("ScenarioFramework Action: Tourniquet Storage Component not found for Action %1.", this), LogLevel.ERROR);
				return;
			}
	
			tourniquetStorage.RemoveTourniquetFromSlot(m_eCharacterHitZoneGroup, m_DamageManager.GetOwner());
			
			return;
		}
		
		Resource resource = Resource.Load(m_sTourniquetPrefab);
		if (!resource && !resource.IsValid())
			return;
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		m_DamageManager.GetOwner().GetWorldTransform(spawnParams.Transform);
		spawnParams.TransformMode = ETransformMode.WORLD;
		
		IEntity tourniquet = RL_Utils.SpawnEntityPrefab(resource, spawnParams);
		if (!tourniquet)
			return;
		
		SCR_ConsumableItemComponent consumableItemComp = SCR_ConsumableItemComponent.Cast(tourniquet.FindComponent(SCR_ConsumableItemComponent));
		if (!consumableItemComp)
			return;
		
		SCR_ConsumableEffectBase consumableEffect = consumableItemComp.GetConsumableEffect();
		if (!consumableEffect)
			return;
		
		ItemUseParameters params = ItemUseParameters();
		params.SetEntity(tourniquet);
		params.SetAllowMovementDuringAction(false);
		params.SetKeepInHandAfterSuccess(false);
		params.SetIntParam(m_DamageManager.FindAssociatedBandagingBodyPart(m_eCharacterHitZoneGroup));
		
		consumableEffect.ApplyEffect(m_DamageManager.GetOwner(), m_DamageManager.GetOwner(), tourniquet, params);
	}
}

[BaseContainerProps(), SCR_ContainerActionTitle()]
modded class SCR_ScenarioFrameworkActionAddItemToInventory {
	override void OnActivate(IEntity object) {
		return;
	}

}

sealed modded class SCR_DelegateFactionManagerComponent {
	sealed override void OnFactionsInit(array<Faction> factions) {
		return;
	}
}

[BaseContainerProps(configRoot: true), SCR_BaseContainerCustomEntityCatalogCatalog(EEntityCatalogType, "m_eEntityCatalogType", "m_aEntityEntryList", "m_aMultiLists")]
modded class SCR_EntityCatalog {
	override int GetEntityList(notnull out array<SCR_EntityCatalogEntry> entityList) {
		return 0;
	}

	override void InitCatalog() {
		m_aEntityEntryList.Clear();
		m_mPrefabIndexes.Clear();
		return;
	}

	override SCR_EntityCatalogEntry GetEntryWithPrefab(ResourceName prefabToFind) {
		return null;
	}

	override SCR_EntityCatalogEntry GetCatalogEntry(int index) {
		return null;
	}

	override int GetEntityListWithLabel(EEditableEntityLabel label, notnull out array<SCR_EntityCatalogEntry> filteredEntityList) {
		return 0;
	}

	override int GetFullFilteredEntityListWithLabels(notnull out array<SCR_EntityCatalogEntry> filteredEntityList, array<EEditableEntityLabel> includedLabels = null, array<EEditableEntityLabel> excludedLabels = null, bool needsAllIncluded = true) {
		return 0;
	}

	override int GetEntityListWithData(typename dataClass, notnull out array<SCR_EntityCatalogEntry> filteredEntityList, out array<SCR_BaseEntityCatalogData> dataList = null) {
		return 0;
	}

	override void MergeCatalogs(notnull SCR_EntityCatalog catalogToMerge) {
		return;
	}
}

[BaseContainerProps(configRoot: true), SCR_BaseContainerCustomEntityCatalogCatalog(EEntityCatalogType, "m_eEntityCatalogType", "m_aEntityEntryList", "m_aMultiLists")]
sealed modded class SCR_EntityCatalogMultiList {
	sealed override int GetEntityList(notnull out array<SCR_EntityCatalogEntry> entityList) {
		return 0;
	}

	sealed override protected void InitCatalog() {
		m_aEntityEntryList.Clear();
		m_mPrefabIndexes.Clear();
		m_aMultiLists.Clear();
		return;
	}

	sealed override SCR_EntityCatalogEntry GetEntryWithPrefab(ResourceName prefabToFind) {
		return null;
	}

	sealed override SCR_EntityCatalogEntry GetCatalogEntry(int index) {
		return null;
	}

	sealed override int GetEntityListWithLabel(EEditableEntityLabel label, notnull out array<SCR_EntityCatalogEntry> filteredEntityList) {
		return 0;
	}

	sealed override int GetFullFilteredEntityListWithLabels(notnull out array<SCR_EntityCatalogEntry> filteredEntityList, array<EEditableEntityLabel> includedLabels = null, array<EEditableEntityLabel> excludedLabels = null, bool needsAllIncluded = true) {
		return 0;
	}

	sealed override int GetEntityListWithData(typename dataClass, notnull out array<SCR_EntityCatalogEntry> filteredEntityList, out array<SCR_BaseEntityCatalogData> dataList = null) {
		return 0;
	}

	sealed override void MergeCatalogs(notnull SCR_EntityCatalog catalogToMerge) {
		return;
	}
}

[BaseContainerProps(), BaseContainerCustomDoubleCheckIntResourceNameTitleField("m_bEnabled", "m_sEntityPrefab", 1, "%1", "DISABLED - %1")]
modded class SCR_EntityCatalogEntry {
	sealed override ResourceName GetPrefab() {
		return string.Empty;
	}

	sealed override void InitEntry(notnull SCR_EntityCatalog catalog, int catalogIndex) {
		return;
	}

	sealed override void PostInitEntry(SCR_EntityCatalog catalog) {
		return;
	}
}

sealed modded class SCR_EditableMineComponent {
	sealed override protected void ActivateMine() {
		return;
	}

	sealed override bool Destroy(int editorPlayerID) {		
		IEntity eOwner = GetOwner();
		if (!IsServer() || !eOwner)
			return false;
		
		SCR_PressureTriggerComponent pressureTriggerComponent = SCR_PressureTriggerComponent.Cast(eOwner.FindComponent(SCR_PressureTriggerComponent));
		if (pressureTriggerComponent)
		{
			SetInstigator(editorPlayerID);
			pressureTriggerComponent.TriggerManuallyServer();
			return true;
		}

		return false;
	}
}

modded class SCR_BaseTriggerComponent {
	override void ActivateTrigger() {
		IEntity eOwner = GetOwner();
		if (!eOwner) return;
		GenericEntity owner = GenericEntity.Cast(eOwner);
		if (!owner) return;
		RplComponent rplComponent = RplComponent.Cast(owner.FindComponent(RplComponent));
		if (!rplComponent || rplComponent.IsProxy())
			return;

		auto garbageSystem = SCR_GarbageSystem.GetByEntityWorld(owner);
		if (garbageSystem)
			garbageSystem.Withdraw(owner);

		SetLive();
		m_bActivated = true;
		ShowFuse();
		Replication.BumpMe();
	}
}

sealed modded class SCR_PlayerControllerCommandingComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_RequestExecuteCommand(int commandIndex, RplId cursorTargetID, RplId groupRplID, vector targetPoisition) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlayerControllerCommandingComponent] RPC_RequestExecuteCommand", eOwner);
		super.RPC_RequestExecuteCommand(commandIndex, cursorTargetID, groupRplID, targetPoisition);
	}
}

modded class SCR_CharacterInventoryStorageComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override void EPF_Rpc_UpdateQuickSlotItems(array<RplId> rplIds) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterInventoryStorageComponent] EPF_Rpc_UpdateQuickSlotItems", eOwner);
		super.EPF_Rpc_UpdateQuickSlotItems(rplIds);
	}
}


modded class SCR_AttackTaskEntity {
	void SCR_AttackTaskEntity(IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_AttackTaskEntity] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 10, false, this);
		}
	}

}

modded class SCR_ExtendedTask {
	void SCR_ExtendedTask(IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_ExtendedTask] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 10, false, this);
		}
	}
}

modded class SCR_Task {
	void SCR_Task(IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_Task] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 10, false, this);
		}
	}

	override bool AddOwnerExecutor(SCR_TaskExecutor executor) {
		return false;
	}

	override protected void AddOwnerExecutor_Proxy(SCR_TaskExecutor executor) {
		return;
	}

	override void SetTaskPosition(vector position) {
		return;
	}

	override void SetTaskState(SCR_ETaskState state) {
		return;
	}

	override protected void WriteExecutor(ScriptBitWriter writer, SCR_TaskExecutor executor) {
		return;
	}

	override protected void InitializeData() {
		return;
	}

	override protected void ConnectToTaskSystem() {
		return;
	}

	override void EOnInit(IEntity owner) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddTaskAssigneePlayer(SCR_TaskExecutorPlayer executor, int requesterID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddTaskAssigneeEntity(SCR_TaskExecutorEntity executor, int requesterID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddTaskAssigneeGroup(SCR_TaskExecutorGroup executor, int requesterID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddOwnerFactionKey(FactionKey factionKey) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddOwnerGroupID(int groupID) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddOwnerExecutorPlayer(SCR_TaskExecutorPlayer executor) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddOwnerExecutorEntity(SCR_TaskExecutorEntity executor) {
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	override protected void Rpc_AddOwnerExecutorGroup(SCR_TaskExecutorGroup executor) {
		return;
	}
	
}

modded class SCR_TaskSystem {
	override static void InitInfo(WorldSystemInfo outInfo) {
		Print("[SCR_TaskSystem] InitInfo " + this);
	}

	override bool CanTaskBeAssignedTo(notnull SCR_Task task, notnull SCR_TaskExecutor executor) {
		return false;
	}

	override void AssignTask(notnull SCR_Task task, notnull SCR_TaskExecutor executor, bool force = false, int requesterID = 0) {
		return;
	}

	override void SetTaskState(notnull SCR_Task task, SCR_ETaskState state) {
		return;
	}

	override void SetTaskProgress(notnull SCR_Task task, float percentage) {
		return;
	}

	override void SetTaskOwnership(notnull SCR_Task task, SCR_ETaskOwnership ownership) {
		return;
	}

	override void SetTaskVisibility(notnull SCR_Task task, SCR_ETaskVisibility visibility) {
		return;
	}

	override void AddTaskFaction(notnull SCR_Task task, FactionKey factionKey) {
		return;
	}

	override void AddTaskGroup(notnull SCR_Task task, int groupID) {
		return;
	}

	override void AddTaskExecutor(notnull SCR_Task task, notnull SCR_TaskExecutor executor) {
		return;
	}

	override void MoveTask(notnull SCR_Task task, vector destination) {
		return;
	}

	override SCR_Task CreateTask(ResourceName taskResourceName, string taskID, string name, string desc, vector position = vector.Zero, int playerId = -1) {
		return null;
	}

	override void Diag_CreateTask() {
		return;
	}

	override void Diag_Task(notnull SCR_Task task, int index, int subIndex = -1) {
		return;
	}

	override static SCR_TaskExecutor TaskExecutorFromPlayerID(int playerID) {
		return null;
	}
	
	override static SCR_TaskExecutor TaskExecutorFromEntity(IEntity ent) {
		return null;
	}

	override static SCR_TaskExecutor TaskExecutorFromGroup(int groupID) {
		return null;
	}

}

modded class SCR_BaseDebrisSmallEntity {
	void SCR_BaseDebrisSmallEntity(IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			//Print("[SCR_BaseDebrisSmallEntity] SUS SPAWN " + this);
			//Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
		}
	}
}

modded class Tree {
	void Tree (IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[Tree] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
		}
	}
}

modded class SCR_AIWaypoint {
	void SCR_AIWaypoint (IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_AIWaypoint] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
		}
	}
}

sealed modded class SCR_AIWorld {
	void SCR_AIWorld (IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[SCR_AIWorld] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
		}
	}
}

modded class SCR_BaseTriggerEntity {
	void SCR_BaseTriggerEntity (IEntitySource src, IEntity parent) {
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		//Print("[SCR_BaseTriggerEntity] init " + this);
		string dumpstring = string.Empty;
		Debug.DumpStack(dumpstring);
		if (!dumpstring.Contains("RL_Utils.c")) {
			float currentTime = world.GetWorldTime();
			if (currentTime > 1000) {
				Print("[SCR_BaseTriggerEntity] SUS SPAWN " + this);
				Print(dumpstring);
				GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
			}
		}
	}
}

modded class SCR_CameraBase {
	static int m_iLastReport = 0;

	sealed void SCR_CameraBase (IEntitySource src, IEntity parent) {
		Print("[SCR_CameraBase] init " + this);
		string dumpstring = string.Empty;
		Debug.DumpStack(dumpstring);
		if (!dumpstring.Contains("RL_RespawnComponent.c") && !dumpstring.Contains("SCR_CameraEditorComponent.c")) {
			Print("[SCR_CameraBase] SUS SPAWN DELTING " + this);
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);

			SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
			if (character && !character.IsDeleted()) {
				int timestamp = System.GetUnixTime();
				if (timestamp > (m_iLastReport + 30)) {
					m_iLastReport = timestamp;
					JsonSaveContext jsonData = new JsonSaveContext();
					jsonData.WriteValue("location", character.GetOrigin().ToString());
					jsonData.WriteValue("type", "Sus Camera spawn detected");

					character.PlayerLog("Cheater", jsonData.SaveToString());
				}
			}
		}
		Print(dumpstring);
	}
}

modded class SCR_CameraEditorComponent {
	override protected void CreateCamera() {
		Print("[SCR_CameraEditorComponent] CreateCamera");
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		Debug.DumpStack();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) super.CreateCamera();
	}
}

[BaseContainerProps(configRoot: true)]
sealed modded class SCR_EditorManagerCore {
	sealed override protected void OnPlayerRoleChange(int playerId, EPlayerRole roleFlags) {
		Print("[SCR_EditorManagerCore] OnPlayerRoleChange");
		SCR_EditorManagerEntity editorManager = GetEditorManager(playerId);
		if (editorManager) {
			EEditorModeFlag flags;
		
			//--- Game running in Workbench and player ID is host
#ifdef WORKBENCH
			if (playerId == SCR_PlayerController.GetLocalPlayerId()) flags |= EEditorModeFlag.WORKBENCH;
			if (SCR_Global.IsAdminRole(roleFlags) && Replication.IsRunning()) flags |= EEditorModeFlag.ADMIN;
#else
			IEntity player = SCR_PossessingManagerComponent.GetPlayerMainEntity(playerId);
			if (!player || player.IsDeleted()) return;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
			Debug.DumpStack();
			//--- User is admin in multiplayer (suppress it in SP to avoid MP-specific modes)
			if ((character && character.GetAdminLevel() > 0) && SCR_Global.IsAdminRole(roleFlags) && Replication.IsRunning()) flags |= EEditorModeFlag.ADMIN;
#endif
			EEditorMode modes = GetBaseModes(flags, true);
			editorManager.SetEditorModes(EEditorModeAccess.ROLE, modes, false);
		}
	}
}

sealed modded class SCR_ExposedFeetDamageEffect {
	override void EOnFrame(float timeSlice, SCR_ExtendedDamageManagerComponent dmgManager) { }	
	override static HitZone FindFootHitZone(notnull SCR_CharacterDamageManagerComponent dmgManager, ECharacterHitZoneGroup group = ECharacterHitZoneGroup.RIGHTLEG) { return null; }
	override void OnEffectAdded(SCR_ExtendedDamageManagerComponent dmgManager) { }
	override void OnEffectRemoved(SCR_ExtendedDamageManagerComponent dmgManager) { }
	override protected void TryTripCharacter(notnull ChimeraCharacter character) { }
	override protected void ApplyMobilityLimits(notnull SCR_ExtendedDamageManagerComponent dmgManager) { }
	override protected bool IsMoving(out bool isMovingFast = false) { return false; }
}

modded class SCR_TaskListUIComponent {
	override void FocusOnEntry(SCR_Task task = null) { }
	override void RefreshTaskList() { }
}

modded class SCR_InventoryStorageBaseUI {
	override void UpdateSlotUI(ResourceName itemPrefab) {
		array<IEntity> pItemsInStorage = {};

		BaseInventoryStorageComponent storage = GetCurrentNavigationStorage();
	
		GetAllItems(pItemsInStorage, storage);

		//! key - ui slot id
		//! value - tuple3 container:
		//! {
		//! 	param1 - old stack size
		//! 	param2 - new stack size
		//! 	param3 - last item in stack
		//! }
		map<int, ref Tuple3<int, int, InventoryItemComponent>> changeMap = new map<int, ref Tuple3<int, int, InventoryItemComponent>>();
		foreach (int slotId, SCR_InventorySlotUI slot : m_aSlots) {
			if (!slot || !slot.GetInventoryItemComponent() || !slot.GetInventoryItemComponent().GetOwner() || !slot.GetInventoryItemComponent().GetOwner().GetPrefabData() || slot.GetInventoryItemComponent().GetOwner().GetPrefabData().GetPrefabName() != itemPrefab) continue; // fix base game virtual machine exception noobs

			changeMap.Set(slotId, new Tuple3<int, int, InventoryItemComponent>(slot.GetStackNumber(), 0, null));
		}

		InventoryItemComponent iic;
		Tuple3<int, int, InventoryItemComponent> stackChange;
		foreach (IEntity item : pItemsInStorage) {
			if (!item || item.GetPrefabData().GetPrefabName() != itemPrefab) continue;

			iic = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			int slotId = FindItem(iic);
			stackChange = changeMap.Get(slotId);
			if (!stackChange) continue;

			stackChange.param2++;
			stackChange.param3 = iic; // keep the reference to the last item in the stack
		}

		SCR_InventorySlotUI slot;
		foreach (int slotId, Tuple3<int, int, InventoryItemComponent> finalChange : changeMap) {
			if (!finalChange || finalChange.param1 == finalChange.param2) continue;

			m_aSlots[slotId].UpdateInventorySlot(finalChange.param3, finalChange.param2);
		}
	}
}

modded class SCR_SupportStationManagerComponent {
	override void AddSupportStation(SCR_BaseSupportStationComponent supportStation) {
		if (!supportStation) return;
		
		if (supportStation.GetSupportStationType() == ESupportStationType.NONE) {
			Print("Cannot add SupportStation of type NONE! Make sure to overwrite GetSupportStationType() in inherited class.", LogLevel.ERROR);
			return;
		}

		array<SCR_BaseSupportStationComponent> supportStations = {};
		GetArrayOfSupportStationType(supportStation.GetSupportStationType(), supportStations);

		//~ Already in list
		if (supportStations.Contains(supportStation)) return;

		for (int i = 0, count = supportStations.Count(); i < count; i++) {
			if (!supportStation || count != supportStations.Count() || !supportStations[i]) return;
			//~ Make sure it is added near the at priority in the array
			if (supportStation.GetSupportStationPriority() >= supportStations[i].GetSupportStationPriority())
			{
				//~ Insert in list at the correct location
				m_mSupportStations[supportStation.GetSupportStationType()].InsertAt(supportStation, i);
				return;
			}
		}

		//~ Add to last position in array as loop above did not add it
		m_mSupportStations[supportStation.GetSupportStationType()].Insert(supportStation);
	}
}
