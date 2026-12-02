[EPF_ComponentSaveDataType(RL_MetabolismComponent), BaseContainerProps()]
class RL_MetabolismComponentSaveDataClass: EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_MetabolismComponentSaveData: EPF_ComponentSaveData {
	float m_fFoodLevel;
	float m_fThirstLevel;
	float m_fHealthLevel;
	bool m_bMissingKidney;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_MetabolismComponent metabolismComp = RL_MetabolismComponent.Cast(component);
		if (!metabolismComp)
			return EPF_EReadResult.ERROR;

		SCR_CharacterDamageManagerComponent damageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(owner);
		if (!damageManager)
			return EPF_EReadResult.ERROR;

		m_fFoodLevel = metabolismComp.GetFoodLevel();
		m_fThirstLevel = metabolismComp.GetThirstLevel();
		m_bMissingKidney = metabolismComp.HasMissingKidney();
		float dmgHealth = damageManager.GetHealth();
		float dmgMaxHealth = damageManager.GetMaxHealth();
		if (dmgHealth > 0 && dmgMaxHealth > 0) {
			m_fHealthLevel = dmgHealth / dmgMaxHealth;
		} else {
			m_fHealthLevel = 0;
		}
		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_MetabolismComponent metabolismComp = RL_MetabolismComponent.Cast(component);
		if (!metabolismComp) return EPF_EApplyResult.ERROR;

		SCR_CharacterDamageManagerComponent damageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(owner);
		if (!damageManager) return EPF_EApplyResult.ERROR;

		metabolismComp.SetFoodLevel(m_fFoodLevel);
		metabolismComp.SetThirstLevel(m_fThirstLevel);
		metabolismComp.SetMissingKidney(m_bMissingKidney);
		if (m_bMissingKidney && m_fHealthLevel > 75) m_fHealthLevel = 75;
		damageManager.SetHealthScaled(m_fHealthLevel);
		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_MetabolismComponentSaveData otherData = RL_MetabolismComponentSaveData.Cast(other);
		return otherData && (m_fFoodLevel == otherData.m_fFoodLevel && m_fThirstLevel == otherData.m_fThirstLevel && m_fHealthLevel == otherData.m_fHealthLevel && m_bMissingKidney == otherData.m_bMissingKidney);
	}
}
