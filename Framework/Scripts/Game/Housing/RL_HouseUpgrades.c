enum HouseUpgrades
{
	CRAFTING,
	STORAGE,
	PLAYER_SPAWN,
	VEHICLE_SPAWN,
	STORAGE_APARTMENT,
	CRAFTING_APARTMENT,
	BLINDS_HOUSE,
	GARAGE_DOOR_HOUSE,
	HIDDENDOOR_HOUSE,
	ALARM_HOUSE		// stored as its number in housing.upgrades: append new types after it, never reorder
}

[BaseContainerProps(configRoot: true)]
class RL_HouseUpgradeSpawnPoint
{
	[Attribute("0", UIWidgets.ComboBox, "Type of upgrade for this spawn point", "", ParamEnumArray.FromEnum(HouseUpgrades))]
	HouseUpgrades m_eUpgradeType;
	
	[Attribute("", UIWidgets.Object, "Spawn position")]
	ref PointInfo m_SpawnPoint;
	
	HouseUpgrades GetUpgradeType() { return m_eUpgradeType; }
	PointInfo GetSpawnPoint() { return m_SpawnPoint; }
} 