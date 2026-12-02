modded class SCR_ChimeraCharacter {
	static const string m_sKidneyPrefab = "{043F26BCC79593CC}Prefabs/Items/Kidney.et";

	void CollectKidneyLocal() {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_CollectKidneyLocal);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CollectKidneyLocal() {
		if (RL_Utils.IsDedicatedServer()) return;
        RpcDo_GatherGesture();

		GetGame().GetCallqueue().CallLater(EquipKidney, 1000, false);
	}

    protected void EquipKidney() {
        RL_InventoryUtils.EquipGadget(this, m_sKidneyPrefab);
    }
}
