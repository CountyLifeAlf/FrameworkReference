[EPF_ComponentSaveDataType(RL_VehicleManagerComponent), BaseContainerProps()]
class RL_VehicleManagerComponentSaveDataClass : EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_VehicleManagerComponentSaveData : EPF_ComponentSaveData {
	int m_sGarageId;
	string m_sOwnerId;
	string m_sOwnerName;
	int m_sVehiclePrice;

	// The plate set on the vehicle's plate slots (RL_LicensePlateUtils). The slot plates have no save data of
	// their own, so a vehicle left out over a restart gets its plates back from here. Records saved before
	// these fields existed load with no plate mounted, as before.
	bool m_bPlateMounted;
	string m_sPlateText;
	int m_iPlateVin;
	string m_sPlateOwnerId;
	string m_sPlateOwnerName;
	string m_sPlatePrefab;
	int m_iPlateType;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_VehicleManagerComponent oldComponent = RL_VehicleManagerComponent.Cast(component);
		if (oldComponent) {
			m_sGarageId = oldComponent.m_sGarageId;
			m_sOwnerId = oldComponent.m_sOwnerId;
			m_sOwnerName = oldComponent.m_sOwnerName;
			m_sVehiclePrice = oldComponent.m_iVehiclePrice;
		}

		RL_LicensePlateComponent plate = RL_LicensePlateUtils.FindMountedPlateComponent(owner);
		m_bPlateMounted = plate != null;
		if (plate) {
			m_sPlateText = plate.GetPlateText();
			m_iPlateVin = plate.GetVIN();
			m_sPlateOwnerId = plate.GetOwnerId();
			m_sPlateOwnerName = plate.GetOwnerName();
			m_sPlatePrefab = plate.GetVehiclePrefab();
			m_iPlateType = plate.GetPlateType();
		}

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_VehicleManagerComponent oldComponent = RL_VehicleManagerComponent.Cast(component);
		if (oldComponent) oldComponent.SetProps(m_sGarageId, m_sOwnerId, m_sOwnerName, m_sVehiclePrice);

		if (m_bPlateMounted && !m_sPlateText.IsEmpty()) {
			RL_ELicensePlateType plateType = m_iPlateType;
			RL_LicensePlateUtils.ApplySpawnPlates_S(owner, m_sPlateText, m_iPlateVin, m_sPlateOwnerId, m_sPlateOwnerName, m_sPlatePrefab, plateType);
		}

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_VehicleManagerComponentSaveData otherData = RL_VehicleManagerComponentSaveData.Cast(other);
		if (!otherData) return false;
		if (m_sGarageId != otherData.m_sGarageId || m_sOwnerId != otherData.m_sOwnerId || m_sOwnerName != otherData.m_sOwnerName || m_sVehiclePrice != otherData.m_sVehiclePrice) return false;
		if (m_bPlateMounted != otherData.m_bPlateMounted || m_sPlateText != otherData.m_sPlateText || m_iPlateVin != otherData.m_iPlateVin) return false;
		return m_sPlateOwnerId == otherData.m_sPlateOwnerId && m_sPlateOwnerName == otherData.m_sPlateOwnerName && m_sPlatePrefab == otherData.m_sPlatePrefab && m_iPlateType == otherData.m_iPlateType;
	}
}

class EPF_PersistentVehicle {
	int m_sGarageId;
	string m_sOwnerId;
	string m_sOwnerName;
	int m_sVehiclePrice;

	bool Equals(notnull EPF_PersistentVehicle other) {
		return (m_sGarageId == other.m_sGarageId) && (m_sOwnerId == other.m_sOwnerId) && (m_sOwnerName == other.m_sOwnerName) && (m_sVehiclePrice == other.m_sVehiclePrice);
	}
}
