[EPF_ComponentSaveDataType(RL_BatteryComponent), BaseContainerProps()]
class RL_BatteryComponentSaveDataClass : EPF_ComponentSaveDataClass
{
}

[EDF_DbName()]
class RL_BatteryComponentSaveData : EPF_ComponentSaveData
{
	float m_fCharge;

	//------------------------------------------------------------------------------------------------
	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_BatteryComponent battery = RL_BatteryComponent.Cast(component);
		if (!battery)
			return EPF_EReadResult.ERROR;

		m_fCharge = battery.GetCharge();

		// A full battery is the prefab default, so it needs no record
		if (m_fCharge >= 1)
			return EPF_EReadResult.DEFAULT;

		return EPF_EReadResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_BatteryComponent battery = RL_BatteryComponent.Cast(component);
		if (!battery)
			return EPF_EApplyResult.ERROR;

		battery.SetCharge(m_fCharge);
		return EPF_EApplyResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	override bool Equals(notnull EPF_ComponentSaveData other)
	{
		RL_BatteryComponentSaveData otherData = RL_BatteryComponentSaveData.Cast(other);
		return otherData && float.AlmostEqual(m_fCharge, otherData.m_fCharge);
	}
}
