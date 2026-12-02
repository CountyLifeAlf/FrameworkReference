modded class SCR_ChimeraCharacter {
	protected static const string m_sLockSound = "SOUND_DOORLOCK";
	protected static const int m_iLockRadius = 2;

	void OnLockVehicleHotkey() {
		if (IsDeleted() || IsSpamming() || !RL_Utils.CanPerformAction(this)) return;

		array<IEntity> allNearbyVehicles = RL_Utils.GetNearbyVehicles(GetOrigin(), m_iLockRadius);
		if (!allNearbyVehicles) return;
		foreach (IEntity vehicle : allNearbyVehicles) {
			//Print("[RL_LockCharacter] OnLockVehicleHotkey foreach");
			if (!vehicle || vehicle.IsDeleted()) continue;
			RL_VehicleManagerComponent vehicleComponent = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (vehicleComponent && vehicleComponent.HasVehicleAccess(this)) {
				Print("Toggle Lock");
				if (vehicleComponent.IsLocked()) {
					RL_Utils.Notify("Unlocked", "VEHICLE", 5, RL_NotificationType.SUCCESS);
					PlayCommonSoundLocally(m_sLockSound);
				} else { 
					RL_Utils.Notify("Locked", "VEHICLE", 5, RL_NotificationType.SUCCESS);
					PlayCommonSoundLocally(m_sLockSound);
				}
				RplId vehicleRplId = EPF_NetworkUtils.GetRplId(vehicle);
				if (vehicleRplId && vehicleRplId.IsValid()) {
					Rpc(RpkAsk_SetLockedState, vehicleRplId);
					return;
				}
			}
		}
		RL_Utils.Notify("No vehicle nearby to lock", "VEHICLE", 5, RL_NotificationType.ERROR);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpkAsk_SetLockedState(int vehicleRplId) {
		RL_Utils.LogRpcAsk("RpkAsk_SetLockedState", this);
		if (IsDeleted()) return;
		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!targetEntity || targetEntity.IsDeleted()) return;

		RL_VehicleManagerComponent vehicleComponent = RL_Comp<RL_VehicleManagerComponent>.Find(targetEntity);
		if (!vehicleComponent) return;
		vehicleComponent.SetLockedState(!vehicleComponent.IsLocked());

		Vehicle vehicle = Vehicle.Cast(targetEntity);
		SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(targetEntity);
		if (vehicle && garbageSystem) garbageSystem.ResetLifetime(targetEntity);
	}
}
