// On the world trash bag prop spawned by RL_DpwGarbageManager. Picking it up gives the DPW member one trash bag item.
[ComponentEditorProps(category: "Narcos/Jobs", description: "DPW trash bag world prop")]
class RL_DpwTrashBagComponentClass : ScriptComponentClass {}

class RL_DpwTrashBagComponent : ScriptComponent
{
	[Attribute("{CB001E25B90F7BB3}Prefabs/Items/Jobs/DPW_TrashBag.et", UIWidgets.ResourceNamePicker, "Item given when picked up", params: "et")]
	protected ResourceName m_rItemPrefab;

	[RplProp()]
	protected bool m_bCollected;

	bool IsCollected() { return m_bCollected; }

	// Server only. Expired: no more pickups while the delete waits out an EPF autosave.
	void Expire()
	{
		if (!Replication.IsServer() || m_bCollected) return;
		m_bCollected = true;
		Replication.BumpMe();
	}

	// Server only.
	void Collect(SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer() || m_bCollected || !character || character.IsDeleted()) return;
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		if (!RL_JobUtils.IsDpw(character) || !RL_Utils.CanPerformAction(character)) return;
		if (!RL_JobUtils.IsNear(character, owner.GetOrigin(), RL_JobTuning.DPW_PICKUP_MAX_DISTANCE)) return;

		m_bCollected = true;
		Replication.BumpMe();

		int added = RL_InventoryUtils.AddAmount(character, m_rItemPrefab, 1, true, "dpw_trash", character.GetCharacterId().ToInt());
		if (added <= 0)
		{
			m_bCollected = false;
			Replication.BumpMe();
			character.Notify("Couldn't pick up the bag.", "GARBAGE", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_DpwGarbageManager.GetInstance().OnBagCollected(owner);
		RL_Utils.DeleteRplEntity(owner, 0, "dpw_garbage_collected");
	}
}
