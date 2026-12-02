
[BaseContainerProps()]
class RL_LightChild
{
	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(LightType), desc: "")]
	protected LightType m_eLightType;	
	
	[Attribute("0 0 0", UIWidgets.EditBox, "")]
	protected vector m_vLightOffset;
	
	[Attribute("1 1 1", UIWidgets.ColorPicker, "")]
	protected vector m_vLightColor;
	
	[Attribute("0 0 0", UIWidgets.EditBox, "")]
	protected vector m_vLightConeDirection;
	
	[Attribute("130", UIWidgets.EditBox, "")]
	protected float m_fConeAngle;
	
	[Attribute("30", UIWidgets.EditBox, "")]
	protected float m_fRadius;
	
	[Attribute(desc: "")]
	protected string m_PivotPoint;
	
	[Attribute("0.01", desc: "", params: "0.01 2")]
	protected float m_NearPlane;
	
	[Attribute("0.5", desc: "", params: "0 3")]
	protected float m_NightLVAttenuation;
	
	[Attribute("15", desc: "", params: "0 20")]
	protected float m_DayLV;
	
	protected LightEntity m_LightEntity;
	
	protected float m_currentLV;
	
	protected float m_Sunrise, m_Sunset, m_MidnightOffset, m_NightDuration;
	
	LightEntity GetLight()
	{
		return m_LightEntity;
	}

	//m_LightEntity.SetColor(Color.FromVector(color), m_currentLV);

	void Spawn(IEntity parent)
	{
		if (!parent) return;
		Print("[RL_LightChild] Spawn");

		//m_currentLV = m_DayLV / (1 + Math.Pow(GetGame().GetWorld().GetCameraHDRBrightness(0), 0.5) * m_NightLVAttenuation);
		m_currentLV = 5;

		LightFlags flags;
		//LightFlags flags = LightFlags.DYNAMIC;

		vector color = m_vLightColor;
		color.Normalize();

		m_LightEntity = LightEntity.CreateLight(m_eLightType, 
												flags, 
												m_fRadius, 
												Color.FromVector(color), 
												m_currentLV,
												m_vLightOffset,
												m_vLightConeDirection);

		//m_LightEntity.SetConeAngle(m_fConeAngle);
		m_LightEntity.SetNearPlane(m_NearPlane);

		m_LightEntity.SetLensFlareType(LightLensFlareType.Disabled);

		Animation animaaaation = parent.GetAnimation();
		if (animaaaation) parent.AddChild(m_LightEntity, animaaaation.GetBoneIndex(m_PivotPoint));
	}
	
	void Destroy()
	{
		delete m_LightEntity;
	}
}
