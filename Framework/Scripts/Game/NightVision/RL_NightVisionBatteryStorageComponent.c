[ComponentEditorProps(category: "Narcos/NightVision", description: "Battery compartment of night vision goggles: holds one battery")]
class RL_NightVisionBatteryStorageComponentClass : SCR_UniversalInventoryStorageComponentClass
{
}

//! The goggles' own inventory component. It accepts exactly one item carrying RL_BatteryComponent
//! and tells RL_NightVisionComponent on the server when the battery goes in or out.
class RL_NightVisionBatteryStorageComponent : SCR_UniversalInventoryStorageComponent
{
	protected ref array<IEntity> m_aContents = {};

	//------------------------------------------------------------------------------------------------
	RL_BatteryComponent GetBattery()
	{
		m_aContents.Clear();
		GetAll(m_aContents);
		foreach (IEntity item : m_aContents)
		{
			RL_BatteryComponent battery = RL_BatteryComponent.FromEntity(item);
			if (battery)
				return battery;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HoldsOtherThan(IEntity item)
	{
		m_aContents.Clear();
		GetAll(m_aContents);
		foreach (IEntity stored : m_aContents)
		{
			if (stored != item)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!RL_BatteryComponent.FromEntity(item))
			return false;

		if (HoldsOtherThan(item))
			return false;

		return super.CanStoreItem(item, slotID);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanStoreResource(ResourceName resourceName, int slotID)
	{
		if (HoldsOtherThan(null))
			return false;

		Resource resource = Resource.Load(resourceName);
		if (!resource || !resource.IsValid())
			return false;

		if (!SCR_BaseContainerTools.FindComponentSource(resource, RL_BatteryComponent))
			return false;

		return super.CanStoreResource(resourceName, slotID);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanReplaceItem(IEntity nextItem, int slotID)
	{
		if (!RL_BatteryComponent.FromEntity(nextItem))
			return false;

		return super.CanReplaceItem(nextItem, slotID);
	}

	//------------------------------------------------------------------------------------------------
	protected override void OnAddedToSlot(IEntity item, int slotID)
	{
		super.OnAddedToSlot(item, slotID);
		NotifyBatteryChanged();
	}

	//------------------------------------------------------------------------------------------------
	override void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		NotifyBatteryChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyBatteryChanged()
	{
		if (!Replication.IsServer())
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.Cast(owner.FindComponent(RL_NightVisionComponent));
		if (nightVision)
			nightVision.OnBatteryChanged_S();
	}
}
