[EPF_ComponentSaveDataType(RL_TruckEventComponent), BaseContainerProps()]
class RL_TruckEventComponentSaveDataClass : EPF_ComponentSaveDataClass { }

[EDF_DbName()]
class RL_TruckEventComponentSaveData : EPF_ComponentSaveData {
	vector m_vDropoffPosition;
	bool m_bHasDropoffLocation;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_TruckEventComponent oldComponent = RL_TruckEventComponent.Cast(component);
		if (oldComponent) {
			m_vDropoffPosition = oldComponent.GetDropoffLocation();
			m_bHasDropoffLocation = oldComponent.HasDropoffLocation();
		}

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_TruckEventComponent oldComponent = RL_TruckEventComponent.Cast(component);
		if (oldComponent && m_bHasDropoffLocation) oldComponent.SetDropoffLocation(m_vDropoffPosition);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_TruckEventComponentSaveData otherData = RL_TruckEventComponentSaveData.Cast(other);
		return otherData && (m_vDropoffPosition == otherData.m_vDropoffPosition) && (m_bHasDropoffLocation == otherData.m_bHasDropoffLocation);
	}
}
