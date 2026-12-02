[BaseContainerProps()]
class RL_LicensePlateUIInfo : SCR_InventoryUIInfo
{
    override string GetInventoryItemDescription(InventoryItemComponent item)
    {
        if (!item) return GetDescription();
        
        IEntity owner = item.GetOwner();
        if (!owner || owner.IsDeleted()) return GetDescription();
        
        RL_LicensePlateComponent plateComp = RL_LicensePlateComponent.Cast(owner.FindComponent(RL_LicensePlateComponent));
        if (!plateComp) return GetDescription();
        
        string plateText = plateComp.GetPlateText();
        if (plateText.IsEmpty()) return GetDescription();
        
        return plateText;
    }
}
