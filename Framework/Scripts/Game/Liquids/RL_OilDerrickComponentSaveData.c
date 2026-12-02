[EPF_ComponentSaveDataType(RL_OilDerrickComponent), BaseContainerProps()]
class RL_OilDerrickComponentSaveDataClass : EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_OilDerrickComponentSaveData : EPF_ComponentSaveData
{
	string m_sOwnerCid;
	int m_iTier;
	int m_iLastProductionTime;
	bool m_bIsLocked;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_OilDerrickComponent derrick = RL_OilDerrickComponent.Cast(component);
		if (!derrick) return EPF_EReadResult.ERROR;

		if (!derrick.IsOwned())
			return EPF_EReadResult.DEFAULT;

		m_sOwnerCid = derrick.GetOwnerCid();
		m_iTier = derrick.GetTier();
		m_iLastProductionTime = derrick.GetLastProductionTime();
		m_bIsLocked = derrick.IsLocked();

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_OilDerrickComponent derrick = RL_OilDerrickComponent.Cast(component);
		if (!derrick) return EPF_EApplyResult.ERROR;

		derrick.RestoreState(m_sOwnerCid, m_iTier, m_iLastProductionTime, m_bIsLocked);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other)
	{
		RL_OilDerrickComponentSaveData otherData = RL_OilDerrickComponentSaveData.Cast(other);
		if (!otherData) return false;

		return m_sOwnerCid == otherData.m_sOwnerCid &&
			m_iTier == otherData.m_iTier &&
			m_iLastProductionTime == otherData.m_iLastProductionTime &&
			m_bIsLocked == otherData.m_bIsLocked;
	}
}
