[BaseContainerProps()]
class RL_SpeedRadarCondition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		if (!data)
			return false;

		CarControllerComponent controller = CarControllerComponent.Cast(data.GetCurrentVehicleController());
		if(!controller)
			return false;

		IEntity eOwner = controller.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		IEntity eOwnerRoot = eOwner.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted()) return false;
		
		Vehicle car = Vehicle.Cast(eOwnerRoot);
		if (!car) return false;
		RL_SirenManagerComponent sirenManager = RL_Comp<RL_SirenManagerComponent>.Find(car);
		if (!sirenManager) return false;

		return sirenManager.HasSpeedRadar();
	}
};
