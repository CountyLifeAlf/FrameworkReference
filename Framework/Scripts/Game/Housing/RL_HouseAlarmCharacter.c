//! House alarm (RL_HouseDoorComponent.TripAlarm): the owner's private marker on their house
modded class SCR_ChimeraCharacter {
	protected IEntity m_HouseAlarmMarker;	// client: replaced by the next alarm, so there is never more than one

	//! Server: marks the house on the owning player's map for durationMs
	void ShowHouseAlarmMarker(vector position, int durationMs) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_ShowHouseAlarmMarker, position, durationMs);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowHouseAlarmMarker(vector position, int durationMs) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;

		if (m_HouseAlarmMarker) RL_MapUtils.DeleteMarkerEntity(m_HouseAlarmMarker);
		m_HouseAlarmMarker = RL_MapUtils.CreateMarkerClient(position, "House Alarm", "HOUSE", Color.FromInt(0xFFFF0000), durationMs);
	}
}
