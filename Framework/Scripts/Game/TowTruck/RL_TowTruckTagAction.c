class RL_TowTruckTagAction : ScriptedUserAction {
	protected IEntity m_eOwner;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		m_eOwner = pOwnerEntity;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("TowTruckTagAction", pUserEntity);
		if (!RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!pOwnerEntity || !character) return;

		IEntity towTruck = character.GetLastTowTruck();
		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(towTruck);
		if (!towTruckComp) return;

		towTruckComp.TagVehicle(character, pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Tag Vehicle for Tow";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		IEntity towTruck = character.GetLastTowTruck();
		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(towTruck);
		if (!towTruckComp || !towTruckComp.CanTagVehicle(character, m_eOwner)) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
