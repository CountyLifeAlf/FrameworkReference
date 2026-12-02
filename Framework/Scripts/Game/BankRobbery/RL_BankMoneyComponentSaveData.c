[EPF_ComponentSaveDataType(RL_BankMoneyComponent), BaseContainerProps()]
class RL_BankMoneyComponentSaveDataClass: EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_BankMoneyComponentSaveData: EPF_ComponentSaveData {
	int m_iTimeStamp, m_iGrabbedByCid, m_iGrabbedByGangId;
	vector m_vLocation;
	string m_sDrawer;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_BankMoneyComponent moneyBag = RL_BankMoneyComponent.Cast(component);
		if (!moneyBag) return EPF_EReadResult.DEFAULT;

		m_iTimeStamp = moneyBag.GetTimeStamp();
		m_iGrabbedByCid = moneyBag.GetGrabbedByCid();
		m_vLocation = moneyBag.GetLocation();
		m_sDrawer = moneyBag.GetDrawer();
		m_iGrabbedByGangId = moneyBag.GetGrabbedByGangId();
		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_BankMoneyComponent moneyBag = RL_BankMoneyComponent.Cast(component);
		if (!moneyBag) return EPF_EApplyResult.OK;

		moneyBag.SetProps(m_iTimeStamp, m_iGrabbedByCid, m_vLocation, m_sDrawer, m_iGrabbedByGangId);
		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_BankMoneyComponentSaveData otherData = RL_BankMoneyComponentSaveData.Cast(other);
		return otherData && (m_iTimeStamp == otherData.m_iTimeStamp && m_iGrabbedByCid == otherData.m_iGrabbedByCid && m_vLocation == otherData.m_vLocation && m_sDrawer == otherData.m_sDrawer && m_iGrabbedByGangId == otherData.m_iGrabbedByGangId);
	}
}
