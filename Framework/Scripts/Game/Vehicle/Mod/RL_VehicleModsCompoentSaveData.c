[EPF_ComponentSaveDataType(RL_VehicleModsComponent), BaseContainerProps()]
class RL_VehicleModsCompoentSaveDataClass : EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_VehicleModsCompoentSaveData : EPF_ComponentSaveData {
    ref array<string> m_aSlotNames;
    ref array<int> m_aSlotColors;
	int m_iBodyColor = -1;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_VehicleModsComponent vehicleModsComp = RL_VehicleModsComponent.Cast(component);
		if (!vehicleModsComp) return EPF_EReadResult.ERROR;

		vehicleModsComp.GetColors(m_aSlotNames, m_aSlotColors, m_iBodyColor);

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_VehicleModsComponent vehicleModsComp = RL_VehicleModsComponent.Cast(component);
		if (!vehicleModsComp) return EPF_EApplyResult.ERROR;

		vehicleModsComp.ApplyColorsWithAuthority(m_aSlotNames, m_aSlotColors, m_iBodyColor);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_VehicleModsCompoentSaveData otherData = RL_VehicleModsCompoentSaveData.Cast(other);
		return otherData && (m_aSlotNames == otherData.m_aSlotNames && m_aSlotColors == otherData.m_aSlotColors && m_iBodyColor == otherData.m_iBodyColor);
	}
}
