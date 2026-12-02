[EPF_ComponentSaveDataType(RL_CookingComponent), BaseContainerProps()]
class RL_CookingComponentSaveDataClass: EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_CookingComponentSaveData: EPF_ComponentSaveData {
	int m_iBaseIngredientCount;
	bool m_bIsCooking;
	bool m_bHasExtraIngredient;
	bool m_bCookingComplete;
	int m_iCookingStartTime;
	float m_fOutputQuality;
	ref array<float> m_aIngredientQualities;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_CookingComponent cookComp = RL_CookingComponent.Cast(component);
		if (!cookComp) return EPF_EReadResult.ERROR;

		m_iBaseIngredientCount = cookComp.GetBaseIngredientCount();
		m_bIsCooking = cookComp.IsCooking();
		m_bHasExtraIngredient = cookComp.HasExtraIngredient();
		m_bCookingComplete = cookComp.IsCookingComplete();
		m_iCookingStartTime = cookComp.GetCookingStartTime();
		m_fOutputQuality = cookComp.GetOutputQuality();

		m_aIngredientQualities = {};
		array<float> qualities = cookComp.GetIngredientQualities();
		if (qualities)
		{
			foreach (float q : qualities)
			{
				m_aIngredientQualities.Insert(q);
			}
		}

		if (m_iBaseIngredientCount == 0 && !m_bIsCooking && !m_bCookingComplete)
			return EPF_EReadResult.DEFAULT;

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_CookingComponent cookComp = RL_CookingComponent.Cast(component);
		if (!cookComp) return EPF_EApplyResult.ERROR;

		cookComp.RestoreState(m_iBaseIngredientCount, m_bIsCooking, m_bHasExtraIngredient, m_bCookingComplete, m_iCookingStartTime, m_fOutputQuality, m_aIngredientQualities);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_CookingComponentSaveData otherData = RL_CookingComponentSaveData.Cast(other);
		if (!otherData) return false;

		return m_iBaseIngredientCount == otherData.m_iBaseIngredientCount &&
			m_bIsCooking == otherData.m_bIsCooking &&
			m_bHasExtraIngredient == otherData.m_bHasExtraIngredient &&
			m_bCookingComplete == otherData.m_bCookingComplete &&
			m_iCookingStartTime == otherData.m_iCookingStartTime &&
			m_fOutputQuality == otherData.m_fOutputQuality;
	}
}
