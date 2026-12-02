enum RL_EPrisonPlateType
{
	BLANK,
	SILVER,
	GOLDEN,
	WARDENS
}

class RL_PrisonPlateComponentClass : ScriptComponentClass {}

//! Marks an inventory item as a prison plate. Set on the base plate prefabs in Prefabs/PrisonPlateBending;
//! region variants (Lakeside, later Florida) inherit it, so every variant counts without listing prefab names.
class RL_PrisonPlateComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Plate type", enums: ParamEnumArray.FromEnum(RL_EPrisonPlateType))]
	protected RL_EPrisonPlateType m_eType;

	RL_EPrisonPlateType GetPlateType()
	{
		return m_eType;
	}
}

//! Finds every carried item with RL_PrisonPlateComponent, at any storage depth.
class RL_PrisonPlatePredicate : InventorySearchPredicate
{
	void RL_PrisonPlatePredicate()
	{
		QueryComponentTypes.Insert(RL_PrisonPlateComponent);
	}

	override protected bool IsMatch(BaseInventoryStorageComponent storage, IEntity item, array<GenericComponent> queriedComponents, array<BaseItemAttributeData> queriedAttributes)
	{
		return queriedComponents && !queriedComponents.IsEmpty() && RL_PrisonPlateComponent.Cast(queriedComponents[0]) != null;
	}
}
