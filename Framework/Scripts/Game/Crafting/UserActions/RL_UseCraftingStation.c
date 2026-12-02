class RL_UseCraftingStation : ScriptedUserAction
{

	protected RL_CraftingStationComponent FindCraftingStationComponent()
	{
        IEntity craftingTable = GetOwner();
        if (!craftingTable || craftingTable.IsDeleted())
            return null;

        RL_CraftingStationComponent craftingStationComponent = RL_Comp<RL_CraftingStationComponent>.Find(craftingTable);

        return craftingStationComponent;
	}

	protected RL_HouseComponent FindHouseComponent()
	{
        IEntity craftingTable = GetOwner();
        if (!craftingTable || craftingTable.IsDeleted())
            return null;
        
        IEntity parent = craftingTable.GetParent();
        if (!parent)
            return null;

        RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(parent);

        return houseComponent;
	}

	protected RL_ApartmentComponent FindApartmentComponent()
	{
        IEntity craftingTable = GetOwner();
        if (!craftingTable || craftingTable.IsDeleted())
            return null;
        
        IEntity parent = craftingTable.GetParent();
        if (!parent)
            return null;

        RL_ApartmentComponent apartmentComponent = RL_Comp<RL_ApartmentComponent>.Find(parent);

        return apartmentComponent;
	}

	protected RL_PickupComponent FindPickupComponent()
	{
        IEntity craftingTable = GetOwner();
        if (!craftingTable || craftingTable.IsDeleted())
            return null;

        RL_PickupComponent pickupComponent = RL_Comp<RL_PickupComponent>.Find(craftingTable);

        return pickupComponent;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		RL_Utils.LogPerformAction("RL_UseCraftingStation", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		RL_CraftingStationComponent craftingStationComponent = FindCraftingStationComponent();
		if (!craftingStationComponent)
			return;
		
		if (!craftingStationComponent.HasValidSettings())
			return;
		
		craftingStationComponent.OpenCraftingMenu(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		RL_ApartmentComponent apartmentComponent = FindApartmentComponent();
		if (apartmentComponent)
			return true;
			
		RL_HouseComponent houseComponent = FindHouseComponent();
		if (houseComponent)
		{
			int characterId = character.GetCharacterId().ToInt();
			return houseComponent.IsPlayerOwner(characterId);
		}
		
		RL_PickupComponent pickupComponent = FindPickupComponent();
		if (pickupComponent)
		{
			string characterIdStr = character.GetCharacterId();
			return pickupComponent.GetOwnerUid() == characterIdStr;
		}
		
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			SetCannotPerformReason("Invalid character");
			return false;
		}

		RL_CraftingStationComponent craftingStationComponent = FindCraftingStationComponent();
		if (!craftingStationComponent) return false;

		// Same rule the server applies to every craft (RL_CraftingAccess).
		string reason;
		if (!RL_CraftingAccess.CanUseStation(character, GetOwner(), craftingStationComponent, reason))
		{
			SetCannotPerformReason(reason);
			return false;
		}
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}