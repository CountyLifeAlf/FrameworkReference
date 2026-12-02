class RL_TrafficLightLampComponentClass : ScriptComponentClass { }

class RL_TrafficLightLampComponent : ScriptComponent {
	[Attribute("0", UIWidgets.ComboBox, "", enums: ParamEnumArray.FromEnum(TafficLightState))]
	private TafficLightState m_trafficLightColor;

	[Attribute()]
	protected ref array<ref RL_TrafficLightChild> m_aLights;

	[Attribute("1000", uiwidget: UIWidgets.Slider, params: "0 1000")]
	protected int m_iEmissiveDay;

	[Attribute("20", uiwidget: UIWidgets.Slider, params: "0 1000")]
	protected int m_iEmissiveNight;

	[Attribute("6000", uiwidget: UIWidgets.Slider, params: "0 10000")]
	protected int m_iEmissiveMultiplier;

	[Attribute("0.16", uiwidget: UIWidgets.Slider, params: "0 0.3")]
	protected float m_fEmissiveNightOffset;

	static const int m_iEMISSIVE_OFF = 0;
	protected bool m_isOn;
	protected ParametricMaterialInstanceComponent m_material;

	override void OnPostInit(IEntity owner) {
		m_material = RL_Comp<ParametricMaterialInstanceComponent>.Find(owner);
		Register();
		if (!m_material) {
			//Print("[RL_TrafficLightLampComponent] No ParametricMaterialInstanceComponent");
			return;
		}

		SpawnLights();
		if (m_trafficLightColor == TafficLightState.YELLOW) {
			TurnOn();
		} else {
			TurnOff();
		}
	}

	bool IsOn() { return m_isOn; }

	TafficLightState GetLightColor() { return m_trafficLightColor; }

	protected void SpawnLights() {
		if (!m_aLights) return;
		foreach (RL_TrafficLightChild light : m_aLights) {
			//Print("[RL_TrafficLightLampComponent] SpawnLights foreach");
			light.Spawn(GetOwner());
		}
	}

	protected int CalculateEmissiveByDaylight() {
		BaseWorld world = GetGame().GetWorld();
		if (!world) return m_iEmissiveDay;
		float worldbrightness = world.GetCameraSceneMiddleBrightness(0);
		worldbrightness = Math.Clamp((worldbrightness - m_fEmissiveNightOffset) * m_iEmissiveMultiplier, m_iEmissiveNight, m_iEmissiveDay);

		//Print(world.GetCameraSceneMiddleBrightness(0));
		//Print(worldbrightness);
		return worldbrightness;
	}

	protected void TurnOn() {
		//Print("[RL_TrafficLightLampComponent] turn on");
		m_isOn = true;
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_material) m_material.SetEmissiveMultiplier(CalculateEmissiveByDaylight());

		ToggleChildLights(true);
	}

	protected void TurnOff() {
		//Print("[RL_TrafficLightLampComponent] turn off");
		m_isOn = false;
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_material) m_material.SetEmissiveMultiplier(m_iEMISSIVE_OFF);

		ToggleChildLights(false);
	}

	void SetState(bool state) {
		if (state) {
			TurnOn();
		} else {
			TurnOff();
		}
	}

	protected void ToggleChildLights(bool state) {
		if (!m_aLights) return;
		foreach (RL_TrafficLightChild light : m_aLights) {
			//Print("[RL_TrafficLightLampComponent] ToggleChildLights foreach");
			if (light && light.GetLight()) {
				light.GetLight().SetEnabled(state);
				//Print("[RL_TrafficLightLampComponent] ToggleChildLights set");
			}
		}
	}

	protected void Register() { GetGame().GetCallqueue().CallLater(RegisterDelayed, 100, false); }

	protected void RegisterDelayed() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		//Print("[RL_TrafficLightLampComponent] RegisterDelayed color=" + m_trafficLightColor);

		IEntity eTrafficLight = eOwner.GetRootParent();
		if (!eTrafficLight) return;

		RL_TrafficLightComponent traffiLightComp = RL_Comp<RL_TrafficLightComponent>.Find(eTrafficLight);
		if (!traffiLightComp) return;
		//SpawnLights();

		traffiLightComp.AddLamp(m_trafficLightColor, eOwner);
	}

	protected void DestroyLights() {
		if (!m_aLights) return;
		foreach (RL_TrafficLightChild light : m_aLights) {
			//Print("[RL_TrafficLightLampComponent] DestroyLights foreach");
			if (light) light.Destroy();
		}
	}

	override protected void OnDelete(IEntity owner) { DestroyLights(); }
}
