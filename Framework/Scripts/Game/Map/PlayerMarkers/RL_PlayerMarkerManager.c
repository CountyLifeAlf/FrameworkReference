//! Server state for one player. ID-only: the character is re-resolved from the player id every tick and never stored.
class RL_PlayerMarkerState
{
	int m_iPlayerId;
	RL_PlayerMarkerEntity m_Marker;
	RplId m_CharacterRplId;
	ref RL_MarkerSubjectInfo m_Info = new RL_MarkerSubjectInfo();
	bool m_bHasGps;
	bool m_bGpsDirty = true;
	//! Marker was just spawned: it streams to everyone by default, so the first refresh sets every connection
	bool m_bNewMarker;
	//! Send the position even if it hasn't moved (new marker or a new viewer)
	bool m_bForcePos;
	bool m_bQueued;
	//! Player ids this marker is currently streamed to
	ref set<int> m_Viewers = new set<int>();

	//------------------------------------------------------------------------------------------------
	void RL_PlayerMarkerState()
	{
		m_CharacterRplId = RplId.Invalid();
	}
}

//! Server-only. Spawns one RL_PlayerMarkerEntity per player, moves it every TICK_MS, and streams it only to
//! players allowed by RL_PlayerMarkerRules.CanSee. All change detection is a cheap per-tick snapshot compare,
//! so a missed event can't leave positions streaming to the wrong player for longer than one tick.
class RL_PlayerMarkerManager
{
	static const ResourceName MARKER_PREFAB = "{685F5BB0994291AC}Prefabs/World/Locations/Common/RL_PlayerMarker.et";

	protected static const int TICK_MS = 2000;
	protected static const float MIN_MOVE_SQ = 4.0;			// 2 m
	protected static const float MIN_TURN_DEG = 10.0;
	protected static const int GPS_RECOUNT_TICKS = 8;		// safety recount ~every 16 s, staggered per player

	protected static ref RL_PlayerMarkerManager s_Instance;
	protected static bool s_bStartAttempted;

	protected ref map<int, ref RL_PlayerMarkerState> m_mStates = new map<int, ref RL_PlayerMarkerState>();
	protected ref array<RL_PlayerMarkerState> m_aChanged = {};
	protected ref array<int> m_aPlayers = {};
	protected ref array<int> m_aDeparted = {};
	protected ref RL_MarkerSubjectInfo m_ScratchInfo = new RL_MarkerSubjectInfo();
	protected ref RL_GpsTrackerPredicate m_GpsPredicate = new RL_GpsTrackerPredicate();
	protected ref Resource m_MarkerResource;
	protected int m_iTick;
	protected bool m_bSpawnErrorLogged;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		if (!Replication.IsServer())
			return;

		s_bStartAttempted = true;

		if (s_Instance)
		{
			s_Instance.Stop();
			s_Instance = null;
		}

		s_Instance = new RL_PlayerMarkerManager();
		s_Instance.Init();
	}

	//------------------------------------------------------------------------------------------------
	//! Fallback in case the game mode never enters its GAME state
	static void EnsureStarted()
	{
		if (!s_bStartAttempted)
			Start();
	}

	//------------------------------------------------------------------------------------------------
	static RL_PlayerMarkerManager GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Inventory changed on a character; recount its GPS on the next tick
	static void MarkGpsDirty(IEntity character)
	{
		if (!s_Instance || !character)
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(character);
		if (playerId <= 0)
			return;

		RL_PlayerMarkerState state = s_Instance.m_mStates.Get(playerId);
		if (state)
			state.m_bGpsDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	//! New connections receive every streamable marker by default; stream them all out until the next tick
	//! decides what this player may see.
	void OnPlayerConnected(int playerId)
	{
		RplIdentity identity;
		if (!GetIdentity(playerId, identity))
			return;

		foreach (int id, RL_PlayerMarkerState state : m_mStates)
		{
			if (!state.m_Marker)
				continue;

			RplComponent rpl = state.m_Marker.GetRplComponent();
			if (rpl)
				rpl.EnableStreamingConNode(identity, true);

			state.m_Viewers.RemoveItem(playerId);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Init()
	{
		m_MarkerResource = Resource.Load(MARKER_PREFAB);
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
		PrintFormat("[RL_PlayerMarkers] Started (tick %1 ms)", TICK_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		GetGame().GetCallqueue().Remove(Tick);

		foreach (int id, RL_PlayerMarkerState state : m_mStates)
		{
			DeleteMarker(state);
		}

		m_mStates.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_iTick++;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		m_aPlayers.Clear();
		playerManager.GetPlayers(m_aPlayers);

		RemoveDepartedPlayers();

		foreach (int playerId : m_aPlayers)
		{
			UpdateRealPlayer(playerManager, playerId);
		}

		// Includes anything queued between ticks
		foreach (RL_PlayerMarkerState changed : m_aChanged)
		{
			changed.m_bQueued = false;
			RefreshSubject(changed);
			RefreshViewer(changed);
		}
		m_aChanged.Clear();

		UpdatePositions(playerManager);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveDepartedPlayers()
	{
		m_aDeparted.Clear();
		foreach (int id, RL_PlayerMarkerState state : m_mStates)
		{
			if (!m_aPlayers.Contains(id))
				m_aDeparted.Insert(id);
		}

		foreach (int departedId : m_aDeparted)
		{
			DeleteMarker(m_mStates.Get(departedId));
			m_mStates.Remove(departedId);

			foreach (int otherId, RL_PlayerMarkerState other : m_mStates)
			{
				other.m_Viewers.RemoveItem(departedId);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateRealPlayer(PlayerManager playerManager, int playerId)
	{
		RL_PlayerMarkerState state = m_mStates.Get(playerId);
		if (!state)
		{
			state = new RL_PlayerMarkerState();
			state.m_iPlayerId = playerId;
			m_mStates.Insert(playerId, state);
			QueueChanged(state);
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
		if (!character || character.IsDeleted())
		{
			// No body (respawn screen): no marker, and as a viewer they see nothing
			DeleteMarker(state);
			state.m_CharacterRplId = RplId.Invalid();
			m_ScratchInfo.m_iFlags = RL_EPlayerMarkerFlag.DEAD;
			m_ScratchInfo.m_iGangId = -1;
			ApplyInfo(state, m_ScratchInfo);
			return;
		}

		// New life: fresh marker pointing at the new body
		RplId characterRplId = GetRplId(character);
		if (characterRplId != state.m_CharacterRplId)
		{
			DeleteMarker(state);
			state.m_CharacterRplId = characterRplId;
			state.m_bGpsDirty = true;
		}

		RL_MarkerSubjectInfo.FromCharacter(character, false, m_ScratchInfo);
		if (m_ScratchInfo.NeedsGps())
		{
			if (state.m_bGpsDirty || ((m_iTick + playerId) % GPS_RECOUNT_TICKS) == 0)
			{
				state.m_bHasGps = HasGpsTracker(character);
				state.m_bGpsDirty = false;
			}

			if (state.m_bHasGps)
				m_ScratchInfo.m_iFlags |= RL_EPlayerMarkerFlag.GPS;
		}
		else
		{
			// Recount straight away once they join a job or gang
			state.m_bHasGps = false;
			state.m_bGpsDirty = true;
		}

		if (!state.m_Marker && !SpawnMarker(state, character))
			return;

		ApplyInfo(state, m_ScratchInfo);

		string label = RL_PlayerMarkerRules.BuildLabel(state.m_Info, character.GetCharacterName(), character.GetMapPrefix());
		state.m_Marker.SetLabel(label);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyInfo(notnull RL_PlayerMarkerState state, notnull RL_MarkerSubjectInfo info)
	{
		if (!info.Equals(state.m_Info))
		{
			state.m_Info.CopyFrom(info);
			QueueChanged(state);
		}

		if (state.m_Marker)
			state.m_Marker.SetState(info.m_iFlags, info.m_iGangId);
	}

	//------------------------------------------------------------------------------------------------
	protected void QueueChanged(notnull RL_PlayerMarkerState state)
	{
		if (state.m_bQueued)
			return;

		state.m_bQueued = true;
		m_aChanged.Insert(state);
	}

	//------------------------------------------------------------------------------------------------
	//! Who may see this player's marker
	protected void RefreshSubject(notnull RL_PlayerMarkerState subject)
	{
		if (!subject.m_Marker)
			return;

		bool force = subject.m_bNewMarker;
		subject.m_bNewMarker = false;

		foreach (int viewerId, RL_PlayerMarkerState viewer : m_mStates)
		{
			// Own marker never streams to its owner; the client draws itself from its own character
			bool allowed = viewer != subject && RL_PlayerMarkerRules.CanSee(viewer.m_Info, subject.m_Info);
			ApplyVisibility(subject, viewer, allowed, force);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Which markers this player may see
	protected void RefreshViewer(notnull RL_PlayerMarkerState viewer)
	{
		foreach (int subjectId, RL_PlayerMarkerState subject : m_mStates)
		{
			if (subject == viewer || !subject.m_Marker || subject.m_bNewMarker)
				continue;

			ApplyVisibility(subject, viewer, RL_PlayerMarkerRules.CanSee(viewer.m_Info, subject.m_Info), false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyVisibility(notnull RL_PlayerMarkerState subject, notnull RL_PlayerMarkerState viewer, bool allowed, bool force)
	{
		int viewerId = viewer.m_iPlayerId;
		bool had = subject.m_Viewers.Contains(viewerId);
		if (!force && had == allowed)
			return;

		RplIdentity identity;
		if (!GetIdentity(viewerId, identity))
			return;

		RplComponent rpl = subject.m_Marker.GetRplComponent();
		if (!rpl)
			return;

		rpl.EnableStreamingConNode(identity, !allowed);

		if (allowed)
		{
			// Newly visible: make sure the viewer receives a current position
			if (!had)
				subject.m_bForcePos = true;

			subject.m_Viewers.Insert(viewerId);
		}
		else
		{
			subject.m_Viewers.RemoveItem(viewerId);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdatePositions(PlayerManager playerManager)
	{
		foreach (int id, RL_PlayerMarkerState state : m_mStates)
		{
			if (!state.m_Marker)
				continue;

			// Nobody can see it: don't bother updating until someone can (m_bForcePos is set then)
			if (state.m_Viewers.IsEmpty() && !state.m_bForcePos)
				continue;

			IEntity character = playerManager.GetPlayerControlledEntity(id);
			if (!character)
				continue;

			state.m_Marker.SetPosYaw(character.GetOrigin(), character.GetYawPitchRoll()[0], MIN_MOVE_SQ, MIN_TURN_DEG, state.m_bForcePos);
			state.m_bForcePos = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool SpawnMarker(notnull RL_PlayerMarkerState state, IEntity target)
	{
		IEntity entity = RL_Utils.SpawnEntityPrefab(m_MarkerResource);
		state.m_Marker = RL_PlayerMarkerEntity.Cast(entity);
		if (!state.m_Marker)
		{
			if (entity)
				SCR_EntityHelper.DeleteEntityAndChildren(entity);

			if (!m_bSpawnErrorLogged)
			{
				Print(string.Format("[RL_PlayerMarkers] Failed to spawn %1", MARKER_PREFAB), LogLevel.ERROR);
				m_bSpawnErrorLogged = true;
			}

			return false;
		}

		state.m_Marker.InitServer(state.m_iPlayerId, target);
		state.m_Viewers.Clear();
		state.m_bNewMarker = true;
		state.m_bForcePos = true;
		QueueChanged(state);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteMarker(RL_PlayerMarkerState state)
	{
		if (!state || !state.m_Marker)
			return;

		SCR_EntityHelper.DeleteEntityAndChildren(state.m_Marker);
		state.m_Marker = null;
		state.m_Viewers.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasGpsTracker(notnull IEntity character)
	{
		SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		return inventory.FindItem(m_GpsPredicate, EStoragePurpose.PURPOSE_ANY) != null;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool GetIdentity(int playerId, out RplIdentity identity)
	{
		PlayerController controller = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!controller)
			return false;

		identity = controller.GetRplIdentity();
		return identity.IsValid();
	}

	//------------------------------------------------------------------------------------------------
	protected static RplId GetRplId(IEntity entity)
	{
		RplComponent rpl = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();

		return rpl.Id();
	}
}
