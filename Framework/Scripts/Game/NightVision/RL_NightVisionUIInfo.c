//! Battery charge in the inventory tooltip. This is the only place players see it.
[BaseContainerProps()]
class RL_BatteryUIInfo : SCR_InventoryUIInfo
{
	//------------------------------------------------------------------------------------------------
	override string GetInventoryItemDescription(InventoryItemComponent item)
	{
		string description = super.GetInventoryItemDescription(item);
		if (!item)
			return description;

		RL_BatteryComponent battery = RL_BatteryComponent.FromEntity(item.GetOwner());
		if (!battery)
			return description;

		return description + "\nCharge: " + battery.GetChargePercent() + "%";
	}
}

//! Goggles: shows the charge of the battery in the compartment
[BaseContainerProps()]
class RL_NightVisionUIInfo : SCR_InventoryUIInfo
{
	//------------------------------------------------------------------------------------------------
	override string GetInventoryItemDescription(InventoryItemComponent item)
	{
		string description = super.GetInventoryItemDescription(item);
		if (!item)
			return description;

		IEntity owner = item.GetOwner();
		if (!owner)
			return description;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.Cast(owner.FindComponent(RL_NightVisionComponent));
		if (!nightVision)
			return description;

		int percent = nightVision.GetBatteryPercent();
		if (percent < 0)
			return description + "\nBattery: none";

		return description + "\nBattery: " + percent + "%";
	}
}
