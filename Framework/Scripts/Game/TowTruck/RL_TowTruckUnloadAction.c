class RL_TowTruckUnloadAction : ScriptedUserAction {
	protected IEntity m_eOwner;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		m_eOwner = pOwnerEntity;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("TowTruckUnloadAction", pUserEntity);
		if (!RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!pOwnerEntity || !character) return;

		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(pOwnerEntity);
		if (!towTruckComp) return;

		towTruckComp.UnloadVehicle(character);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Unload Vehicle";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		// The truck decides who may use it (DPW only, or anyone for the airport tug).
		RL_TowTruckComponent truckComp = RL_Comp<RL_TowTruckComponent>.Find(m_eOwner);
		if (!truckComp || !truckComp.CanBeUsedBy(character)) return false;

		//RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(m_eOwner);
		//if (!towTruckComp || !towTruckComp.CanUnloadVehicle(character)) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
