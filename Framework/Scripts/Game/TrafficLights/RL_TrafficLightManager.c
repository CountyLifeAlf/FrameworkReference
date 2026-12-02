class RL_TrafficLightManager {
	protected static const int m_iTrafficLightInterval = 5000;
	protected static const int m_iTrafficLightStateGreenTicks = 3;
	protected static const int m_iTrafficLightStateYellowTicks = 0;

	protected static const int m_iTrafficLightStateRedTicks = m_iTrafficLightStateGreenTicks + m_iTrafficLightStateYellowTicks + 1;
	protected static ref RL_TrafficLightManager m_Instance;

	[RplProp()]
	protected static ref array<ref RL_TrafficLightData> m_aTrafficLights;

	protected static int m_iLightStateTick = 0;
	protected static int m_iAltLightStateTick = 0;
	protected static TafficLightState m_lightState = TafficLightState.GREEN;
	protected static TafficLightState m_altLightState = TafficLightState.RED;
	protected static bool m_bFirstTick;

	static RL_TrafficLightManager GetInstance() { if (!m_Instance) m_Instance = new RL_TrafficLightManager(); return m_Instance; }

	void RL_TrafficLightManager() {
		if (!GetGame().InPlayMode()) return;
		Print("[RL_TrafficLightManager]");
		m_aTrafficLights = {};
	}

	void ~RL_TrafficLightManager() { m_aTrafficLights = null; }

	void Initialize() {
		if (!Replication.IsServer() || !m_aTrafficLights) return;
		Print(string.Format("[RL_TrafficLightManager] Registered traffic lights: %1", m_aTrafficLights.Count()));
		if (m_aTrafficLights.Count() == 0) return;
		m_bFirstTick = true;
		GetGame().GetCallqueue().CallLater(TrafficLightLoop, m_iTrafficLightInterval, true);
	}

	void RegisterTrafficLight(RL_TrafficLightData trafficLightData) {
		//Print("[RL_TrafficLightManager] RegisterTrafficLight");
		if (!trafficLightData) return;
		if (!m_aTrafficLights) m_aTrafficLights = {};

		m_aTrafficLights.Insert(trafficLightData);
	}

	void UnRegisterTrafficLight(RL_TrafficLightData trafficLightData) {
		//Print("[RL_TrafficLightManager] UnRegisterTrafficLight");
		if (!m_aTrafficLights || !trafficLightData) return;

		if (m_aTrafficLights.Contains(trafficLightData)) m_aTrafficLights.RemoveItem(trafficLightData);
	}

	protected void TrafficLightLoop() {
		//Print("[RL_TrafficLightManager] TrafficLightLoop");
		if (!m_aTrafficLights) return;
		if (m_bFirstTick) {
			//Print("[RL_TrafficLightManager] FirstTick");
			foreach (RL_TrafficLightData trafficLightData : m_aTrafficLights) if (trafficLightData && trafficLightData.m_trafficLightComponent) trafficLightData.m_trafficLightComponent.UpdateLightState(TafficLightState.OFF, true);
			m_bFirstTick = false;
		}

		m_iLightStateTick++;
		if (m_lightState == TafficLightState.GREEN && m_iLightStateTick > m_iTrafficLightStateGreenTicks) { m_lightState = TafficLightState.YELLOW; m_iLightStateTick = 0; }
		if (m_lightState == TafficLightState.YELLOW && m_iLightStateTick > m_iTrafficLightStateYellowTicks) { m_lightState = TafficLightState.RED; m_iLightStateTick = 0; }
		if (m_lightState == TafficLightState.RED && m_iLightStateTick > m_iTrafficLightStateRedTicks) { m_lightState = TafficLightState.GREEN; m_iLightStateTick = 0; }
		//Print("[RL_TrafficLightManager] Light Tick=" + m_iLightStateTick + " State=" + m_lightState);

		m_iAltLightStateTick++;
		if (m_altLightState == TafficLightState.GREEN && m_iAltLightStateTick > m_iTrafficLightStateGreenTicks) { m_altLightState = TafficLightState.YELLOW; m_iAltLightStateTick = 0; }
		if (m_altLightState == TafficLightState.YELLOW && m_iAltLightStateTick > m_iTrafficLightStateYellowTicks) { m_altLightState = TafficLightState.RED; m_iAltLightStateTick = 0; }
		if (m_altLightState == TafficLightState.RED && m_iAltLightStateTick > m_iTrafficLightStateRedTicks) { m_altLightState = TafficLightState.GREEN; m_iAltLightStateTick = 0; }
		//Print("[RL_TrafficLightManager] Alt Light Tick=" + m_iAltLightStateTick + " State=" + m_altLightState);

		foreach (RL_TrafficLightData trafficLightData : m_aTrafficLights) {
			if (trafficLightData && trafficLightData.m_trafficLightComponent) {
				if (trafficLightData.m_trafficLightComponent.IsAltLightDirection()) {
					trafficLightData.m_trafficLightComponent.UpdateLightState(m_altLightState);
				} else {
					trafficLightData.m_trafficLightComponent.UpdateLightState(m_lightState);
				}
			}
		}
	}
}
