[EPF_ComponentSaveDataType(RL_LicensePlateComponent), BaseContainerProps()]
class RL_LicensePlateComponentSaveDataClass: EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_LicensePlateComponentSaveData: EPF_ComponentSaveData {
    
  string m_sPlateText;
  int m_iVIN;
  string m_sOwnerId;
  string m_sOwnerName;
  string m_sVehiclePrefab;
  RL_ELicensePlateType m_ePlateType;

  override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
    RL_LicensePlateComponent plateComp = RL_LicensePlateComponent.Cast(component);
    if (!plateComp)
      return EPF_EReadResult.ERROR;

    m_sPlateText = plateComp.GetPlateText();
    m_iVIN = plateComp.GetVIN();
    m_sOwnerId = plateComp.GetOwnerId();
    m_sOwnerName = plateComp.GetOwnerName();
    m_sVehiclePrefab = plateComp.GetVehiclePrefab();
    m_ePlateType = plateComp.GetPlateType();
    return EPF_EReadResult.OK;
  }

  override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
    RL_LicensePlateComponent plateComp = RL_LicensePlateComponent.Cast(component);
    if (!plateComp)
      return EPF_EApplyResult.ERROR;

    plateComp.SetPlateData_S(m_sPlateText, m_iVIN, m_sOwnerId, m_sOwnerName, m_sVehiclePrefab, m_ePlateType);
    return EPF_EApplyResult.OK;
  }

  override bool Equals(notnull EPF_ComponentSaveData other) {
    RL_LicensePlateComponentSaveData otherData = RL_LicensePlateComponentSaveData.Cast(other);
    return otherData && 
      m_sPlateText == otherData.m_sPlateText &&
      m_iVIN == otherData.m_iVIN &&
      m_sOwnerId == otherData.m_sOwnerId &&
      m_sOwnerName == otherData.m_sOwnerName &&
      m_sVehiclePrefab == otherData.m_sVehiclePrefab &&
      m_ePlateType == otherData.m_ePlateType;
  }
}
