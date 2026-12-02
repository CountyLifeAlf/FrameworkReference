modded class SCR_ChimeraCharacter
{
	protected static const int MAP_PREFIX_MAX = 5;

	//! Server only: callsign prefix shown before the name on job-faction map markers
	protected string m_sMapPrefix;

	//------------------------------------------------------------------------------------------------
	string GetMapPrefix()
	{
		return m_sMapPrefix;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner's game: send the saved prefix (already formatted by RL_PhoneSettings)
	void SendMapPrefix(string prefix)
	{
		Rpc(RpcAsk_SetMapPrefix, prefix);
	}

	//------------------------------------------------------------------------------------------------
	//! Format checks happen in the player's game (a faked prefix is accepted). The server only caps the length,
	//! because it re-sends the label to the player's whole group.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetMapPrefix(string prefix)
	{
		if (prefix.Length() > MAP_PREFIX_MAX)
			prefix = prefix.Substring(0, MAP_PREFIX_MAX);

		m_sMapPrefix = prefix;
	}

	//------------------------------------------------------------------------------------------------
	override void InitCharacterLocal()
	{
		super.InitCharacterLocal();
		SendMapPrefix(RL_PhoneSettings.GetMapPrefix());
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameModeStart()
	{
		super.OnGameModeStart();
		RL_PlayerMarkerManager.Start();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);

		RL_PlayerMarkerManager.EnsureStarted();
		RL_PlayerMarkerManager markerManager = RL_PlayerMarkerManager.GetInstance();
		if (markerManager)
			markerManager.OnPlayerConnected(playerId);
	}
}

modded class SCR_InventoryStorageManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void OnItemAdded(BaseInventoryStorageComponent storageOwner, IEntity item)
	{
		super.OnItemAdded(storageOwner, item);
		RL_MarkGpsDirtyIfRelevant(item);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnItemRemoved(BaseInventoryStorageComponent storageOwner, IEntity item)
	{
		super.OnItemRemoved(storageOwner, item);
		RL_MarkGpsDirtyIfRelevant(item);
	}

	//------------------------------------------------------------------------------------------------
	//! A tracker itself, or a container that might hold one (backpack dropped/picked up)
	protected void RL_MarkGpsDirtyIfRelevant(IEntity item)
	{
		if (!item || !Replication.IsServer() || !RL_PlayerMarkerManager.GetInstance())
			return;

		if (!RL_GpsTrackerComponent.IsGpsItem(item) && !item.FindComponent(BaseInventoryStorageComponent))
			return;

		RL_PlayerMarkerManager.MarkGpsDirty(GetOwner());
	}
}
