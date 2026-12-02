[ComponentEditorProps(category: "NarcosLife/Identity", description: "Marks a placed forging kit")]
class RL_ForgingKitComponentClass : ScriptComponentClass {}

//! On the placed forging kit (Prefabs/Items/Identity/ForgingKit.et). Identifies the kit for the
//! server; who may use it comes from the kit's RL_PickupComponent owner (the player who placed it).
class RL_ForgingKitComponent : ScriptComponent
{
	// Cached once: the forge prompt reads the placer every frame while someone looks at the kit
	protected RL_PickupComponent m_Pickup;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Pickup = RL_Comp<RL_PickupComponent>.Find(owner);
	}

	//! Character ID of the player who placed this kit, or empty
	string GetPlacerId()
	{
		if (!m_Pickup) return string.Empty;
		return m_Pickup.GetOwnerUid();
	}
}
