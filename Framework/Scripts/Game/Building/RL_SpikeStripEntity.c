[EntityEditorProps(category: "GameScripted/Building", description: "SPikestrip")]
class RL_SpikeStripEntityClass: SCR_BaseTriggerEntityClass {}

class RL_SpikeStripEntity: SCR_BaseTriggerEntity {
	override void EOnInit(IEntity owner) {
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer()) return;

		AddClassType(Vehicle);
		GetOnActivate().Insert(OnVehicleActivate);
	}

	protected void OnVehicleActivate(IEntity ent) {
		if (!ent || ent.IsDeleted()) return;
		if (!Vehicle.Cast(ent)) return;

		DamageVehicleWheels_S(ent);
		SetVehicleFuelToZero_S(ent);
	}

	protected void DamageVehicleWheels_S(IEntity vehicle) {
		Print("[RL_SpikeStripEntity] DamageVehicleWheels_S");
		if (!Replication.IsServer() || !vehicle) return;
		SCR_VehicleDamageManagerComponent damageManager = FindVehicleDamageManager_S(vehicle);
		if (!damageManager) return;

		array<HitZone> wheelHitZones = {};
		damageManager.GetHitZonesOfGroup(EVehicleHitZoneGroup.WHEELS, wheelHitZones);

		if (!wheelHitZones || wheelHitZones.IsEmpty()) return;
		foreach (HitZone hitZone: wheelHitZones) {
			SCR_WheelHitZone wheelHitZone = SCR_WheelHitZone.Cast(hitZone);
			if (!wheelHitZone || wheelHitZone.GetWheelIndex() < 0) continue;
			PunctureWheelHitZone_S(wheelHitZone);
		}
	}

	protected bool PunctureWheelHitZone_S(SCR_WheelHitZone wheelHitZone) {
		if (!wheelHitZone) return false;

		float punctureThreshold = wheelHitZone.GetDamageStateThreshold(SCR_EWheelDamageState.PUNCTURED);
		float targetHealthScaled = punctureThreshold - 0.01;

		if (targetHealthScaled < 0) targetHealthScaled = 0;
		if (wheelHitZone.GetHealthScaled() <= targetHealthScaled) return false;

		wheelHitZone.SetHealthScaled(targetHealthScaled);
		return true;
	}

	protected void SetVehicleFuelToZero_S(IEntity vehicle) {
		if (!Replication.IsServer() || !vehicle) return;
		SCR_FuelManagerComponent fuelManager = SCR_FuelManagerComponent.Cast(vehicle.FindComponent(SCR_FuelManagerComponent));
		if (!fuelManager) return;

		float targetFuelPercentage = 0.03;
		float maxFuel = fuelManager.GetTotalMaxFuel();
		if (maxFuel <= 0) return;

		float currentFuelPercentage = fuelManager.GetTotalFuel() / maxFuel;
		if (currentFuelPercentage <= targetFuelPercentage) return;

		fuelManager.SetTotalFuelPercentage(targetFuelPercentage);
	}

	protected SCR_VehicleDamageManagerComponent FindVehicleDamageManager_S(IEntity vehicle) {
		Vehicle veh = Vehicle.Cast(vehicle);
		if (!veh || veh.IsDeleted()) return null;
		return SCR_VehicleDamageManagerComponent.Cast(veh.GetDamageManager());
	}
}