[EDF_DbName()]
modded class RL_MetabolismComponentSaveData {
	float m_fSicknessLevel, m_fSpreadChance;
	bool m_bSuperSpreader, m_bSicknessCured;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_MetabolismComponent metabolismComp = RL_MetabolismComponent.Cast(component);
		if (!metabolismComp) return EPF_EReadResult.ERROR;

		m_fSicknessLevel = metabolismComp.GetSicknessLevel();
		m_fSpreadChance = metabolismComp.GetSpreadChance();
		m_bSuperSpreader = metabolismComp.IsSuperSpreader();
		m_bSicknessCured = metabolismComp.GetSicknessCured();

		return super.ReadFrom(owner, component, attributes);
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_MetabolismComponent metabolismComp = RL_MetabolismComponent.Cast(component);
		if (!metabolismComp) return EPF_EApplyResult.ERROR;

		metabolismComp.SetSicknessLevel(m_fSicknessLevel, false);
		metabolismComp.SetSpreadChance(m_fSpreadChance, false);
		metabolismComp.SetSuperSpreader(m_bSuperSpreader, false);
		metabolismComp.SetSicknessCured(m_bSicknessCured, true);

		return super.ApplyTo(owner, component, attributes);
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_MetabolismComponentSaveData otherData = RL_MetabolismComponentSaveData.Cast(other);
		return m_fSicknessLevel == otherData.m_fSicknessLevel && m_fSpreadChance == otherData.m_fSpreadChance && m_bSuperSpreader == otherData.m_bSuperSpreader && m_bSicknessCured == otherData.m_bSicknessCured && super.Equals(other);
	}
}
