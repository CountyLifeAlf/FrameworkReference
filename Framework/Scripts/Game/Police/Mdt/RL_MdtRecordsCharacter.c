// MDT Records RPCs for RL_MdtRecordsMenu (police only). The client sends only what was typed; the server works out who
// is asking, applies the per-officer limits (1 lookup per 5 s, 6 per minute, 10 different people per 10 minutes) and
// hands the lookup to RL_MdtRecordsService, which adds the server-wide caps. Person and VIN lookups share those limits;
// a VIN's owner counts as a person looked up. The Vehicles tab is answered only for the person this officer last looked
// up. Refusals are quiet (no cheater flags): a legitimate client can hit the cooldown through lag or a second MDT.
modded class SCR_ChimeraCharacter
{
	static const int MDT_LOOKUP_COOLDOWN_MS = 5000;
	static const int MDT_LOOKUPS_PER_MINUTE = 6;         // any result, misses included
	static const int MDT_MINUTE_MS = 60000;
	static const int MDT_PEOPLE_LIMIT = 10;              // different people per officer per window
	static const int MDT_PEOPLE_WINDOW_MS = 600000;
	protected static const int MDT_VEHICLES_COOLDOWN_MS = 2000;
	protected static const int MDT_QUERY_RPC_MAX = 64;

	protected RL_MdtRecordsMenu m_MdtRecordsMenu;            // client, owner only

	// Server, per officer. Plain members so they die with the character; the people list holds at most
	// MDT_PEOPLE_LIMIT entries (older ones are pruned before each check).
	protected int m_iMdtLookupTick;
	protected int m_iMdtVehiclesTick;
	protected string m_sMdtLookupCid;                         // person last looked up (Vehicles tab)
	protected ref array<string> m_aMdtPeople = {};            // CIDs looked up within the window
	protected ref array<int> m_aMdtPeopleTicks = {};
	protected ref array<int> m_aMdtLookupTicks = {};          // last MDT_LOOKUPS_PER_MINUTE lookup ticks (bounded)

	//------------------------------------------------------------------------------------------------
	// Lookup
	//------------------------------------------------------------------------------------------------
	void RequestMdtLookup(RL_MdtRecordsMenu menu, string query)
	{
		m_MdtRecordsMenu = menu;
		Rpc(RpcAsk_MdtLookup, query);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtLookup(string query)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtLookup", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this))
			return;
		if (query.Length() > MDT_QUERY_RPC_MAX)
			return;

		int now = System.GetTickCount();
		string problem = MdtLookupLimitProblem(now);
		if (!problem.IsEmpty())
		{
			ServerSendMdtRecord(RL_EMdtLookupResult.REFUSED, "", "", 0, problem);
			return;
		}

		int cid;
		string name;
		string key = RL_MdtRecordsService.QueryKey(query, cid, name);
		if (key.IsEmpty())
		{
			ServerSendMdtRecord(RL_EMdtLookupResult.REFUSED, "", "", 0, "Enter an exact CID or full name.");
			return;
		}

		problem = MdtPeopleProblem(RL_MdtRecordsService.GetInstance().ResolveKey(key), now);
		if (!problem.IsEmpty())
		{
			ServerSendMdtRecord(RL_EMdtLookupResult.REFUSED, "", "", 0, problem);
			return;
		}

		CountMdtLookup(now);
		RL_MdtRecordsService.GetInstance().Lookup(this, key, cid, name);
	}

	//! "" when this officer may start another lookup (person or VIN: one cooldown and one per-minute cap for both).
	protected string MdtLookupLimitProblem(int now)
	{
		int sinceLast = now - m_iMdtLookupTick;
		if (m_iMdtLookupTick != 0 && sinceLast >= 0 && sinceLast < MDT_LOOKUP_COOLDOWN_MS)
			return "Wait a few seconds between lookups.";

		if (m_aMdtLookupTicks.Count() >= MDT_LOOKUPS_PER_MINUTE)
		{
			int age = now - m_aMdtLookupTicks[0];
			if (age >= 0 && age < MDT_MINUTE_MS)
			{
				int seconds = (MDT_MINUTE_MS - age + 999) / 1000;
				return "Too many lookups. Try again in " + seconds + " s.";
			}
		}
		return "";
	}

	protected void CountMdtLookup(int now)
	{
		m_iMdtLookupTick = now;
		if (m_aMdtLookupTicks.Count() >= MDT_LOOKUPS_PER_MINUTE)
			m_aMdtLookupTicks.RemoveOrdered(0);
		m_aMdtLookupTicks.Insert(now);
	}

	//! "" when this officer may open the person (knownCid: "" when the query is not cached yet).
	protected string MdtPeopleProblem(string knownCid, int now)
	{
		for (int i = m_aMdtPeopleTicks.Count() - 1; i >= 0; i--)
		{
			int age = now - m_aMdtPeopleTicks[i];
			if (age < 0 || age >= MDT_PEOPLE_WINDOW_MS)
			{
				m_aMdtPeople.Remove(i);
				m_aMdtPeopleTicks.Remove(i);
			}
		}
		if (!knownCid.IsEmpty() && m_aMdtPeople.Find(knownCid) >= 0)
			return "";
		if (m_aMdtPeople.Count() < MDT_PEOPLE_LIMIT)
			return "";

		int oldest = m_aMdtPeopleTicks[0];
		foreach (int tick : m_aMdtPeopleTicks)
		{
			if (tick - oldest < 0)
				oldest = tick;
		}
		int minutes = (MDT_PEOPLE_WINDOW_MS - (now - oldest) + 59999) / 60000;
		return "You have looked up " + MDT_PEOPLE_LIMIT + " people in the last 10 minutes. Try again in " + minutes + " min.";
	}

	protected void RememberMdtPerson(string cid)
	{
		int now = System.GetTickCount();
		int index = m_aMdtPeople.Find(cid);
		if (index >= 0)
			return;	// counted once per window; reopening the same person is free
		if (m_aMdtPeople.Count() >= MDT_PEOPLE_LIMIT)
		{
			// A lookup that was already in flight when the limit filled: keep the list bounded.
			m_aMdtPeople.Remove(0);
			m_aMdtPeopleTicks.Remove(0);
		}
		m_aMdtPeople.Insert(cid);
		m_aMdtPeopleTicks.Insert(now);
	}

	//! Server: called by RL_MdtRecordsService (and for refusals by the RPC above).
	void ServerSendMdtRecord(RL_EMdtLookupResult result, string cid, string record, int asOf, string message = "")
	{
		if (!Replication.IsServer())
			return;
		if (result == RL_EMdtLookupResult.OK)
		{
			m_sMdtLookupCid = cid;
			RememberMdtPerson(cid);
		}
		else if (result == RL_EMdtLookupResult.REDACTED)
		{
			m_sMdtLookupCid = "";	// nothing about a restricted record, the Vehicles tab included
		}
		Rpc(RpcDo_MdtRecord, result, record, asOf, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MdtRecord(RL_EMdtLookupResult result, string record, int asOf, string message)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (IsDeleted() || !m_MdtRecordsMenu)
			return;
		m_MdtRecordsMenu.OnRecord(result, record, asOf, message);
	}

	//------------------------------------------------------------------------------------------------
	// Vehicle lookup by VIN (or plate, disabled): the vehicle and its registered owner
	//------------------------------------------------------------------------------------------------
	void RequestMdtVinLookup(RL_MdtRecordsMenu menu, string query)
	{
		m_MdtRecordsMenu = menu;
		Rpc(RpcAsk_MdtVinLookup, query);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtVinLookup(string query)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtVinLookup", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this))
			return;
		if (query.Length() > MDT_QUERY_RPC_MAX)
			return;

		int vin;
		string key = RL_MdtRecordsService.VinKey(query, vin);
		ServerMdtVehicleLookup(key, vin, "", "Enter the VIN as numbers only.");
	}

	// Plate lookup: DISABLED while license plates are broken. To turn it on, uncomment:
	//  - this block (RequestMdtPlateLookup + RpcAsk_MdtPlateLookup)
	//  - RL_MdtRecordsService.PlateKey and the PlateLookup branch in RL_MdtRecordsService.VehicleLookup
	//  - RL_MdtDbHelper.PlateLookup
	//  - the PLATE mode in RL_MdtRecordsMenu (MODE_PLATE parts) and the PlateModeButton in gen_mdt_records.py
	//    (then regenerate MdtRecords.layout)
	//  - backend police.rs mdt_plate_lookup and its line in main.rs, after adding the plates.plateText index
	/*
	void RequestMdtPlateLookup(RL_MdtRecordsMenu menu, string query)
	{
		m_MdtRecordsMenu = menu;
		Rpc(RpcAsk_MdtPlateLookup, query);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtPlateLookup(string query)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtPlateLookup", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this))
			return;
		if (query.Length() > MDT_QUERY_RPC_MAX)
			return;

		string plate;
		string key = RL_MdtRecordsService.PlateKey(query, plate);
		ServerMdtVehicleLookup(key, 0, plate, "Enter the plate as letters and numbers only.");
	}
	*/

	//! Server: the officer's limits (shared with person lookups), then RL_MdtRecordsService. key "" = badQuery refusal.
	protected void ServerMdtVehicleLookup(string key, int vin, string plate, string badQuery)
	{
		int now = System.GetTickCount();
		string problem = MdtLookupLimitProblem(now);
		if (!problem.IsEmpty())
		{
			ServerSendMdtVin(RL_EMdtLookupResult.REFUSED, "", "", 0, problem);
			return;
		}

		if (key.IsEmpty())
		{
			ServerSendMdtVin(RL_EMdtLookupResult.REFUSED, "", "", 0, badQuery);
			return;
		}

		// The owner counts toward the people limit; a vehicle not cached yet is let through unless the limit is already full.
		problem = MdtPeopleProblem(RL_MdtRecordsService.GetInstance().KnownVehicleOwner(key), now);
		if (!problem.IsEmpty())
		{
			ServerSendMdtVin(RL_EMdtLookupResult.REFUSED, "", "", 0, problem);
			return;
		}

		CountMdtLookup(now);
		RL_MdtRecordsService.GetInstance().VehicleLookup(this, key, vin, plate);
	}

	//! Server: called by RL_MdtRecordsService (and for refusals by ServerMdtVehicleLookup). ownerCid: "" when none.
	void ServerSendMdtVin(RL_EMdtLookupResult result, string ownerCid, string vehicle, int asOf, string message = "")
	{
		if (!Replication.IsServer())
			return;
		if (result == RL_EMdtLookupResult.OK && !ownerCid.IsEmpty())
			RememberMdtPerson(ownerCid);
		Rpc(RpcDo_MdtVin, result, vehicle, asOf, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MdtVin(RL_EMdtLookupResult result, string vehicle, int asOf, string message)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (IsDeleted() || !m_MdtRecordsMenu)
			return;
		m_MdtRecordsMenu.OnVin(result, vehicle, asOf, message);
	}

	//------------------------------------------------------------------------------------------------
	// Vehicles
	//------------------------------------------------------------------------------------------------
	void RequestMdtVehicles(RL_MdtRecordsMenu menu)
	{
		m_MdtRecordsMenu = menu;
		Rpc(RpcAsk_MdtVehicles);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MdtVehicles()
	{
		RL_Utils.LogRpcAsk("RpcAsk_MdtVehicles", this);
		if (!Replication.IsServer() || IsDeleted())
			return;
		if (!RL_MdtService.CanUseMdt(this) || m_sMdtLookupCid.IsEmpty())
			return;

		int now = System.GetTickCount();
		int sinceLast = now - m_iMdtVehiclesTick;
		if (m_iMdtVehiclesTick != 0 && sinceLast >= 0 && sinceLast < MDT_VEHICLES_COOLDOWN_MS)
			return;
		m_iMdtVehiclesTick = now;

		RL_MdtRecordsService.GetInstance().Vehicles(this, m_sMdtLookupCid);
	}

	//! Server: called by RL_MdtRecordsService.
	void ServerSendMdtVehicles(RL_EMdtLookupResult result, string cid, string vehicles, int asOf)
	{
		if (!Replication.IsServer())
			return;
		if (cid != m_sMdtLookupCid)
			return;	// the officer has since looked up someone else
		Rpc(RpcDo_MdtVehicles, result, vehicles, asOf);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MdtVehicles(RL_EMdtLookupResult result, string vehicles, int asOf)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		if (IsDeleted() || !m_MdtRecordsMenu)
			return;
		m_MdtRecordsMenu.OnVehicles(result, vehicles, asOf);
	}
}
