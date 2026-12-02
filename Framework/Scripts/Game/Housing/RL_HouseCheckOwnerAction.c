class RL_HouseCheckOwnerAction : ScriptedUserAction {
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) { }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Check Owner", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !character.IsPolice()) return;
		RL_HouseComponent m_houseComponent = FindHouseComponent();
		if (!m_houseComponent) return;
        if (m_houseComponent.IsOwned()) {
            RL_Utils.Notify("House Id: " +  m_houseComponent.GetHouseId() + "\nHouse Owner: " + m_houseComponent.GetOwnerCid(), "HOUSING", 20);
        } else {
            RL_Utils.Notify("House Id: " +  m_houseComponent.GetHouseId() + "\nHouse Owner: None", "HOUSING", 20);
        }
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Check Owner";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		return character.IsPolice();
	}

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		return character.IsPolice();
 	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }

	protected RL_HouseComponent FindHouseComponent() {
		IEntity houseManager = GetOwner();
		if (!houseManager || houseManager.IsDeleted()) return null;

		IEntity parent = houseManager.GetParent();
		if (!parent) return null;

		RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(parent);
		return houseComponent;
	}
}
