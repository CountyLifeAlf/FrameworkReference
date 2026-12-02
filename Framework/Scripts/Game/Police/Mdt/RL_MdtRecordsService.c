// LVSO MDT Records: person lookup by exact CID or exact name, with the person's vehicles on a second tab, and vehicle
// lookup by VIN (plate lookup is written but disabled while plates are broken): a vehicle and its registered owner.
// Server only, persistent. Owns the backend calls (/mdtlookup, /fetchgarage, /mdtvinlookup) and one shared cache, so
// any number of officers opening the same person or vehicle within CACHE_MS cost one backend call. REST results come
// back here with ID-only context; the officers are looked up again before anything is sent (RL_MdtRecordsCharacter
// checks the limits, shared by person and vehicle lookups).
//
// Bounds: m_mEntries holds at most MAX_ENTRIES people and drops a person CACHE_MS after last use (oldest first when
// full); its aliases go with it. m_mVehicles holds at most MAX_ENTRIES vehicle lookup keys the same way. m_mMisses
// holds at most MAX_MISSES keys for MISS_MS. m_mPending (person and vehicle keys) is removed on the backend reply, or
// after PENDING_STALE_MS (a REST timeout never calls back).
enum RL_EMdtLookupResult
{
	OK,
	NOT_FOUND,
	FAILED,
	REFUSED,
	REDACTED	// a restricted record: Internal Affairs notice, logged, command notified
}

class RL_MdtRecordEntry
{
	string m_sCid;
	string m_sRecord;          // backend JSON as officers get it, "" = not cached
	int m_iRecordTick;
	int m_iRecordAsOf;         // unix time it was read
	string m_sVehicles;        // compact vehicle list, "" = not cached
	int m_iVehiclesTick;
	int m_iVehiclesAsOf;
	bool m_bVehiclesLoading;
	int m_iVehiclesLoadTick;
	ref array<string> m_aVehiclesWaiting = {};   // officer character ids
	int m_iDirtyTick;          // last Forget: a charge, citation payment or warrant change for this person
	int m_iUsedTick;
	ref array<string> m_aAliases = {};           // query keys that resolve to this person (cid and name)

	bool IsBusy()
	{
		return m_bVehiclesLoading || !m_aVehiclesWaiting.IsEmpty();
	}
}

class RL_MdtPendingLookup
{
	int m_iStartTick;
	ref array<string> m_aWaiting = {};   // officer character ids
}

// One vehicle lookup ("vin:123" or "plate:ABC1234") as officers get it.
class RL_MdtVehicleEntry
{
	int m_iVin;                // the garage row the answer was for, 0 = not read yet
	string m_sOwnerCid;        // "" when the vehicle has no owner on record
	string m_sData;            // backend JSON as officers get it, "" = not cached
	int m_iTick;
	int m_iAsOf;               // unix time it was read
	int m_iDirtyTick;          // last ForgetVin: the vehicle was sold
	int m_iUsedTick;
}

// One vehicle as the Records app draws it; the client resolves the display name from the prefab.
// Members are read by name on the client (JsonSaveContext / JsonLoadContext), keep them in step.
class RL_MdtVehicle
{
	string p;   // prefab
	string l;   // registered plate, "" when none
	int s;      // garage state: 0 stored, 1 out, 98 impounded, 99 chopped
	int v;      // garage row id: the vehicle's VIN
}

class RL_MdtRecordsService
{
	static const int CACHE_MS = 600000;          // a person's record and vehicles are reused for 10 minutes
	static const int MISS_MS = 60000;            // a CID or name that matched nobody
	static const int PENDING_STALE_MS = 15000;   // a backend call that never answered
	static const int DIRTY_MS = 3000;            // a read started this soon after a change is sent but not kept
	static const int MAX_ENTRIES = 256;
	static const int MAX_MISSES = 256;
	static const int MAX_VEHICLES = 50;
	static const int QUERY_MAX = 50;             // characters.name is varchar(50)
	protected static const int SWEEP_MS = 5000;

	// Server-wide caps on real backend calls (lookups and vehicle lists together; cache hits and lookups that join one
	// already running are free). Sized for 40 officers online with about 5 using Records at once: one lookup each per
	// 5 s is about 1 call a second, so 2 a second leaves room for bursts. Over a cap the officer is told the system is busy.
	static const int MAX_IN_FLIGHT = 4;             // backend calls running at the same time
	static const int MAX_CALLS_PER_WINDOW = 20;     // backend calls started per window
	static const int CALL_WINDOW_MS = 10000;
	protected static const int STATS_LOG_MS = 600000;   // one stats line every 10 minutes while the app is used
	protected static const string DIGITS = "0123456789";

	// Restricted records. A lookup that resolves to one of these characters (by CID, or by whatever name they have) is
	// answered with the Internal Affairs notice instead of the record; nothing about them is sent or cached. The names
	// only skip the database; the CID check after the lookup catches renamed characters. The list is in
	// IsRestrictedCid / IsRestrictedName (switches, not static const arrays: module constants share one size-limited
	// initializer).

	protected static ref RL_MdtRecordsService s_Instance;

	protected ref map<string, ref RL_MdtRecordEntry> m_mEntries = new map<string, ref RL_MdtRecordEntry>();     // by CID
	protected ref map<string, string> m_mAliases = new map<string, string>();                                  // query key -> CID
	protected ref map<string, ref RL_MdtPendingLookup> m_mPending = new map<string, ref RL_MdtPendingLookup>(); // by query key
	protected ref map<string, int> m_mMisses = new map<string, int>();                                         // query key -> tick
	protected ref map<string, ref RL_MdtVehicleEntry> m_mVehicles = new map<string, ref RL_MdtVehicleEntry>(); // by vehicle key
	protected int m_iLastSweepTick;

	// Counters for logs and the test harness.
	protected int m_iLookups;
	protected int m_iLookupsCached;
	protected int m_iLookupsJoined;
	protected int m_iLookupsMissCached;
	protected int m_iBackendLookups;
	protected int m_iVehicleRequests;
	protected int m_iVehiclesCached;
	protected int m_iVehiclesJoined;
	protected int m_iBackendGarage;
	protected int m_iNotCachedDirty;
	protected int m_iLookupReplies;      // backend round trips, ms
	protected int m_iLookupMsTotal;
	protected int m_iLookupMsMax;
	protected int m_iGarageReplies;
	protected int m_iGarageMsTotal;
	protected int m_iGarageMsMax;
	protected int m_iLastStatsTick;
	protected int m_iLastStatsLookups;
	protected int m_iRestricted;           // restricted lookups answered with the Internal Affairs notice
	protected int m_iBusy;                 // requests refused by the server-wide caps
	protected int m_iInFlightMax;          // most backend calls seen running at once
	protected ref array<int> m_aCallTicks = {};   // start ticks of the last MAX_CALLS_PER_WINDOW backend calls (bounded)
	protected int m_iVinLookups;
	protected int m_iVinLookupsCached;
	protected int m_iVinLookupsJoined;
	protected int m_iVinMissCached;
	protected int m_iBackendVinLookups;
	protected int m_iVinReplies;           // backend round trips, ms
	protected int m_iVinMsTotal;
	protected int m_iVinMsMax;

	static RL_MdtRecordsService GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_MdtRecordsService();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	// Query
	//------------------------------------------------------------------------------------------------
	//! "cid:123" or "name:john smith" (the name column compares without case), "" when the query cannot match anyone.
	static string QueryKey(string query, out int cid, out string name)
	{
		cid = 0;
		name = "";
		string trimmed = query.Trim();
		if (trimmed.IsEmpty() || trimmed.Length() > QUERY_MAX)
			return "";

		if (IsDigits(trimmed))
		{
			if (trimmed.Length() > 9)
				return "";
			cid = trimmed.ToInt();
			if (cid <= 0)
				return "";
			return "cid:" + cid;
		}

		name = trimmed;
		string lower = trimmed;
		lower.ToLower();
		return "name:" + lower;
	}

	//! "vin:123", "" when the text is not a VIN. A leading "VIN" (as the Vehicles tab writes it) is allowed.
	static string VinKey(string query, out int vin)
	{
		vin = 0;
		string trimmed = query.Trim();
		string lower = trimmed;
		lower.ToLower();
		if (lower.StartsWith("vin"))
			trimmed = trimmed.Substring(3, trimmed.Length() - 3).Trim();
		if (trimmed.StartsWith("#") || trimmed.StartsWith(":"))
			trimmed = trimmed.Substring(1, trimmed.Length() - 1).Trim();
		if (trimmed.IsEmpty() || trimmed.Length() > 9 || !IsDigits(trimmed))
			return "";
		vin = trimmed.ToInt();
		if (vin <= 0)
			return "";
		return "vin:" + vin;
	}

	protected static bool IsDigits(string text)
	{
		for (int i = 0; i < text.Length(); i++)
		{
			if (!DIGITS.Contains(text.Get(i)))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server-wide caps
	//------------------------------------------------------------------------------------------------
	protected static string BusyMessage()
	{
		return "The records system is busy. Try again in a few seconds.";
	}

	//! Backend calls running now. A REST call that never answers (a timeout calls nothing back) stops counting once
	//! it is PENDING_STALE_MS old, so a lost reply cannot hold a slot for good.
	int InFlight(int now)
	{
		int running = 0;
		foreach (string pendingKey, RL_MdtPendingLookup pending : m_mPending)
		{
			if (Elapsed(pending.m_iStartTick, now) < PENDING_STALE_MS)
				running++;
		}
		foreach (string entryCid, RL_MdtRecordEntry entry : m_mEntries)
		{
			if (entry.m_bVehiclesLoading && Elapsed(entry.m_iVehiclesLoadTick, now) < PENDING_STALE_MS)
				running++;
		}
		return running;
	}

	//! True (and the call is counted) when a new backend call fits under both caps.
	protected bool TakeBackendSlot(int now)
	{
		if (CapsDisabled())
			return true;
		int running = InFlight(now);
		if (running >= MAX_IN_FLIGHT)
			return false;
		if (m_aCallTicks.Count() >= MAX_CALLS_PER_WINDOW && Elapsed(m_aCallTicks[0], now) < CALL_WINDOW_MS)
			return false;
		if (m_aCallTicks.Count() >= MAX_CALLS_PER_WINDOW)
			m_aCallTicks.RemoveOrdered(0);
		m_aCallTicks.Insert(now);
		m_iInFlightMax = Math.Max(m_iInFlightMax, running + 1);
		return true;
	}

	//! Test hook (the harness turns the caps off for its one-at-a-time timing); always false in the game.
	protected bool CapsDisabled()
	{
		return false;
	}

	//! True for a restricted CID, or a restricted name typed exactly (any case).
	static bool IsRestricted(int cid, string name)
	{
		if (cid > 0)
			return IsRestrictedCid(cid);
		string lower = name.Trim();
		lower.ToLower();
		return IsRestrictedName(lower);
	}

	static bool IsRestrictedCid(int cid)
	{
		switch (cid)
		{
			case 2:       // Blake McRaven
			case 41296:   // Bill Blackwater
			case 44705:   // Hugh Halligan
			case 6388:    // Tommy Salami
			case 51621:   // Chuck Bidness
				return true;
		}
		return false;
	}

	//! lowerName: trimmed and lower case.
	protected static bool IsRestrictedName(string lowerName)
	{
		switch (lowerName)
		{
			case "blake mcraven":
			case "bill blackwater":
			case "hugh halligan":
			case "tommy salami":
			case "chuck bidness":
				return true;
		}
		return false;
	}

	//! CID this query key is known to resolve to, "" when not cached.
	string ResolveKey(string key)
	{
		string cid;
		m_mAliases.Find(key, cid);
		return cid;
	}

	//------------------------------------------------------------------------------------------------
	// Record
	//------------------------------------------------------------------------------------------------
	//! The RPC has already checked that the officer is police and within their limits.
	void Lookup(notnull SCR_ChimeraCharacter officer, string key, int cid, string name)
	{
		int now = System.GetTickCount();
		Sweep(now);
		m_iLookups++;

		if (IsRestricted(cid, name))
		{
			m_iRestricted++;
			officer.ServerSendMdtRecord(RL_EMdtLookupResult.REDACTED, "", "", 0);
			return;
		}

		RL_MdtRecordEntry entry = FindByKey(key);
		if (entry && !entry.m_sRecord.IsEmpty() && IsFresh(entry.m_iRecordTick, now))
		{
			m_iLookupsCached++;
			entry.m_iUsedTick = now;
			officer.ServerSendMdtRecord(RL_EMdtLookupResult.OK, entry.m_sCid, entry.m_sRecord, entry.m_iRecordAsOf);
			return;
		}

		int missTick;
		if (m_mMisses.Find(key, missTick) && Elapsed(missTick, now) < MISS_MS)
		{
			m_iLookupsMissCached++;
			officer.ServerSendMdtRecord(RL_EMdtLookupResult.NOT_FOUND, "", "", 0);
			return;
		}

		string officerId = officer.GetCharacterId();
		RL_MdtPendingLookup pending = m_mPending.Get(key);
		if (pending && Elapsed(pending.m_iStartTick, now) < PENDING_STALE_MS)
		{
			m_iLookupsJoined++;
			if (pending.m_aWaiting.Find(officerId) < 0)
				pending.m_aWaiting.Insert(officerId);
			return;
		}

		if (!TakeBackendSlot(now))
		{
			m_iBusy++;
			officer.ServerSendMdtRecord(RL_EMdtLookupResult.REFUSED, "", "", 0, BusyMessage());
			return;
		}

		pending = new RL_MdtPendingLookup();
		pending.m_iStartTick = now;
		pending.m_aWaiting.Insert(officerId);
		m_mPending.Set(key, pending);

		// A person seen before is read by CID (primary key) even when the officer typed the name.
		int fetchCid = cid;
		if (entry)
			fetchCid = entry.m_sCid.ToInt();
		m_iBackendLookups++;
		RL_MdtDbHelper.GetInstance().Lookup(fetchCid, name, this, "OnLookup", new Tuple1<string>(key));
	}

	void OnLookup(bool success, string data, Managed context)
	{
		Tuple1<string> typedContext = Tuple1<string>.Cast(context);
		if (!typedContext)
			return;
		string key = typedContext.param1;
		RL_MdtPendingLookup pending = m_mPending.Get(key);
		m_mPending.Remove(key);
		if (!pending)
			return;	// went stale and its officers were told; they can search again

		int now = System.GetTickCount();
		int roundTrip = Elapsed(pending.m_iStartTick, now);
		m_iLookupReplies++;
		m_iLookupMsTotal += roundTrip;
		m_iLookupMsMax = Math.Max(m_iLookupMsMax, roundTrip);

		bool found;
		int cid;
		JsonLoadContext load = new JsonLoadContext();
		if (success && (!load.LoadFromString(data) || !load.ReadValue("found", found)))
			success = false;
		if (success && found && (!load.ReadValue("cid", cid) || cid <= 0))
			success = false;

		if (!success)
		{
			Print("[RL_MdtRecords] lookup failed key=" + key);
			SendRecord(pending.m_aWaiting, RL_EMdtLookupResult.FAILED, "", "", 0);
			return;
		}

		if (!found)
		{
			if (m_mMisses.Count() >= MAX_MISSES)
				m_mMisses.Clear();
			m_mMisses.Set(key, now);
			SendRecord(pending.m_aWaiting, RL_EMdtLookupResult.NOT_FOUND, "", "", 0);
			return;
		}

		// Typed some other name or CID that resolves to a restricted character: same notice, nothing kept.
		if (IsRestrictedCid(cid))
		{
			m_iRestricted += pending.m_aWaiting.Count();
			SendRecord(pending.m_aWaiting, RL_EMdtLookupResult.REDACTED, "", "", 0);
			return;
		}

		string cidText = cid.ToString();
		RL_MdtRecordEntry entry = GetOrCreate(cidText, now);
		AddAlias(entry, key);
		AddAlias(entry, "cid:" + cidText);

		int asOf = System.GetUnixTime();
		// A charge, payment or warrant change made while this was being read may be missing from it: send it, don't keep it.
		if (entry.m_iDirtyTick == 0 || pending.m_iStartTick - entry.m_iDirtyTick > DIRTY_MS)
		{
			entry.m_sRecord = data;
			entry.m_iRecordTick = now;
			entry.m_iRecordAsOf = asOf;
		}
		else
		{
			m_iNotCachedDirty++;
		}
		SendRecord(pending.m_aWaiting, RL_EMdtLookupResult.OK, cidText, data, asOf);
	}

	protected void SendRecord(array<string> officerIds, RL_EMdtLookupResult result, string cid, string record, int asOf)
	{
		foreach (string officerId : officerIds)
		{
			SCR_ChimeraCharacter officer = RL_Utils.FindCharacterById(officerId);
			if (!officer || officer.IsDeleted() || !RL_MdtService.CanUseMdt(officer))
				continue;
			officer.ServerSendMdtRecord(result, cid, record, asOf);
		}
	}

	//! Server: a charge, citation payment or warrant change for this person. Their next lookup reads the database.
	static void Forget(string cid)
	{
		if (cid.IsEmpty() || !Replication.IsServer())
			return;
		RL_MdtRecordsService service = GetInstance();
		int now = System.GetTickCount();
		RL_MdtRecordEntry entry = service.GetOrCreate(cid, now);
		entry.m_sRecord = "";
		entry.m_iRecordTick = 0;
		entry.m_iDirtyTick = now;
	}

	//------------------------------------------------------------------------------------------------
	// Vehicles by VIN (the garage row id) or plate: the vehicle and its registered owner. One cache keyed by the query
	// key ("vin:123", "plate:ABC1234"); both backend routes answer with the same JSON, which carries the VIN.
	//------------------------------------------------------------------------------------------------
	// Plate lookup: DISABLED while license plates are broken (RL_MdtRecordsCharacter.RpcAsk_MdtPlateLookup lists every
	// part to uncomment). "plate:ABC1234" (upper case, spaces and dashes dropped), "" when the text cannot be a plate:
	// 1 to PLATE_MAX letters and digits (plates.plateText is varchar(7)).
	/*
	static const int PLATE_MAX = 7;

	static string PlateKey(string query, out string plate)
	{
		plate = "";
		string text = query.Trim();
		text.ToUpper();
		text.Replace(" ", "");
		text.Replace("-", "");
		if (text.IsEmpty() || text.Length() > PLATE_MAX)
			return "";
		string allowed = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
		for (int i = 0; i < text.Length(); i++)
		{
			if (!allowed.Contains(text.Get(i)))
				return "";
		}
		plate = text;
		return "plate:" + text;
	}
	*/

	//! key "vin:..." or "plate:..." (person lookups use "cid:" and "name:").
	protected static bool IsVehicleKey(string key)
	{
		return key.StartsWith("vin:") || key.StartsWith("plate:");
	}

	//! The RPC has already checked that the officer is police and within their limits (shared with person lookups).
	//! VinKey gives key + vin; PlateKey (disabled) gives key + plate with vin 0.
	void VehicleLookup(notnull SCR_ChimeraCharacter officer, string key, int vin, string plate)
	{
		int now = System.GetTickCount();
		Sweep(now);
		m_iVinLookups++;

		RL_MdtVehicleEntry entry = m_mVehicles.Get(key);
		if (entry && !entry.m_sData.IsEmpty() && IsFresh(entry.m_iTick, now))
		{
			m_iVinLookupsCached++;
			entry.m_iUsedTick = now;
			officer.ServerSendMdtVin(RL_EMdtLookupResult.OK, entry.m_sOwnerCid, entry.m_sData, entry.m_iAsOf);
			return;
		}

		int missTick;
		if (m_mMisses.Find(key, missTick) && Elapsed(missTick, now) < MISS_MS)
		{
			m_iVinMissCached++;
			officer.ServerSendMdtVin(RL_EMdtLookupResult.NOT_FOUND, "", "", 0);
			return;
		}

		string officerId = officer.GetCharacterId();
		RL_MdtPendingLookup pending = m_mPending.Get(key);
		if (pending && Elapsed(pending.m_iStartTick, now) < PENDING_STALE_MS)
		{
			m_iVinLookupsJoined++;
			if (pending.m_aWaiting.Find(officerId) < 0)
				pending.m_aWaiting.Insert(officerId);
			return;
		}

		if (!TakeBackendSlot(now))
		{
			m_iBusy++;
			officer.ServerSendMdtVin(RL_EMdtLookupResult.REFUSED, "", "", 0, BusyMessage());
			return;
		}

		pending = new RL_MdtPendingLookup();
		pending.m_iStartTick = now;
		pending.m_aWaiting.Insert(officerId);
		m_mPending.Set(key, pending);

		m_iBackendVinLookups++;
		if (vin > 0)
			RL_MdtDbHelper.GetInstance().VinLookup(vin, this, "OnVehicleLookup", new Tuple2<string, int>(key, vin));
		// Plate lookup: disabled while license plates are broken.
		// else
		// 	RL_MdtDbHelper.GetInstance().PlateLookup(plate, this, "OnVehicleLookup", new Tuple2<string, int>(key, 0));
	}

	//! context: the query key and the VIN asked for (0 for a plate: any VIN).
	void OnVehicleLookup(bool success, string data, Managed context)
	{
		Tuple2<string, int> typedContext = Tuple2<string, int>.Cast(context);
		if (!typedContext)
			return;
		string key = typedContext.param1;
		RL_MdtPendingLookup pending = m_mPending.Get(key);
		m_mPending.Remove(key);
		if (!pending)
			return;	// went stale and its officers were told; they can search again

		int now = System.GetTickCount();
		int roundTrip = Elapsed(pending.m_iStartTick, now);
		m_iVinReplies++;
		m_iVinMsTotal += roundTrip;
		m_iVinMsMax = Math.Max(m_iVinMsMax, roundTrip);

		bool found;
		int vin;
		int cid;
		int askedVin = typedContext.param2;
		JsonLoadContext load = new JsonLoadContext();
		if (success && (!load.LoadFromString(data) || !load.ReadValue("found", found)))
			success = false;
		if (success && found && (!load.ReadValue("vin", vin) || vin <= 0 || (askedVin > 0 && vin != askedVin) || !load.ReadValue("cid", cid)))
			success = false;

		if (!success)
		{
			Print("[RL_MdtRecords] vehicle lookup failed key=" + key);
			SendVin(pending.m_aWaiting, RL_EMdtLookupResult.FAILED, "", "", 0);
			return;
		}

		if (!found)
		{
			if (m_mMisses.Count() >= MAX_MISSES)
				m_mMisses.Clear();
			m_mMisses.Set(key, now);
			SendVin(pending.m_aWaiting, RL_EMdtLookupResult.NOT_FOUND, "", "", 0);
			return;
		}

		// Owned by a restricted character: the Internal Affairs notice, nothing kept.
		if (IsRestrictedCid(cid))
		{
			m_iRestricted += pending.m_aWaiting.Count();
			SendVin(pending.m_aWaiting, RL_EMdtLookupResult.REDACTED, "", "", 0);
			return;
		}

		string ownerCid;
		if (cid > 0)
			ownerCid = cid.ToString();
		RL_MdtVehicleEntry entry = GetOrCreateVehicle(key, now);
		int asOf = System.GetUnixTime();
		// Sold while this was being read: send it, don't keep it.
		if (entry.m_iDirtyTick == 0 || pending.m_iStartTick - entry.m_iDirtyTick > DIRTY_MS)
		{
			entry.m_iVin = vin;
			entry.m_sOwnerCid = ownerCid;
			entry.m_sData = data;
			entry.m_iTick = now;
			entry.m_iAsOf = asOf;
		}
		else
		{
			m_iNotCachedDirty++;
		}
		entry.m_iUsedTick = now;
		SendVin(pending.m_aWaiting, RL_EMdtLookupResult.OK, ownerCid, data, asOf);
	}

	protected void SendVin(array<string> officerIds, RL_EMdtLookupResult result, string ownerCid, string vehicle, int asOf)
	{
		foreach (string officerId : officerIds)
		{
			SCR_ChimeraCharacter officer = RL_Utils.FindCharacterById(officerId);
			if (!officer || officer.IsDeleted() || !RL_MdtService.CanUseMdt(officer))
				continue;
			officer.ServerSendMdtVin(result, ownerCid, vehicle, asOf);
		}
	}

	//! Owner CID of a cached vehicle lookup key, "" when it is not cached (or has no owner).
	string KnownVehicleOwner(string key)
	{
		RL_MdtVehicleEntry entry = m_mVehicles.Get(key);
		if (!entry || entry.m_sData.IsEmpty())
			return "";
		return entry.m_sOwnerCid;
	}

	//! Server: the vehicle was sold (the sale moves it to a new garage row). Its VIN, and any plate that answered with
	//! it, read the database next time.
	static void ForgetVin(int vin)
	{
		if (vin <= 0 || !Replication.IsServer())
			return;
		RL_MdtRecordsService service = GetInstance();
		int now = System.GetTickCount();
		RL_MdtVehicleEntry vinEntry = service.GetOrCreateVehicle("vin:" + vin, now);
		vinEntry.m_iVin = vin;
		foreach (string key, RL_MdtVehicleEntry entry : service.m_mVehicles)
		{
			if (entry.m_iVin != vin)
				continue;
			entry.m_sData = "";
			entry.m_sOwnerCid = "";
			entry.m_iTick = 0;
			entry.m_iDirtyTick = now;
		}
		service.m_mMisses.Remove("vin:" + vin);
	}

	protected RL_MdtVehicleEntry GetOrCreateVehicle(string key, int now)
	{
		RL_MdtVehicleEntry entry = m_mVehicles.Get(key);
		if (entry)
			return entry;

		if (m_mVehicles.Count() >= MAX_ENTRIES)
			EvictOldestVehicle();
		entry = new RL_MdtVehicleEntry();
		entry.m_iUsedTick = now;
		m_mVehicles.Set(key, entry);
		return entry;
	}

	protected void EvictOldestVehicle()
	{
		string oldest;
		int oldestTick;
		bool any;
		foreach (string key, RL_MdtVehicleEntry entry : m_mVehicles)
		{
			if (!any || entry.m_iUsedTick - oldestTick < 0)
			{
				oldest = key;
				oldestTick = entry.m_iUsedTick;
				any = true;
			}
		}
		if (any)
			m_mVehicles.Remove(oldest);
	}

	//------------------------------------------------------------------------------------------------
	// Vehicles (the garage's own /fetchgarage, trimmed to what the Records app draws)
	//------------------------------------------------------------------------------------------------
	void Vehicles(notnull SCR_ChimeraCharacter officer, string cid)
	{
		int now = System.GetTickCount();
		Sweep(now);
		m_iVehicleRequests++;

		RL_MdtRecordEntry entry = GetOrCreate(cid, now);
		entry.m_iUsedTick = now;
		if (!entry.m_sVehicles.IsEmpty() && IsFresh(entry.m_iVehiclesTick, now))
		{
			m_iVehiclesCached++;
			officer.ServerSendMdtVehicles(RL_EMdtLookupResult.OK, cid, entry.m_sVehicles, entry.m_iVehiclesAsOf);
			return;
		}

		bool joining = entry.m_bVehiclesLoading && Elapsed(entry.m_iVehiclesLoadTick, now) < PENDING_STALE_MS;
		if (!joining && !TakeBackendSlot(now))
		{
			m_iBusy++;
			officer.ServerSendMdtVehicles(RL_EMdtLookupResult.REFUSED, cid, "", 0);
			return;
		}

		string officerId = officer.GetCharacterId();
		if (entry.m_aVehiclesWaiting.Find(officerId) < 0)
			entry.m_aVehiclesWaiting.Insert(officerId);
		if (joining)
		{
			m_iVehiclesJoined++;
			return;
		}

		entry.m_bVehiclesLoading = true;
		entry.m_iVehiclesLoadTick = now;
		m_iBackendGarage++;
		RL_GarageDbHelper.GetInstance().LoadGarage(this, "OnGarage", cid, new Tuple1<string>(cid));
	}

	void OnGarage(bool success, string data, Managed context)
	{
		Tuple1<string> typedContext = Tuple1<string>.Cast(context);
		if (!typedContext)
			return;
		RL_MdtRecordEntry entry = m_mEntries.Get(typedContext.param1);
		if (!entry)
			return;

		entry.m_bVehiclesLoading = false;
		int roundTrip = Elapsed(entry.m_iVehiclesLoadTick, System.GetTickCount());
		m_iGarageReplies++;
		m_iGarageMsTotal += roundTrip;
		m_iGarageMsMax = Math.Max(m_iGarageMsMax, roundTrip);
		string compact;
		if (success)
			success = CompactVehicles(data, compact);

		int asOf = System.GetUnixTime();
		RL_EMdtLookupResult result = RL_EMdtLookupResult.FAILED;
		if (success)
		{
			result = RL_EMdtLookupResult.OK;
			entry.m_sVehicles = compact;
			entry.m_iVehiclesTick = System.GetTickCount();
			entry.m_iVehiclesAsOf = asOf;
		}
		else
		{
			Print("[RL_MdtRecords] garage failed cid=" + entry.m_sCid);
		}

		array<string> waiting = {};
		waiting.InsertAll(entry.m_aVehiclesWaiting);
		entry.m_aVehiclesWaiting.Clear();
		foreach (string officerId : waiting)
		{
			SCR_ChimeraCharacter officer = RL_Utils.FindCharacterById(officerId);
			if (!officer || officer.IsDeleted() || !RL_MdtService.CanUseMdt(officer))
				continue;
			officer.ServerSendMdtVehicles(result, entry.m_sCid, compact, asOf);
		}
	}

	//! {"total": N, "vehicles": [{p, l, s, v}, ...]} with at most MAX_VEHICLES rows, in the garage's own order.
	protected static bool CompactVehicles(string data, out string compact)
	{
		RL_GarageArray garage = new RL_GarageArray();
		garage.ExpandFromRAW(data);
		int total;
		array<ref RL_MdtVehicle> vehicles = {};
		if (garage.data)
		{
			total = garage.data.Count();
			foreach (RL_GarageItem item : garage.data)
			{
				if (!item)
					continue;
				if (vehicles.Count() >= MAX_VEHICLES)
					break;
				RL_MdtVehicle vehicle = new RL_MdtVehicle();
				vehicle.p = item.GetPrefab();
				vehicle.l = item.GetLicensePlate();
				vehicle.s = item.GetStatus();
				vehicle.v = item.GetVehicleId();
				vehicles.Insert(vehicle);
			}
		}
		else if (!data.Contains("\"data\""))
		{
			return false;
		}

		JsonSaveContext save = new JsonSaveContext();
		save.WriteValue("total", total);
		save.WriteValue("vehicles", vehicles);
		compact = save.SaveToString();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Cache
	//------------------------------------------------------------------------------------------------
	protected static int Elapsed(int tick, int now)
	{
		int elapsed = now - tick;
		if (elapsed < 0)
			return int.MAX;
		return elapsed;
	}

	protected static bool IsFresh(int tick, int now)
	{
		return tick != 0 && Elapsed(tick, now) < CACHE_MS;
	}

	protected RL_MdtRecordEntry FindByKey(string key)
	{
		string cid;
		if (!m_mAliases.Find(key, cid))
			return null;
		return m_mEntries.Get(cid);
	}

	protected RL_MdtRecordEntry GetOrCreate(string cid, int now)
	{
		RL_MdtRecordEntry entry = m_mEntries.Get(cid);
		if (entry)
			return entry;

		if (m_mEntries.Count() >= MAX_ENTRIES)
			EvictOldest();
		entry = new RL_MdtRecordEntry();
		entry.m_sCid = cid;
		entry.m_iUsedTick = now;
		m_mEntries.Set(cid, entry);
		return entry;
	}

	protected void AddAlias(RL_MdtRecordEntry entry, string key)
	{
		string previous;
		if (m_mAliases.Find(key, previous) && previous != entry.m_sCid)
		{
			RL_MdtRecordEntry other = m_mEntries.Get(previous);
			if (other)
				other.m_aAliases.RemoveItem(key);
		}
		m_mAliases.Set(key, entry.m_sCid);
		if (entry.m_aAliases.Find(key) < 0)
			entry.m_aAliases.Insert(key);
	}

	protected void RemoveEntry(string cid)
	{
		RL_MdtRecordEntry entry = m_mEntries.Get(cid);
		if (!entry)
			return;
		foreach (string key : entry.m_aAliases)
		{
			string owner;
			if (m_mAliases.Find(key, owner) && owner == cid)
				m_mAliases.Remove(key);
		}
		m_mEntries.Remove(cid);
	}

	protected void EvictOldest()
	{
		string oldest;
		int oldestTick;
		bool any;
		foreach (string cid, RL_MdtRecordEntry entry : m_mEntries)
		{
			if (entry.IsBusy())
				continue;
			if (!any || entry.m_iUsedTick - oldestTick < 0)
			{
				oldest = cid;
				oldestTick = entry.m_iUsedTick;
				any = true;
			}
		}
		if (any)
			RemoveEntry(oldest);
	}

	//! At most once per SWEEP_MS, on the next request: drop expired people, misses and unanswered lookups.
	protected void Sweep(int now)
	{
		if (m_iLastSweepTick != 0 && Elapsed(m_iLastSweepTick, now) < SWEEP_MS)
			return;
		m_iLastSweepTick = now;

		if (m_iLastStatsTick == 0)
			m_iLastStatsTick = now;
		int allLookups = m_iLookups + m_iVinLookups;
		if (Elapsed(m_iLastStatsTick, now) >= STATS_LOG_MS && allLookups != m_iLastStatsLookups)
		{
			m_iLastStatsTick = now;
			m_iLastStatsLookups = allLookups;
			Print("[RL_MdtRecords] " + StatsLine());
		}

		array<string> expired = {};
		foreach (string entryCid, RL_MdtRecordEntry entry : m_mEntries)
		{
			if (!entry.IsBusy() && Elapsed(entry.m_iUsedTick, now) >= CACHE_MS && Elapsed(entry.m_iDirtyTick, now) >= DIRTY_MS)
				expired.Insert(entryCid);
		}
		foreach (string expiredCid : expired)
		{
			RemoveEntry(expiredCid);
		}

		expired.Clear();
		foreach (string vehicleKey, RL_MdtVehicleEntry vehicleEntry : m_mVehicles)
		{
			if (Elapsed(vehicleEntry.m_iUsedTick, now) >= CACHE_MS && Elapsed(vehicleEntry.m_iDirtyTick, now) >= DIRTY_MS)
				expired.Insert(vehicleKey);
		}
		foreach (string expiredVehicle : expired)
		{
			m_mVehicles.Remove(expiredVehicle);
		}

		expired.Clear();
		foreach (string missKey, int missTick : m_mMisses)
		{
			if (Elapsed(missTick, now) >= MISS_MS)
				expired.Insert(missKey);
		}
		foreach (string expiredMiss : expired)
		{
			m_mMisses.Remove(expiredMiss);
		}

		expired.Clear();
		foreach (string pendingKey, RL_MdtPendingLookup pending : m_mPending)
		{
			if (Elapsed(pending.m_iStartTick, now) >= PENDING_STALE_MS)
				expired.Insert(pendingKey);
		}
		foreach (string staleKey : expired)
		{
			RL_MdtPendingLookup stale = m_mPending.Get(staleKey);
			m_mPending.Remove(staleKey);
			Print("[RL_MdtRecords] lookup timed out key=" + staleKey);
			if (!stale)
				continue;
			if (IsVehicleKey(staleKey))
				SendVin(stale.m_aWaiting, RL_EMdtLookupResult.FAILED, "", "", 0);
			else
				SendRecord(stale.m_aWaiting, RL_EMdtLookupResult.FAILED, "", "", 0);
		}
	}

	//! One line for logs and the test harness.
	string StatsLine()
	{
		string line = "lookups=" + m_iLookups.ToString() + " cached=" + m_iLookupsCached.ToString();
		line += " joined=" + m_iLookupsJoined.ToString() + " missCached=" + m_iLookupsMissCached.ToString();
		line += " backendLookups=" + m_iBackendLookups.ToString() + " vehicleRequests=" + m_iVehicleRequests.ToString();
		line += " vehiclesCached=" + m_iVehiclesCached.ToString() + " vehiclesJoined=" + m_iVehiclesJoined.ToString();
		line += " backendGarage=" + m_iBackendGarage.ToString() + " notCachedDirty=" + m_iNotCachedDirty.ToString();
		line += " entries=" + m_mEntries.Count().ToString() + " aliases=" + m_mAliases.Count().ToString();
		line += " misses=" + m_mMisses.Count().ToString() + " pending=" + m_mPending.Count().ToString();
		line += " vinLookups=" + m_iVinLookups.ToString() + " vinCached=" + m_iVinLookupsCached.ToString();
		line += " vinJoined=" + m_iVinLookupsJoined.ToString() + " vinMissCached=" + m_iVinMissCached.ToString();
		line += " backendVin=" + m_iBackendVinLookups.ToString() + " vehicleKeys=" + m_mVehicles.Count().ToString();
		line += " restricted=" + m_iRestricted.ToString() + " busy=" + m_iBusy.ToString() + " inFlightMax=" + m_iInFlightMax.ToString();
		if (m_iLookupReplies > 0)
			line += " lookupMsAvg=" + (m_iLookupMsTotal / m_iLookupReplies).ToString() + " lookupMsMax=" + m_iLookupMsMax.ToString();
		if (m_iGarageReplies > 0)
			line += " garageMsAvg=" + (m_iGarageMsTotal / m_iGarageReplies).ToString() + " garageMsMax=" + m_iGarageMsMax.ToString();
		if (m_iVinReplies > 0)
			line += " vinMsAvg=" + (m_iVinMsTotal / m_iVinReplies).ToString() + " vinMsMax=" + m_iVinMsMax.ToString();
		return line;
	}

	int GetBackendLookups() { return m_iBackendLookups; }
	int GetBackendGarage() { return m_iBackendGarage; }
	int GetEntryCount() { return m_mEntries.Count(); }
}
