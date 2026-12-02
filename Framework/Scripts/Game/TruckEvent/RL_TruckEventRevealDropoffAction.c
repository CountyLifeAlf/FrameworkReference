class RL_TruckEventRevealDropoffAction : ScriptedUserAction {
	protected IEntity m_eDropOffMarker;
	protected vector m_vDropoffPosition = vector.Zero;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Reveal Dropoff Location", pUserEntity);
		if (Replication.IsServer()) return;
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(pOwnerEntity);
		if (!truckEventComponent) return;

		if (!truckEventComponent.HasDropoffLocation()) return;

		vector dropoffPosition = truckEventComponent.GetDropoffLocation();
		if (dropoffPosition == m_vDropoffPosition && m_eDropOffMarker) return;
		m_vDropoffPosition = dropoffPosition;

		string markerText = "Chemical Truck Dropoff";
		m_eDropOffMarker = RL_MapUtils.CreateMarkerClient(dropoffPosition, markerText, "TRUCK", Color.Orange, 1800000, RL_MARKER_TYPE.Generic);

		RL_Utils.Notify("Dropoff location marked on your map", "TRUCK", 5, RL_NotificationType.SUCCESS);
	}

	override bool CanBeShownScript(IEntity user) {
		IEntity owner = GetOwner();
		if (!super.CanBeShownScript(user) || !owner || owner.IsDeleted()) return false;

		Vehicle truck = Vehicle.Cast(owner);
		if (!truck) return false;

		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(truck);
		if (vehicleManagerComponent && vehicleManagerComponent.IsLocked()) return false;

		SCR_VehicleDamageManagerComponent damageManager = RL_Comp<SCR_VehicleDamageManagerComponent>.Find(truck);
		if (damageManager && damageManager.GetState() == EDamageState.DESTROYED) return false;

		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
		if (!truckEventComponent) return false;

		return truckEventComponent.HasDropoffLocation();
	}

	override bool CanBePerformedScript(IEntity user) { return CanBeShownScript(user); }

	override bool GetActionNameScript(out string outName) {
		outName = "Reveal Dropoff Location";
		return true;
	}

	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return true; }
}
