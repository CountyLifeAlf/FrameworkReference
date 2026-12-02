class RL_FoodWaterGadgetComponentClass : SCR_GadgetComponentClass {}

sealed enum RL_FoodPerks {
	NONE,
    PLAYER_XP,
	PLAYER_STAMINA,
	CRAFTING_TIME_REDUCTION,
	CRAFTING_XP,
	MINING_XP,
	MINING_TIME_REDUCTION
}

class RL_FoodWaterGadgetComponent : SCR_GadgetComponent {
	[Attribute(defvalue: "0.1", category: "Food Values")]
	protected float m_iFoodValue;

	[Attribute(defvalue: "0.1", category: "Food Values")]
	protected float m_iThirstValue;

	[Attribute(defvalue: "", category: "Food Values")]
	protected string m_sSoundName;

	[Attribute(defvalue: "0", category: "Food Values", desc: "Perk Boost Type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_FoodPerks))]
	protected RL_FoodPerks m_FoodPerk;

	[Attribute(defvalue: "0", category: "Food Values")]
	protected float m_fPerkBoostValue;

	[Attribute(defvalue: "0", category: "Food Values", uiwidget: UIWidgets.Slider, params: "0 600 1")]
	protected int m_iPerkBoostTimeLength;

	override void OnToggleActive(bool state) {
		m_bActivated = state;
		if (m_bActivated) ApplyEffect();
	}

	override void ActivateAction() {
		if (!m_CharacterOwner) return;
		ToggleActive(!m_bActivated, SCR_EUseContext.FROM_ACTION);
	}

	protected void ApplyEffect() {
		if (!Replication.IsServer()) {
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_CharacterOwner);
			if (m_sSoundName != "" && character) character.PlayCommonSoundLocally(m_sSoundName);

			return;
		}

		Print("FoodComponent ApplyEffect");
		if (m_CharacterOwner) {
			RL_MetabolismComponent metabolismComponent = RL_Comp<RL_MetabolismComponent>.Find(m_CharacterOwner);
			if (metabolismComponent) metabolismComponent.TriggerFoodDrinkIncrease(m_iFoodValue, m_iThirstValue, m_FoodPerk, m_fPerkBoostValue, m_iPerkBoostTimeLength);
		}

		Delete();
	}

	protected void Delete() {
		IEntity eOwner = GetOwner();
		if (m_CharacterOwner && eOwner && !eOwner.IsDeleted()) {
			Print("[DeleteDebug] RL_FoodWaterGadgetComponent");
			m_bActivated = false;
			SCR_EntityHelper.DeleteEntityAndChildren(eOwner);
		}
	}

	override EGadgetType GetType() {
        return EGadgetType.FOOD_WATER;
    }
}
