[BaseContainerProps()]
class RL_HouseUpgradeDefinition
{
    [Attribute(defvalue: "0", category: "Info", desc: "Upgrade Type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HouseUpgrades))]
    HouseUpgrades upgradeType;
    
    [Attribute(defvalue: "", category: "Info", desc: "Upgrade Name")]
    string name;
    
    [Attribute(defvalue: "", category: "Info", desc: "Description")]
    string description;
    
    [Attribute(defvalue: "1000", category: "Cost", desc: "Buy Price")]
    int buyPrice;
    
    [Attribute(defvalue: "", category: "Prefab", desc: "Resource Name Prefab")]
    string resourceNamePrefab;

    [Attribute(defvalue: "1", category: "Info", desc: "Only offered where the property has an upgrade spawn point of this type. Untick for upgrades every house (not apartment) can buy, such as the alarm")]
    bool requiresSpawnPoint;

    HouseUpgrades GetUpgradeType() { return upgradeType; }
    bool RequiresSpawnPoint() { return requiresSpawnPoint; }
    string GetName() { return name; }
    string GetDescription() { return description; }
    int GetBuyPrice() { return buyPrice; }
    string GetResourceNamePrefab() { return resourceNamePrefab; }
} 