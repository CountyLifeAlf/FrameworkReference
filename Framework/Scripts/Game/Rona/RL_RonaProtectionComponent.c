class RL_RonaProtectionComponentClass : ScriptComponentClass {}

class RL_RonaProtectionComponent : ScriptComponent {
	[Attribute(category: "Rona", defvalue: "20")]
	protected float m_fProtectionValue;

	float GetProtectionValue() { return m_fProtectionValue; }
}
