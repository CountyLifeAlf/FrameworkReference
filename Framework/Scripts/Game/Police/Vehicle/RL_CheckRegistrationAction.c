class RL_CheckRegistrationAction : ScriptedUserAction
{

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Check Registration", pUserEntity);

		if (RL_Utils.IsDedicatedServer()) return;
		if (!pUserEntity || !pOwnerEntity || pUserEntity.IsDeleted() || pOwnerEntity.IsDeleted()) return;

		RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(pOwnerEntity);
		if (!vehicleManager)
		{
			RL_Utils.Notify("Vehicle not registered", "REGISTRATION", 5, RL_NotificationType.ERROR);
			return;
		}
		
		int vin = vehicleManager.GetGarageId();
		string plateText = "None";
		RL_LicensePlate plate = RL_LicensePlateUtils.FindPlateOnVehicle(pOwnerEntity);
		if (plate)
		{
			plateText = plate.GetPlateText();
			if (plateText.IsEmpty())
				plateText = "None";
		}
		
		string registrationInfo = string.Format("VIN: %1\nPlate: %2", vin, plateText);
		RL_Utils.Notify(registrationInfo, "REGISTRATION", 5, RL_NotificationType.SUCCESS);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Check Registration";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
        SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);

		return userCharacter && (userCharacter.IsPolice() || userCharacter.IsDpw());
	}

	override bool CanBePerformedScript(IEntity user)
 	{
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