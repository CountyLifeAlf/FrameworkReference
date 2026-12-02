[BaseContainerProps()]
class RL_TrafficLightChild : RL_LightChild {
	override void Spawn(IEntity parent) {
		if (!parent) return;
		//if (RL_Utils.IsDedicatedServer()) Print("[RL_TrafficLightChild] Spawn");
		m_currentLV = m_DayLV;

		LightFlags flags;
		//LightFlags flags = LightFlags.DYNAMIC;

		vector color = m_vLightColor;
		color.Normalize();

		m_LightEntity = LightEntity.CreateLight(m_eLightType, flags, m_fRadius, Color.FromVector(color), m_currentLV, m_vLightOffset, "0 0 1");

		m_LightEntity.SetConeAngle(m_fConeAngle);
		m_LightEntity.SetNearPlane(m_NearPlane);

		//m_LightEntity.SetLensFlareType(LightLensFlareType.Disabled);
		m_LightEntity.SetLensFlareScale(0.5);
	  	//m_LightEntity.SetColor(Color.FromVector(color), m_currentLV);

		parent.AddChild(m_LightEntity, parent.GetPivot());
	}
}
