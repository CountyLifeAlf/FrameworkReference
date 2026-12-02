[BaseContainerProps(), SCR_AvailableActionContextTitle()]
class RL_TractorBeamSteadyAvailableActionContext : SCR_AvailableActionContext {
	protected float m_fUpdateInterval = 1;
	protected float m_fLastUpdateTime = 0;
	protected RL_TractorBeam m_tractorBeam;

	RL_TractorBeam GetTractorBeam() {
		if(m_tractorBeam) return m_tractorBeam;

		if ((System.GetUnixTime() - m_fLastUpdateTime) < m_fUpdateInterval) return null;
		m_fLastUpdateTime = System.GetUnixTime();
		
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if(!character || character.IsDeleted()) return null;

		IEntity userVeh = CompartmentAccessComponent.GetVehicleIn(character);
		if(!userVeh) return null;

		m_tractorBeam = RL_Comp<RL_TractorBeam>.Find(userVeh);
		return m_tractorBeam;
	}

	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data, float timeSlice) {
		if (!super.IsAvailable(data, timeSlice)) return false;
		if (!GetTractorBeam()) return false;
		return true;
	}
}
