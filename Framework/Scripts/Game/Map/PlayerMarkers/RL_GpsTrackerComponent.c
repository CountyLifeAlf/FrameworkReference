//! Marks an item as a GPS Tracker for player map markers. Items are identified by component, not by prefab,
//! so the temporary Bodycam-based tracker and a later dedicated model both qualify.
class RL_GpsTrackerComponentClass : ScriptComponentClass {}

class RL_GpsTrackerComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	//! GPS Trackers, and bodycams (which double as a GPS)
	static bool IsGpsItem(IEntity item)
	{
		return item && (item.FindComponent(RL_GpsTrackerComponent) || item.FindComponent(RL_BodycamComponent));
	}
}

//! Inventory search for any item that counts as a GPS
class RL_GpsTrackerPredicate : InventorySearchPredicate
{
	override protected bool IsMatch(BaseInventoryStorageComponent storage, IEntity item, array<GenericComponent> queriedComponents, array<BaseItemAttributeData> queriedAttributes)
	{
		return RL_GpsTrackerComponent.IsGpsItem(item);
	}
}
