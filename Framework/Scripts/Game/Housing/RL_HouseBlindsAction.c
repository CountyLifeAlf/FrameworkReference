class RL_HouseBlindsAction : RL_BasePropertyAction {
	protected RL_HouseComponent m_houseComponent;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		if (!Replication.IsServer()) return;
		string reason;
		if (!ValidateBaseConditions(pUserEntity, reason) || !IsOwner(pUserEntity, reason)) return;

		if (!m_houseComponent) m_houseComponent = FindHouseComponent();
		if (!m_houseComponent || !m_houseComponent.HasUpgradeType(HouseUpgrades.BLINDS_HOUSE)) return;

		RL_HouseBlindComponent houseBindComponent = RL_Comp<RL_HouseBlindComponent>.Find(pOwnerEntity);
		if (!houseBindComponent) return;
		houseBindComponent.SetBlindHiddenState(!houseBindComponent.GetBlindHiddenState(), force: true);
	}

	override bool CanBePerformedScript(IEntity user) {
		if (!user || user.IsDeleted()) return false;

		string reason;
		if (!ValidateBaseConditions(user, reason) || !IsOwner(user, reason)) {
			//SetCannotPerformReason(reason);
			return false;
		}
	
		if (!m_houseComponent) m_houseComponent = FindHouseComponent();
		if (!m_houseComponent || !m_houseComponent.HasUpgradeType(HouseUpgrades.BLINDS_HOUSE)) return false;

		return true;
	}

	override bool GetActionNameScript(out string outName) {
		RL_HouseBlindComponent houseBindComponent = RL_Comp<RL_HouseBlindComponent>.Find(m_ownerEntity);
		if (!houseBindComponent) {
			outName = "";
			return true;
		}

		if (houseBindComponent.GetBlindHiddenState()) {
			outName = "Close Blinds";
			return true;
		}

		outName = "Open Blinds";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
