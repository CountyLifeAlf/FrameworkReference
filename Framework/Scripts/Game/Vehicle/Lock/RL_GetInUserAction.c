modded class SCR_GetInUserAction {	
	override bool CanBePerformedScript(IEntity user) {
		IEntity owner = GetOwner();
		if (!super.CanBePerformedScript(user) || !owner || owner.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (character) {
			SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
			if (characterController && characterController.IsLoitering()) {
				SetCannotPerformReason("You can't do this while loitering");
				return false;
			}
		}

		IEntity mainParent = SCR_EntityHelper.GetMainParent(owner, true);
		if(!mainParent || mainParent.IsDeleted()) return true;
		const Vehicle vehicle = Vehicle.Cast(mainParent);
		if (!vehicle || vehicle.IsDeleted()) return true;

		RL_VehicleManagerComponent vehicleMgr = vehicle.GetManagerComp();
		if (vehicleMgr && vehicleMgr.IsLocked(user)) {
			SetCannotPerformReason("Locked");
			return false;
		}

		if (vehicleMgr && vehicleMgr.IsOnTowTruck()) {
			SetCannotPerformReason("Vehicle is on tow truck");
			return false;
		}

		return true;
	}
}
