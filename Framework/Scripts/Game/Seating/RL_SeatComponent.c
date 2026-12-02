[ComponentEditorProps(category: "NarcosLife/Seating", description: "Marks a server-spawned furniture seat. Lives only while someone is sitting.")]
class RL_SeatComponentClass : ScriptComponentClass {}

//! On the slim seat prefabs (Prefabs/Seating). Identifies furniture seats so seated players can be
//! told apart from players in real vehicles, and reports deletion to RL_SeatManager on the server.
class RL_SeatComponent : ScriptComponent
{
	// Server only: occupancy key in RL_SeatManager
	protected string m_sSeatKey;

	protected BaseCompartmentSlot m_Slot;

	// Every spawned seat in this world (server, and clients once streamed in). Seats only exist while
	// someone sits, so this is roughly "seated players in range" and usually empty. Occupancy checks
	// run from action prompts every frame, so they loop this instead of querying the world.
	protected static ref array<RL_SeatComponent> s_aLive = {};

	void SetSeatKey(string key) { m_sSeatKey = key; }
	string GetSeatKey() { return m_sSeatKey; }

	//------------------------------------------------------------------------------------------------
	//! Server, straight after spawning: before the seat is first sent to clients.
	void OnSpawnedByManager(string key)
	{
		m_sSeatKey = key;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_aLive.Insert(this);
	}

	//------------------------------------------------------------------------------------------------
	static bool AnyLive()
	{
		return !s_aLive.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! Spawned seat whose origin is within `radius` of `position`, or null. With `occupiedOnly`, a seat
	//! that has already been emptied (waiting to be deleted) does not count. Origin distance, not bounds:
	//! otherwise a seat blocks its neighbours on a bench.
	static RL_SeatComponent FindNear(vector position, float radius, bool occupiedOnly = false)
	{
		float radiusSq = radius * radius;
		foreach (RL_SeatComponent seat : s_aLive)
		{
			if (!seat) continue;
			IEntity owner = seat.GetOwner();
			if (!owner || owner.IsDeleted()) continue;
			if (vector.DistanceSq(owner.GetOrigin(), position) > radiusSq) continue;
			if (occupiedOnly && !seat.HasOccupant()) continue;
			return seat;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	bool HasOccupant()
	{
		if (!m_Slot)
		{
			BaseCompartmentManagerComponent compartments = RL_Comp<BaseCompartmentManagerComponent>.Find(GetOwner());
			if (!compartments) return false;
			array<BaseCompartmentSlot> slots = {};
			compartments.GetCompartments(slots);
			if (slots.IsEmpty()) return false;
			m_Slot = slots[0];	// seat prefabs have exactly one compartment
		}
		return m_Slot.GetOccupant() != null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aLive.RemoveItem(this);
		if (Replication.IsServer() && !m_sSeatKey.IsEmpty())
			RL_SeatManager.OnSeatDeleted(m_sSeatKey, EPF_NetworkUtils.GetRplId(owner));
		super.OnDelete(owner);
	}
}
