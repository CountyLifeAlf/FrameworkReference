[EntityEditorProps(category: "GameScripted/StreetLight", description: "Street Light component")]
class RL_StreetLightComponentClass : ScriptComponentClass { }

class RL_StreetLightComponent : ScriptComponent {
	[Attribute("1", UIWidgets.CheckBox, desc: "Turn light off during the day time", category: "Light Configuration")]
	protected bool m_bDayLightOff;

	protected static const int m_iUpdateInterval = 30000;

	protected static bool m_bLightState = true;
	protected static ref array<LightEntity> m_allLights = {};
	protected static bool m_bTimerInitiated = false;

	protected ref array<LightEntity> m_lightChildren = {};

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);
		if (RL_Utils.IsDedicatedServer() || !m_bDayLightOff) return;
		//Print("[RL_StreetLightComponent] OnPostInit");

		if (!m_bTimerInitiated) {
			m_bTimerInitiated = true;
			m_allLights.Clear();
			GetGame().GetCallqueue().CallLater(UpdateLightState, m_iUpdateInterval, true);
		}

		GetGame().GetCallqueue().CallLater(FindLightChildren, 1000, false);
	}

	protected void FindLightChildren() {
		//Print("[RL_StreetLightComponent] FindLightChildren");
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !m_lightChildren) return;

		m_lightChildren.Clear();
		bool isNight = IsNight();
		
		LightEntity lightEnt = LightEntity.Cast(owner);
		if (lightEnt) {
			//Print("[RL_StreetLightComponent] FindLightChildren inserted");
			m_lightChildren.Insert(lightEnt);
			m_allLights.Insert(lightEnt);
			lightEnt.SetEnabled(isNight);
		}

		IEntity child = owner.GetChildren();
		while (child) {
			LightEntity lightChild = LightEntity.Cast(child);

			if (lightChild && m_lightChildren && !m_lightChildren.Contains(lightChild)) {
				//Print("[RL_StreetLightComponent] FindLightChildren inserted child");
				m_lightChildren.Insert(lightChild);
				m_allLights.Insert(lightChild);
				lightChild.SetEnabled(isNight);
			}

			child = child.GetSibling();
		}
	}

	protected void UpdateLightState() {
		//Print("[RL_StreetLightComponent] UpdateLightState");
		if (IsNight() && !m_bLightState) {
			m_bLightState = true;
			UpdateAllLightEntityState();
		} else if (!IsNight() && m_bLightState) {
			m_bLightState = false;
			UpdateAllLightEntityState();
		}
	}

	protected bool IsNight() {
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world) return false;

		TimeAndWeatherManagerEntity manager = world.GetTimeAndWeatherManager();
		if (!manager) return false;

		TimeContainer timeContainer = manager.GetTime();
		int currentHour = timeContainer.m_iHours;

		return manager.IsNightHour(currentHour);
	}

	protected static void UpdateAllLightEntityState() {
		if (!m_allLights || m_allLights.Count() < 1) return;
		Print("[RL_StreetLightComponent] UpdateAllLightEntityState state=" + m_bLightState);
		foreach (LightEntity lightEnt : m_allLights) {
			if (!lightEnt) continue;
			//Print("[RL_StreetLightComponent] UpdateLightEntityState state=" + m_bLightState + " ent=" + lightEnt);
			if (m_bLightState != lightEnt.IsEnabled()) lightEnt.SetEnabled(m_bLightState);
		}
	}

	override void OnDelete(IEntity owner) {
		if (!m_lightChildren) return;
		foreach (LightEntity lightChild : m_lightChildren) {
			if (!lightChild) continue;
			//Print("[RL_StreetLightComponent] OnDelete removing ent=" + lightChild);
			if (m_allLights && m_allLights.Contains(lightChild)) m_allLights.RemoveItem(lightChild);
		}
	}
}
