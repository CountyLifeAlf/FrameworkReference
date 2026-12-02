//! One spawned seat. ID-only: never holds the character or the seat entity.
class RL_SeatOccupancy : Managed
{
	string m_sKey;
	RplId m_SeatId;
	string m_sCharacterId;
	bool m_bEntered;
	int m_iCreatedTick;
	bool m_bPlacedByPolice;	// a handcuffed suspect seated by an officer: being restrained is expected
}

//! Server-side owner of furniture seats. Persistent singleton so delayed checks never run on a
//! character that may have been deleted: callbacks carry (key, seat RplId) and re-resolve both.
//! Seats exist only while occupied; nothing is persisted and a restart starts empty.
class RL_SeatManager : Managed
{
	protected static ref RL_SeatManager s_Instance;

	protected static const int REQUEST_COOLDOWN_MS = 1000;
	protected static const int SWEEP_INTERVAL_MS = 10000;
	protected static const int EMPTY_CHECK_MS = 500;
	protected static const int EMPTY_CHECK_ATTEMPTS = 8;	// 4 s for the occupant to get out before the seat goes anyway
	protected static const float WANTED_SEAT_TOLERANCE = 0.3;
	protected static const float POLICE_SEAT_REACH = 3.0;	// officer to suspect, metres

	protected ref map<string, ref RL_SeatOccupancy> m_mByKey = new map<string, ref RL_SeatOccupancy>();
	protected ref map<string, string> m_mKeyByCharacter = new map<string, string>();
	protected ref map<string, int> m_mLastRequestTick = new map<string, int>();
	protected bool m_bSweepQueued;

	static RL_SeatManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_SeatManager();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Who the manager thinks a character is: the backend character ID for players, empty for anything else.
	static string GetOccupantId(SCR_ChimeraCharacter character)
	{
		if (!character) return string.Empty;	// no IsDeleted check: also used from the deletion hook
		if (character.IsValidCharacter()) return character.GetCharacterId();
		return string.Empty;
	}

	int GetActiveCount() { return m_mByKey.Count(); }
	bool IsKeyTaken(string key) { return m_mByKey.Contains(key); }

	//------------------------------------------------------------------------------------------------
	//! The character asked to sit on the configured seat point nearest `seatPosition`.
	//! Everything is re-derived here; the client only says which seat it is looking at.
	void RequestSit(notnull SCR_ChimeraCharacter character, vector seatPosition)
	{
		if (!Replication.IsServer() || character.IsDeleted() || !character.IsValidCharacter()) return;
		string characterId = character.GetCharacterId();

		int now = System.GetTickCount();
		int lastRequest;
		if (m_mLastRequestTick.Find(characterId, lastRequest) && now - lastRequest < REQUEST_COOLDOWN_MS) return;
		m_mLastRequestTick.Set(characterId, now);

		if (m_mKeyByCharacter.Contains(characterId)) return;

		string reason;
		if (!RL_SeatUtils.CanSit(character, reason))
		{
			if (!reason.IsEmpty()) character.Notify(reason, "SEAT", 4, RL_NotificationType.ERROR);
			return;
		}

		RL_SeatCandidate candidate = RL_SeatUtils.FindSeat(character.GetOrigin(), seatPosition, WANTED_SEAT_TOLERANCE);
		if (!candidate || m_mByKey.Contains(candidate.m_sKey))
		{
			character.Notify("That seat is taken or too far away.", "SEAT", 4, RL_NotificationType.ERROR);
			return;
		}

		SpawnAndSeat(character, characterId, candidate);
	}

	//------------------------------------------------------------------------------------------------
	//! An officer seats a handcuffed suspect on the seat point nearest `seatPosition` (next to the suspect).
	//! Same rules as putting a cuffed suspect in a car; the suspect stays seated until pulled out.
	void SeatRestrained(notnull SCR_ChimeraCharacter officer, notnull SCR_ChimeraCharacter suspect, vector seatPosition)
	{
		if (!Replication.IsServer() || officer.IsDeleted() || suspect.IsDeleted() || officer == suspect) return;
		if (!officer.IsValidCharacter() || !suspect.IsValidCharacter()) return;

		string officerId = officer.GetCharacterId();
		int now = System.GetTickCount();
		int lastRequest;
		if (m_mLastRequestTick.Find(officerId, lastRequest) && now - lastRequest < REQUEST_COOLDOWN_MS) return;
		m_mLastRequestTick.Set(officerId, now);

		if (!officer.IsPolice() || officer.IsRestrained() || officer.IsInVehicle() || !RL_MedicalUtils.IsAlive(officer)) return;
		if (!suspect.IsHandcuffed() || suspect.IsInVehicle() || !RL_MedicalUtils.IsAlive(suspect)) return;
		if (vector.Distance(officer.GetOrigin(), suspect.GetOrigin()) > POLICE_SEAT_REACH) return;

		string suspectId = suspect.GetCharacterId();
		if (m_mKeyByCharacter.Contains(suspectId)) return;
		CompartmentAccessComponent access = suspect.GetCompartmentAccessComponent();
		if (!access || access.IsGettingIn() || access.IsGettingOut()) return;

		RL_SeatCandidate candidate = RL_SeatUtils.FindSeat(suspect.GetOrigin(), seatPosition, WANTED_SEAT_TOLERANCE);
		if (!candidate || m_mByKey.Contains(candidate.m_sKey))
		{
			officer.Notify("That seat is taken or too far from the suspect.", "SEAT", 4, RL_NotificationType.ERROR);
			return;
		}

		if (suspect.GetEscortState()) suspect.ForceStopEscortAction();
		suspect.CancelGestures(false);

		string key = SpawnAndSeat(suspect, suspectId, candidate, true);
		if (!key.IsEmpty())
			PrintFormat("[RL_SeatManager] Officer cid=%1 seated suspect cid=%2 key=%3", officerId, suspectId, key);
	}

	//------------------------------------------------------------------------------------------------
	//! Spawn the seat for `candidate` and move `character` into it. Callers have already validated
	//! the character. Returns the occupancy key, or empty on failure.
	string SpawnAndSeat(notnull SCR_ChimeraCharacter character, string occupantId, notnull RL_SeatCandidate candidate, bool placedByPolice = false)
	{
		RL_SeatConfig config = RL_SeatUtils.GetConfig();
		if (!config || !config.m_bEnabled || occupantId.IsEmpty() || m_mByKey.Contains(candidate.m_sKey) || m_mKeyByCharacter.Contains(occupantId))
			return string.Empty;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		for (int i = 0; i < 4; i++) params.Transform[i] = candidate.m_vTransform[i];

		IEntity seat = RL_Utils.SpawnEntityPrefab(config.GetSeatPrefab(candidate.m_Point.m_eType), params);
		if (!seat) return string.Empty;
		int now = System.GetTickCount();

		RL_SeatComponent seatComp = RL_Comp<RL_SeatComponent>.Find(seat);
		BaseCompartmentManagerComponent compartments = RL_Comp<BaseCompartmentManagerComponent>.Find(seat);
		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(character.GetCompartmentAccessComponent());
		RplId seatId = EPF_NetworkUtils.GetRplId(seat);
		array<BaseCompartmentSlot> slots = {};
		if (compartments) compartments.GetCompartments(slots);

		if (!seatComp || !access || !seatId.IsValid() || slots.IsEmpty())
		{
			Print("[RL_SeatManager] Seat prefab is missing a required component " + seat, LogLevel.ERROR);
			RL_Utils.DeleteRplEntity(seat, 0, "RL_Seat invalid prefab");
			return string.Empty;
		}

		RL_SeatOccupancy occupancy = new RL_SeatOccupancy();
		occupancy.m_sKey = candidate.m_sKey;
		occupancy.m_SeatId = seatId;
		occupancy.m_sCharacterId = occupantId;
		occupancy.m_iCreatedTick = now;
		occupancy.m_bPlacedByPolice = placedByPolice;
		m_mByKey.Set(occupancy.m_sKey, occupancy);
		m_mKeyByCharacter.Set(occupantId, occupancy.m_sKey);
		seatComp.OnSpawnedByManager(occupancy.m_sKey);

		// Server asks the owning client to teleport in; the client retries until the new seat has replicated.
		if (!access.MoveInVehicle(seat, ECompartmentType.CARGO, false, slots[0]))
		{
			Release(occupancy.m_sKey, "move in refused");
			return string.Empty;
		}

		PrintFormat("[RL_SeatManager] Seating cid=%1 key=%2 furniture=%3", occupantId, occupancy.m_sKey, candidate.m_Furniture);
		GetGame().GetCallqueue().CallLater(CheckEntered, config.m_iEnterTimeoutMs, false, occupancy.m_sKey, seatId);
		QueueSweep();
		return occupancy.m_sKey;
	}

	//------------------------------------------------------------------------------------------------
	//! Compartment event on the server. Anyone other than the expected character, or anyone who became
	//! ineligible between the request and arriving, is put straight back out.
	void OnSeatEntered(notnull IEntity seat, notnull SCR_ChimeraCharacter occupant)
	{
		RL_SeatComponent seatComp = RL_Comp<RL_SeatComponent>.Find(seat);
		if (!seatComp) return;
		string occupantId = GetOccupantId(occupant);
		RL_SeatOccupancy occupancy = m_mByKey.Get(seatComp.GetSeatKey());
		if (!occupancy || occupancy.m_SeatId != EPF_NetworkUtils.GetRplId(seat) || occupantId.IsEmpty() || occupancy.m_sCharacterId != occupantId)
		{
			PrintFormat("[RL_SeatManager] Unexpected occupant id=%1 in seat %2, ejecting", occupantId, seat);
			ForceOut(occupant);
			return;
		}

		occupancy.m_bEntered = true;
		if (!RL_MedicalUtils.IsAlive(occupant))
		{
			ForceOut(occupant);
			return;
		}
		bool restrained = occupant.IsRestrained() || occupant.GetEscortState() || occupant.GetEscortVehicle() != null;
		if (restrained && !(occupancy.m_bPlacedByPolice && occupant.IsHandcuffed()))
			ForceOut(occupant);
	}

	//------------------------------------------------------------------------------------------------
	void OnSeatLeft(notnull IEntity seat)
	{
		RL_SeatComponent seatComp = RL_Comp<RL_SeatComponent>.Find(seat);
		if (!seatComp) return;
		RL_SeatOccupancy occupancy = m_mByKey.Get(seatComp.GetSeatKey());
		if (!occupancy || occupancy.m_SeatId != EPF_NetworkUtils.GetRplId(seat)) return;
		Release(occupancy.m_sKey, "left seat");
	}

	//------------------------------------------------------------------------------------------------
	//! Stand whoever is in this seat up and remove it.
	void ReleaseKey(string key, string reason)
	{
		Release(key, reason);
	}

	//------------------------------------------------------------------------------------------------
	//! The seat entity is being deleted (by us, an admin, or world cleanup).
	static void OnSeatDeleted(string key, RplId seatId)
	{
		if (!s_Instance) return;
		RL_SeatOccupancy occupancy = s_Instance.m_mByKey.Get(key);
		if (!occupancy || occupancy.m_SeatId != seatId) return;
		s_Instance.Forget(occupancy);
	}

	//------------------------------------------------------------------------------------------------
	//! The character entity is being deleted (disconnect, respawn, admin delete). Static so a
	//! deletion during shutdown never creates the manager.
	static void ReleaseCharacterIfSeated(string characterId)
	{
		if (!s_Instance || !GetGame() || characterId.IsEmpty()) return;
		string key;
		if (!s_Instance.m_mKeyByCharacter.Find(characterId, key)) return;
		s_Instance.Release(key, "character deleted");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckEntered(string key, RplId seatId)
	{
		RL_SeatOccupancy occupancy = m_mByKey.Get(key);
		if (!occupancy || occupancy.m_SeatId != seatId || occupancy.m_bEntered) return;

		SCR_ChimeraCharacter occupant = GetOccupant(seatId);
		if (occupant && GetOccupantId(occupant) == occupancy.m_sCharacterId)
		{
			occupancy.m_bEntered = true;
			return;
		}
		Release(key, "enter timeout");
	}

	//------------------------------------------------------------------------------------------------
	//! Backstop for missed events: drops seats whose entity is gone or that nobody is sitting in.
	protected void Sweep()
	{
		m_bSweepQueued = false;
		RL_SeatConfig config = RL_SeatUtils.GetConfig();
		int timeout = 6000;
		if (config) timeout = config.m_iEnterTimeoutMs;
		int now = System.GetTickCount();

		array<string> stale = {};
		foreach (string key, RL_SeatOccupancy occupancy : m_mByKey)
		{
			IEntity seat = EPF_NetworkUtils.FindEntityByRplId(occupancy.m_SeatId);
			if (!seat || seat.IsDeleted())
			{
				stale.Insert(key);
				continue;
			}
			if (!occupancy.m_bEntered && now - occupancy.m_iCreatedTick < timeout) continue;
			SCR_ChimeraCharacter occupant = GetOccupant(occupancy.m_SeatId);
			if (!occupant || GetOccupantId(occupant) != occupancy.m_sCharacterId) stale.Insert(key);
		}
		foreach (string staleKey : stale)
			Release(staleKey, "sweep");

		QueueSweep();
	}

	protected void QueueSweep()
	{
		if (m_bSweepQueued || m_mByKey.IsEmpty()) return;
		m_bSweepQueued = true;
		GetGame().GetCallqueue().CallLater(Sweep, SWEEP_INTERVAL_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Forget the seat, stand anyone in it up, and delete it once it is empty.
	protected void Release(string key, string reason)
	{
		RL_SeatOccupancy occupancy = m_mByKey.Get(key);
		if (!occupancy) return;
		RplId seatId = occupancy.m_SeatId;
		Forget(occupancy);

		IEntity seat = EPF_NetworkUtils.FindEntityByRplId(seatId);
		if (!seat || seat.IsDeleted()) return;
		RL_SeatComponent seatComp = RL_Comp<RL_SeatComponent>.Find(seat);
		if (seatComp) seatComp.SetSeatKey(string.Empty);

		SCR_ChimeraCharacter occupant = GetOccupant(seatId);
		if (occupant) ForceOut(occupant);
		PrintFormat("[RL_SeatManager] Release key=%1 reason=%2", key, reason);
		DeleteWhenEmpty(seatId, 0, System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	//! Never delete a seat with someone still in it while they are on their way out: deleting a
	//! compartment under its occupant is what strands characters.
	protected void DeleteWhenEmpty(RplId seatId, int attempt, int releaseTick)
	{
		IEntity seat = EPF_NetworkUtils.FindEntityByRplId(seatId);
		if (!seat || seat.IsDeleted()) return;

		SCR_ChimeraCharacter occupant = GetOccupant(seatId);
		if (occupant && attempt < EMPTY_CHECK_ATTEMPTS)
		{
			if (attempt == EMPTY_CHECK_ATTEMPTS / 2) ForceOut(occupant);	// ask once more halfway through
			GetGame().GetCallqueue().CallLater(DeleteWhenEmpty, EMPTY_CHECK_MS, false, seatId, attempt + 1, releaseTick);
			return;
		}

		if (occupant)
			PrintFormat("[RL_SeatManager] Seat %1 still occupied by id=%2 after %3 ms, deleting anyway", seat, GetOccupantId(occupant), System.GetTickCount() - releaseTick);
		RL_Utils.DeleteRplEntity(seat, 0, "RL_Seat release");
	}

	//------------------------------------------------------------------------------------------------
	//! Players are stood up by their own client; characters the server controls (bots, NPCs)
	//! are stood up here, because the owner RPC path does nothing on a dedicated server.
	protected void ForceOut(notnull SCR_ChimeraCharacter occupant)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (playerManager && playerManager.GetPlayerIdFromControlledEntity(occupant) != 0)
		{
			occupant.GetOutVehicle();
			return;
		}

		CompartmentAccessComponent access = occupant.GetCompartmentAccessComponent();
		if (!access || !access.IsInCompartment() || access.IsGettingOut()) return;
		if (RL_SeatUtils.StandUpOnSeat(occupant, access)) return;
		if (!access.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false))
		{
			vector exitTransform[4];
			access.FindSuitableTeleportLocation(exitTransform);
			access.GetOutVehicle_NoDoor(exitTransform, false, false);
		}
	}

	protected void Forget(RL_SeatOccupancy occupancy)
	{
		string mappedKey;
		if (m_mKeyByCharacter.Find(occupancy.m_sCharacterId, mappedKey) && mappedKey == occupancy.m_sKey)
			m_mKeyByCharacter.Remove(occupancy.m_sCharacterId);
		m_mByKey.Remove(occupancy.m_sKey);
	}

	protected SCR_ChimeraCharacter GetOccupant(RplId seatId)
	{
		IEntity seat = EPF_NetworkUtils.FindEntityByRplId(seatId);
		if (!seat || seat.IsDeleted()) return null;
		BaseCompartmentManagerComponent compartments = RL_Comp<BaseCompartmentManagerComponent>.Find(seat);
		if (!compartments) return null;
		array<BaseCompartmentSlot> slots = {};
		compartments.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!slot) continue;
			SCR_ChimeraCharacter occupant = SCR_ChimeraCharacter.Cast(slot.GetOccupant());
			if (occupant && !occupant.IsDeleted()) return occupant;
		}
		return null;
	}
}
