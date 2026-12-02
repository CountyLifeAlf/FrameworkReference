class RL_TrafficLightData {
	IEntity m_eTrafficLight;
	RL_TrafficLightComponent m_trafficLightComponent;

	void SetData(IEntity trafficLightEntity, RL_TrafficLightComponent trafficLightComponent) {
		m_eTrafficLight = trafficLightEntity;
		m_trafficLightComponent = trafficLightComponent;
	}
}

enum TafficLightState {
	GREEN,
	YELLOW,
	RED,
	OFF,
	FLASH_YELLOW,
	FLASH_RED
}
