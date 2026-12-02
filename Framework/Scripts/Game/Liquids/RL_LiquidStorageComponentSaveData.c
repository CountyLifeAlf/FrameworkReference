[EPF_ComponentSaveDataType(RL_LiquidStorageComponent), BaseContainerProps()]
class RL_LiquidStorageComponentSaveDataClass : EPF_ComponentSaveDataClass {}

//! Field names are the stored record: m_fCurrentAmount is the oil (from the single-liquid version), m_iLiquidType is kept
//! so old records still read, and m_fGasolineAmount is new (old records load it as 0).
[EDF_DbName()]
class RL_LiquidStorageComponentSaveData : EPF_ComponentSaveData
{
	float m_fMaxCapacity;
	float m_fCurrentAmount;
	int m_iLiquidType;
	float m_fGasolineAmount;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_LiquidStorageComponent storage = RL_LiquidStorageComponent.Cast(component);
		if (!storage) return EPF_EReadResult.ERROR;

		float oil = storage.GetStoredAmount(RL_ELiquidType.OIL);
		float gasoline = storage.GetStoredAmount(RL_ELiquidType.GASOLINE);

		if (oil <= 0 && gasoline <= 0 && storage.GetMaxCapacity() <= 100)
			return EPF_EReadResult.DEFAULT;

		m_fMaxCapacity = storage.GetMaxCapacity();
		m_fCurrentAmount = oil;
		m_fGasolineAmount = gasoline;
		if (oil > 0)
			m_iLiquidType = RL_ELiquidType.OIL;
		else
			m_iLiquidType = RL_ELiquidType.NONE;

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_LiquidStorageComponent storage = RL_LiquidStorageComponent.Cast(component);
		if (!storage) return EPF_EApplyResult.ERROR;

		storage.RestoreState(m_fMaxCapacity, m_fCurrentAmount, m_fGasolineAmount);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other)
	{
		RL_LiquidStorageComponentSaveData otherData = RL_LiquidStorageComponentSaveData.Cast(other);
		if (!otherData) return false;

		return m_fMaxCapacity == otherData.m_fMaxCapacity &&
			m_fCurrentAmount == otherData.m_fCurrentAmount &&
			m_iLiquidType == otherData.m_iLiquidType &&
			m_fGasolineAmount == otherData.m_fGasolineAmount;
	}
}
