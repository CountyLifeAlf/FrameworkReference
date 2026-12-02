class RL_RonaCureGadgetComponentClass : SCR_ConsumableItemComponentClass {}

class RL_RonaCureGadgetComponent : SCR_ConsumableItemComponent {
	override void OnToggleActive(bool state) {
		m_bActivated = state;
		//if (m_bActivated) ApplyEffect();
	}

	override void ActivateAction() {
		if (!m_CharacterOwner) return;
		//ToggleActive(!m_bActivated, SCR_EUseContext.FROM_ACTION);
	}

	protected void ApplyEffect() {
		Print("[RL_RonaCureGadgetComponent] ApplyEffect");
	}

	override EGadgetType GetType() { return EGadgetType.INJECTION; }
}
