[BaseContainerProps()]
class RL_VehicleSirenCondition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
        //Print("RL_VehicleSirenCondition IsAvailable");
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

		return !!sirenManager;
	}
};
