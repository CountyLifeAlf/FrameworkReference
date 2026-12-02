modded class SCR_ChimeraCharacter {
	[RplProp()]
	protected RplId m_LastTowTruckRplId;

	protected IEntity m_eLastTowTruck;

	protected static const string m_sTowTruckFaction = "DPW";

	IEntity GetLastTowTruck() {
		if (Replication.IsServer()) return m_eLastTowTruck;
		if (!m_LastTowTruckRplId || !m_LastTowTruckRplId.IsValid()) return null;

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(m_LastTowTruckRplId);
		if (!entity) return null;

		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(entity);
		if (!towTruckComp) return null;

		return entity;
	}

	void SetLastTowTruck(IEntity towTruck) {
		if (!Vehicle.Cast(towTruck)) return;
		RL_TowTruckComponent towTruckComp = RL_Comp<RL_TowTruckComponent>.Find(towTruck);
		if (!towTruckComp || !towTruckComp.CanBeUsedBy(this)) return;
		Print("[RL_TowTruckCharacter] SetLastTowTruck " + towTruck);
		m_eLastTowTruck = towTruck;

		RplComponent rplComp = RL_Comp<RplComponent>.Find(towTruck);
		if (!rplComp) return;
		m_LastTowTruckRplId = rplComp.Id();
		Replication.BumpMe();
	}

	bool IsDpw() { return (m_sCFaction == m_sTowTruckFaction && m_iCFactionRank > 0); }

	int GetDpwRank() {
		if (m_sCFaction != m_sTowTruckFaction) return 0;

		return m_iCFactionRank;
	}
}
