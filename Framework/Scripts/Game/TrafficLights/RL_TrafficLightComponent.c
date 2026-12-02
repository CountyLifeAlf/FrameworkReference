[EntityEditorProps(category: "GameScripted/Traffic", description: "Traffic Light component")]
class RL_TrafficLightComponentClass : ScriptComponentClass {
	[Attribute(category: "Alt Light Direction", "0", "Alt Light Direction")]
	bool m_bAltLightDirection;

	ref array<IEntity> m_aGreenLightEntities = {};
	ref array<IEntity> m_aYellowLightEntities = {};
	ref array<IEntity> m_aRedLightEntities = {};
}

class RL_TrafficLightComponent : ScriptComponent {
	[RplProp()]
	protected TafficLightState m_iLightState;
	protected RL_TrafficLightComponentClass componentData;
	protected ref RL_TrafficLightData trafficLightData = new RL_TrafficLightData();

	protected override bool RplSave(ScriptBitWriter writer) {
		bool result = super.RplSave(writer);
		writer.WriteBool(m_iLightState);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader) {
		bool result = super.RplLoad(reader);
		reader.ReadBool(m_iLightState);
		RpcDo_UpdateLightState(m_iLightState);
		return result;
	}

	void AddLamp(TafficLightState color, IEntity eLamp) {
		//Print("[RL_TrafficLightComponent] AddLamp");
		if (!componentData) componentData = RL_TrafficLightComponentClass.Cast(GetComponentData(GetOwner()));
		if (!componentData) return;
		switch (color) {
			case TafficLightState.GREEN:{ componentData.m_aGreenLightEntities.Insert(eLamp); break; }
			case TafficLightState.YELLOW: { componentData.m_aYellowLightEntities.Insert(eLamp); break; }
			case TafficLightState.RED: { componentData.m_aRedLightEntities.Insert(eLamp); break; }
		}
	}

	void UpdateLampState(IEntity eLamp, bool state) {
		//Print("[RL_TrafficLightComponent] UpdateLampState");
		if (!eLamp) return;
		RL_TrafficLightLampComponent trafficLightLampComp = RL_Comp<RL_TrafficLightLampComponent>.Find(eLamp);
		if (trafficLightLampComp) trafficLightLampComp.SetState(state);
	}

	void UpdateLightState(TafficLightState lightState, bool force = false) {
		//Print("[RL_TrafficLightComponent] UpdateLightState");
		if ((!force && m_iLightState == lightState) || !componentData) return;
		m_iLightState = lightState;
		Replication.BumpMe();
		
		RpcDo_UpdateLightState(lightState);
		Rpc(RpcDo_UpdateLightState, lightState);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_UpdateLightState(TafficLightState lightState) {
		//if ((!force && m_iLightState == lightState) || !componentData) return;
		//m_iLightState = lightState;
		if (!componentData) componentData = RL_TrafficLightComponentClass.Cast(GetComponentData(GetOwner()));
		if (!componentData) return;

		//Print("[RL_TrafficLightComponent] UpdateLightState=" + m_iLightState + " isAlt=" + componentData.m_bAltLightDirection);

		switch (m_iLightState) {
			case TafficLightState.OFF: {
				if (componentData.m_aGreenLightEntities) foreach (IEntity lightEnt : componentData.m_aGreenLightEntities) UpdateLampState(lightEnt, false);
				if (componentData.m_aYellowLightEntities) foreach (IEntity lightEnt : componentData.m_aYellowLightEntities) UpdateLampState(lightEnt, false);
				if (componentData.m_aRedLightEntities) foreach (IEntity lightEnt : componentData.m_aRedLightEntities) UpdateLampState(lightEnt, false);
				break;
			}
			case TafficLightState.GREEN: {
				if (componentData.m_aGreenLightEntities) foreach (IEntity lightEnt : componentData.m_aGreenLightEntities) UpdateLampState(lightEnt, true);
				if (componentData.m_aYellowLightEntities) foreach (IEntity lightEnt : componentData.m_aYellowLightEntities) UpdateLampState(lightEnt, false);
				if (componentData.m_aRedLightEntities) foreach (IEntity lightEnt : componentData.m_aRedLightEntities) UpdateLampState(lightEnt, false);
				break;
			}
			case TafficLightState.YELLOW: {
				if (componentData.m_aYellowLightEntities) foreach (IEntity lightEnt : componentData.m_aYellowLightEntities) UpdateLampState(lightEnt, true);
				if (componentData.m_aGreenLightEntities) foreach (IEntity lightEnt : componentData.m_aGreenLightEntities) UpdateLampState(lightEnt, false);
				if (componentData.m_aRedLightEntities) foreach (IEntity lightEnt : componentData.m_aRedLightEntities) UpdateLampState(lightEnt, false);
				break;
			}
			case TafficLightState.RED: {
				if (componentData.m_aRedLightEntities) foreach (IEntity lightEnt : componentData.m_aRedLightEntities) UpdateLampState(lightEnt, true);
				if (componentData.m_aYellowLightEntities) foreach (IEntity lightEnt : componentData.m_aYellowLightEntities) UpdateLampState(lightEnt, false);
				if (componentData.m_aGreenLightEntities) foreach (IEntity lightEnt : componentData.m_aGreenLightEntities) UpdateLampState(lightEnt, false);
				break;
			}
		}
	}

	bool IsAltLightDirection() {
		if (componentData) {
			return componentData.m_bAltLightDirection;
		}
		return false;
	}

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);
		componentData = RL_TrafficLightComponentClass.Cast(GetComponentData(owner));

		GetGame().GetCallqueue().CallLater(RegisterDelayed, 300, false);
	}

	void RegisterDelayed() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		UpdateLightState(TafficLightState.YELLOW, true);

		RL_TrafficLightManager trafficLightManager = RL_TrafficLightManager.GetInstance();
		if (!trafficLightManager || !trafficLightData) return;
		trafficLightData.SetData(eOwner, this);
		trafficLightManager.RegisterTrafficLight(trafficLightData);
	}

	override void OnDelete(IEntity owner) {
		RL_TrafficLightManager trafficLightManager = RL_TrafficLightManager.GetInstance();
		if (!trafficLightManager || !trafficLightData) return;
		trafficLightManager.UnRegisterTrafficLight(trafficLightData);
	}
}
