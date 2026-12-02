class RL_PhoneUtils
{
	//! True when the character carries a phone: any item with the communication-radio component the phone system uses
	//! (base/Cop/Medic variants included) whose storage root is the character itself.
	static bool HasCarriedPhone(SCR_ChimeraCharacter character)
	{
		if (!character) return false;
		InventoryStorageManagerComponent inventory = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventory) return false;

		array<IEntity> phones = {};
		array<typename> radioComponents = {BaseRadioComponent};
		inventory.FindItemsWithComponents(phones, radioComponents, EStoragePurpose.PURPOSE_ANY);
		foreach (IEntity phone : phones)
		{
			if (!phone || phone.IsDeleted()) continue;
			BaseRadioComponent radio = BaseRadioComponent.Cast(phone.FindComponent(BaseRadioComponent));
			if (radio && RL_InventoryUtils.GetStorageHierachyRoot(phone) == character) return true;
		}
		return false;
	}
}
