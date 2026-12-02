enum RL_EDpwCargo
{
	TRASH,
	WOOD
}

// Marks a vehicle as a DPW work truck. DPW turn-in NPCs only empty vehicles that carry this component and accept
// the NPC's cargo (trash is garbage-truck only).
[ComponentEditorProps(category: "Narcos/Jobs", description: "Marks a vehicle as a DPW work truck for the turn-in NPCs")]
class RL_DpwVehicleComponentClass : ScriptComponentClass {}

class RL_DpwVehicleComponent : ScriptComponent
{
	[Attribute("0", desc: "Garbage NPC will unload trash bags from this vehicle")]
	protected bool m_bAcceptsTrash;

	[Attribute("1", desc: "Wood NPC will unload tree debris from this vehicle")]
	protected bool m_bAcceptsWood;

	bool Accepts(RL_EDpwCargo cargo)
	{
		if (cargo == RL_EDpwCargo.TRASH) return m_bAcceptsTrash;
		if (cargo == RL_EDpwCargo.WOOD) return m_bAcceptsWood;
		return false;
	}
}
