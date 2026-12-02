modded class SCR_CampaignFactionCommanderPlayerComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override 	protected void RpcAsk_CreateCampaignMilitaryBaseTask(ResourceName taskPrefab, int assigneeId, int factionIndex, int baseCallsign, vector positionOffset) {
		Print("[SCR_CampaignFactionCommanderPlayerComponent] RpcAsk_CreateCampaignMilitaryBaseTask");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_CheatCommander(int playerId) {
		Print("[SCR_CampaignFactionCommanderPlayerComponent] RpcAsk_CheatCommander");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_SetSuppliesLimit(int baseCallsign, float value) {
		Print("[SCR_CampaignFactionCommanderPlayerComponent] RpcAsk_SetSuppliesLimit");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_SetReservedSupplyAmount(int baseCallsign, float value) {
		Print("[SCR_CampaignFactionCommanderPlayerComponent] RpcAsk_SetReservedSupplyAmount");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_SetSupplyRequestExecutionPriority(int baseCallsign, int priority) {
		Print("[SCR_CampaignFactionCommanderPlayerComponent] RpcAsk_SetSupplyRequestExecutionPriority");
		return;
	}
}
modded class SCR_GroupTaskManagerComponent
{
	override bool CanCreateNewTaskWithClassName(string taskClassName, notnull Faction faction)
	{
		return false;
	}
}

modded class SCR_FactionCommanderPlayerComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_CreateRequestedTask(string taskPrefab, vector destination, int requesterGroupId, int assigneeId) {
		Print("[SCR_FactionCommanderPlayerComponent] RpcAsk_CreateRequestedTask");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_CreateTask(string taskPrefab, int assigneeId, vector destination, int factionIndex) {
		Print("[SCR_FactionCommanderPlayerComponent] RpcAsk_CreateTask");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_AssignGroupToTask(int groupId, string taskId) {
		Print("[SCR_FactionCommanderPlayerComponent] RpcAsk_AssignGroupToTask");
		return;
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_CancelTask(string taskId) {
		Print("[SCR_FactionCommanderPlayerComponent] RpcAsk_CancelTask");
		return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_FinishTask(string taskId) {
		Print("[SCR_FactionCommanderPlayerComponent] RpcAsk_FinishTask");
		return;
	}
}

/*
modded class SCR_EditableCharacterComponent
{
	override void SetTransform(vector transform[4], bool changedByUser = false)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !eOwner.GetWorld()) return;
		//--- Make sure characters don't fall through ground
		transform[3][1] = Math.Max(transform[3][1], eOwner.GetWorld().GetSurfaceY(transform[3][0], transform[3][2]));
		
		//--- Move out of a vehicle
		CompartmentAccessComponent compartmentAccess = CompartmentAccessComponent.Cast(eOwner.FindComponent(CompartmentAccessComponent));
		if (compartmentAccess && compartmentAccess.IsInCompartment())
		{
			IEntity eCompartmentOwner = compartmentAccess.GetOwner();
			if (!eCompartmentOwner || eCompartmentOwner.IsDeleted()) return;
			//~Todo: The delay is not ideal. It would need to be checked if all characters are dragged out of the vehicle in some other way
			//Unregister from vehicle on next frame (checks with delay as all characters might be dragged out at the same time and it would think the vehicle is still occupied)
			Print("fucky SCR_EditableCharacterComponent thing");//idk this is the only change cuz shit null here dog

			SCR_EditableEntityComponent eVehicle = GetVehicle();
			if (!eVehicle) return;
			IEntity eVehicleOwner = eVehicle.GetOwner();
			if (!eVehicleOwner || eVehicleOwner.IsDeleted()) return;

			if (IsServer())
				GetGame().GetCallqueue().CallLater(RemoveUsableVehicle, 100, false, eVehicleOwner, true);

			//~ If moved out vehicle by GM. Check if player or possessed. If true send teleport feedback request
			if (changedByUser && IsPlayerOrPossessed())
				Rpc(PlayerTeleportedFeedback, false);

			// Get out of vehicle 
			RplComponent slotRplComponent = RplComponent.Cast(eCompartmentOwner.FindComponent(RplComponent));
			if (!slotRplComponent) return;
			RplId slotEntityID = slotRplComponent.Id();
			if (!slotEntityID) return;
			
			Rpc(GetOutVehicleOwner, slotEntityID, transform);

			return;
		}

		super.SetTransform(transform, changedByUser);
	}
}
*/

modded class SCR_WeaponInfo
{
	override protected void DisplayOnResumed()
	{
		super.DisplayOnResumed();
		
		Show(m_WeaponState && m_WeaponState.m_Weapon, UIConstants.FADE_RATE_SLOW); // Pausing hides this display thus we should show it again when it is resumed
	}

	// move weapon info panel up to prevent mag being over timestamp
	override protected void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
		if (!m_Widgets || !m_Widgets.m_wWeaponInfoPanel) return;

		FrameSlot.SetPosY(m_Widgets.m_wWeaponInfoPanel, FrameSlot.GetPosY(m_Widgets.m_wWeaponInfoPanel) - 50);
	}
}

modded class EPF_SlotManagerComponentSaveData
{
	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		if(!component || !attributes) return EPF_EReadResult.ERROR;
		return super.ReadFrom(owner, component, attributes);
	}
	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		if(!component) return EPF_EApplyResult.ERROR;
		SlotManagerComponent slotManager = SlotManagerComponent.Cast(component);
		array<EntitySlotInfo> outSlotInfos();
		slotManager.GetSlotInfos(outSlotInfos);

		EPF_EApplyResult result = EPF_EApplyResult.OK;
		foreach (EPF_PersistentEntitySlot persistentSlot : m_aSlots) {
			EntitySlotInfo slot = slotManager.GetSlotByName(persistentSlot.m_sName);
			if (!slot) continue;

			if (!persistentSlot.m_pEntity) {
				Print("ERROR: persistentSlot.m_pEntity IsUnset slot=" + persistentSlot + " owner=" + owner);
				continue;
			}

			EPF_EApplyResult slotResult = ApplySlot(slot, persistentSlot.m_pEntity);
			if (slotResult == EPF_EApplyResult.ERROR) return EPF_EApplyResult.ERROR;

			if (slotResult == EPF_EApplyResult.AWAIT_COMPLETION) result = EPF_EApplyResult.AWAIT_COMPLETION;
		}

		return result;
	}
	override static EPF_EApplyResult ApplySlot(EntitySlotInfo entitySlot, EPF_EntitySaveData saveData)
	{
		if(!entitySlot || !saveData) return EPF_EApplyResult.ERROR;
		return super.ApplySlot(entitySlot, saveData);
	}
}
/*
modded class SCR_GroupsManagerComponent
{
	override void OnPlayerReconnected(SCR_ReconnectData reconnectData)
	{
		if(!reconnectData)
		{
			Print("[SCR_ReconnectComponent] OnPlayerReconnected no reconnect data");
			return;
		}
		int playerID = reconnectData.m_iPlayerId;
		SCR_AIGroup group = GetPlayerGroup(playerID);
		if (group)
			return;

		SCR_FactionManager factionManager = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if(!factionManager)
		{
			Print("[SCR_ReconnectComponent] OnPlayerReconnected no faction manager");
			return;
		}
		Faction faction = factionManager.GetPlayerFaction(playerID);
		if (!faction)
			return;

		group = GetFirstNotFullForFaction(faction);
		if (group)
		{
			AddPlayerToGroup(group.GetGroupID(), playerID);
			return;
		}

		group = CreateNewPlayableGroup(faction);
		if (!group)
			return;

		AddPlayerToGroup(group.GetGroupID(), playerID);
	}

}
*/
