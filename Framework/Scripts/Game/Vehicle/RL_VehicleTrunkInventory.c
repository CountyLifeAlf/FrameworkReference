//! Narcos: opening a vehicle's inventory from outside opens its trunk, and closing the inventory shuts it again
//! (Evo X, 2026-11-11: no separate trunk prompt). The vanilla storage action runs only on the player's machine, so the
//! request reaches the server through the player's own inventory manager, and the trunk state replicates through
//! RL_VehicleManagerComponent's panel bit (RL_VehicleManagerPanels.c). A vehicle whose procedural animation has no
//! TrunkOpen signal ignores it. With two players at one trunk, the first to close their inventory shuts it.
modded class SCR_InventoryStorageManagerComponent
{
	protected IEntity m_RL_TrunkVehicle;	// owner client: the vehicle whose trunk this inventory opened

	//------------------------------------------------------------------------------------------------
	//! Owner client, from SCR_OpenVehicleStorageAction after it opened the vehicle's inventory.
	void RL_OpenVehicleTrunk(IEntity vehicle)
	{
		if (!vehicle || !vehicle.FindComponent(RL_VehicleManagerComponent))
			return;

		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character || character.IsInVehicle())
			return;

		// the inventory itself stays shut then (OpenInventory override)
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if (eventManager && eventManager.IsStorageBlockedPreRestart())
			return;

		m_RL_TrunkVehicle = vehicle;
		Rpc(RpcAsk_RL_SetVehicleTrunk, EPF_NetworkUtils.GetRplId(vehicle), true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnInventoryMenuClosed()
	{
		if (m_RL_TrunkVehicle)
		{
			if (!m_RL_TrunkVehicle.IsDeleted())
				Rpc(RpcAsk_RL_SetVehicleTrunk, EPF_NetworkUtils.GetRplId(m_RL_TrunkVehicle), false);

			m_RL_TrunkVehicle = null;
		}

		super.OnInventoryMenuClosed();
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Refusals are quiet: lag or a vehicle rolling away can reach them legitimately. The panel setter refuses
	//! opening a locked vehicle.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RL_SetVehicleTrunk(RplId vehicleId, bool open)
	{
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleId);
		if (!vehicle)
			return;

		RL_VehicleManagerComponent manager = RL_VehicleManagerComponent.Cast(vehicle.FindComponent(RL_VehicleManagerComponent));
		if (!manager)
			return;

		// 12 m from the vehicle origin covers the rear of a bus. A literal, not a const: the Game module is at its
		// limit for initialised constants.
		IEntity user = GetOwner();
		if (!user || vector.DistanceSq(user.GetOrigin(), vehicle.GetOrigin()) > 144)
			return;

		manager.RL_SetPanelOpen_S(RL_EVehiclePanel.TRUNK, open, true);
	}
}
