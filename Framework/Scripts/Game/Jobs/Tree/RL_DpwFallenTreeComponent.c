// On every fallen-tree stage prefab (whole trunk, then sections). Stages are swapped by spawning the next prefab,
// so stream-in and late joiners need nothing beyond the replicated cut counter. The last stage drops its wood as
// ground items when its final cut is done.
[ComponentEditorProps(category: "Narcos/Jobs", description: "DPW fallen tree stage")]
class RL_DpwFallenTreeComponentClass : ScriptComponentClass {}

class RL_DpwFallenTreeComponent : ScriptComponent
{
	[Attribute("2", desc: "Chainsaw cuts needed to finish this stage")]
	protected int m_iCutsRequired;

	[Attribute("", UIWidgets.ResourceNamePicker, "Stage spawned when all cuts are done (empty = last stage, drops wood)", params: "et")]
	protected ResourceName m_rNextStage;

	[Attribute("0", desc: "Last stage only: wood items dropped on the ground when the final cut is done")]
	protected int m_iWoodPieces;

	[Attribute("{2538E3D082318D64}Prefabs/Items/Jobs/DPW_WoodDebris.et", UIWidgets.ResourceNamePicker, "Item dropped per wood piece", params: "et")]
	protected ResourceName m_rWoodItem;

	[Attribute("Cutting tree", desc: "Progress bar text while cutting this stage")]
	protected string m_sCutText;

	[RplProp()]
	protected int m_iCutsDone;

	bool NeedsCutting() { return m_iCutsDone < m_iCutsRequired; }
	int GetCutsDone() { return m_iCutsDone; }
	int GetCutsRequired() { return m_iCutsRequired; }
	string GetCutText() { return m_sCutText; }
	ResourceName GetNextStage() { return m_rNextStage; }
	int GetWoodPieces() { return m_iWoodPieces; }
	ResourceName GetWoodItem() { return m_rWoodItem; }

	// Server only. Returns true when this cut finished the stage.
	bool AddCut()
	{
		if (!Replication.IsServer() || !NeedsCutting()) return false;
		m_iCutsDone++;
		Replication.BumpMe();
		return !NeedsCutting();
	}

	// The chainsaw's engine state is server-authoritative and replicated, so this is valid on clients (prompt) and
	// on the server (cut validation). Pointer lookups only; safe for prompt checks.
	static bool IsHoldingRunningChainsaw(SCR_ChimeraCharacter character)
	{
		if (!character) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return false;
		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager) return false;
		BaseWeaponComponent weapon = weaponManager.GetCurrentWeapon();
		if (!weapon) return false;
		IEntity weaponEntity = weapon.GetOwner();
		if (!weaponEntity) return false;
		NC_ChainsawEngineComponent saw = NC_ChainsawEngineComponent.Cast(weaponEntity.FindComponent(NC_ChainsawEngineComponent));
		return saw && saw.IsRunning();
	}
}
