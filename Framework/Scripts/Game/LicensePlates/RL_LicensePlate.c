[EntityEditorProps(category: "GameScripted/Misc", description: "License Plate")]
class RL_LicensePlateClass : GenericEntityClass
{
}

//! Entity class of both plate prefabs (inventory item and vehicle slot attachment).
//! Read-only here: plate data is written on the server through RL_LicensePlateComponent.
class RL_LicensePlate : GenericEntity
{
	protected RL_LicensePlateComponent m_PlateComponent;

	//------------------------------------------------------------------------------------------------
	RL_LicensePlateComponent GetPlateComponent()
	{
		if (!m_PlateComponent)
			m_PlateComponent = RL_LicensePlateComponent.Cast(FindComponent(RL_LicensePlateComponent));
		return m_PlateComponent;
	}

	//------------------------------------------------------------------------------------------------
	string GetPlateText()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetPlateText();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	int GetVIN()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetVIN();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	string GetOwnerId()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetOwnerId();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	string GetOwnerName()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetOwnerName();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	string GetVehiclePrefab()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetVehiclePrefab();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	RL_ELicensePlateType GetPlateType()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		if (comp)
			return comp.GetPlateType();
		return RL_ELicensePlateType.CIV;
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicle slot plate currently showing a plate
	bool IsMounted()
	{
		RL_LicensePlateComponent comp = GetPlateComponent();
		return comp && comp.IsMounted();
	}
}
