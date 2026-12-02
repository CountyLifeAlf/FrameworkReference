class RL_OpenApartmentUpgradesAction : ScriptedUserAction
{
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Upgrade Apartment", pUserEntity);
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;
		
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
	
		IEntity apartmentEntity = eOwner.GetParent();
		if (!apartmentEntity)
			return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_HouseUpgradeMenu);
		if (!menuBase) return;
		RL_HouseUpgradesUI upgradesUI = RL_HouseUpgradesUI.Cast(menuBase);
		if (upgradesUI)
		{
			upgradesUI.SetHouseEntity(apartmentEntity);
		}
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Upgrade Apartment";
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;
			
		return !character.IsRestrained();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			SetCannotPerformReason("Invalid character");
			return false;
		}
		
		return true;
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
} 