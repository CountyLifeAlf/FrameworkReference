class RL_BreachFloorAction : RL_BreachWallAction {
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		CHARGE_PREFAB = "{C9DFF3E6C708E750}Prefabs/Items/Equipment/BankRobbery/C4PlasticCharge.et"; // todo change
		super.Init(pOwnerEntity, pManagerComponent);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Breach Floor";
		return true;
	}
}
