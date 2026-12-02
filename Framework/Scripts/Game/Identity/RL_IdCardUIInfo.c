//! Inventory name/description of an ID card show the name printed on it.
[BaseContainerProps()]
class RL_IdCardUIInfo : SCR_InventoryUIInfo
{
	override string GetInventoryItemName(InventoryItemComponent item)
	{
		RL_IdCardComponent card = FindCard(item);
		if (!card || !card.IsIssued())
			return GetName();
		return string.Format("%1 - %2", GetName(), card.GetFullName());
	}

	override string GetInventoryItemDescription(InventoryItemComponent item)
	{
		RL_IdCardComponent card = FindCard(item);
		if (!card || !card.IsIssued())
			return GetDescription();
		return string.Format("%1\nDOB: %2\nDL %3", card.GetFullName(), card.GetBirthDate(), card.GetCardNumber());
	}

	protected RL_IdCardComponent FindCard(InventoryItemComponent item)
	{
		if (!item)
			return null;
		IEntity owner = item.GetOwner();
		if (!owner || owner.IsDeleted())
			return null;
		return RL_Comp<RL_IdCardComponent>.Find(owner);
	}
}
