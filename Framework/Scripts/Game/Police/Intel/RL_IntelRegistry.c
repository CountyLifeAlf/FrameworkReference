//! Plea deal intelligence (Blake, 2026-11-09). An on-duty CID, Marshals (USMS) or Command officer offers a restrained
//! suspect a plea deal (RL_OfferPleaDealAction). A suspect who accepts pleads guilty and names one hidden illegal place
//! (RL_PleaDealMenu); that place then shows on every officer's map (RL_MapUtils.ShouldMarkerBeVisible) and in the MDT
//! Intelligence app (RL_MdtIntelMenu) with when, by which officer and from which suspect.
//! Kept in server memory until restart. The suspect's pick is trusted: the deal changes no sentence here, that happens
//! later in processing.
class RL_IntelRules
{
	//! How long the suspect has to answer
	static const int OFFER_SECONDS = 120;
	//! Officer to suspect, metres
	static const float OFFER_RANGE = 6;
	static const int OFFER_COOLDOWN_MS = 5000;
	static const int SYNC_COOLDOWN_MS = 3000;
	//! Accepted deals per officer per restart (Blake); a suspect gets one per restart
	static const int MAX_DEALS_PER_OFFICER = 5;
	//! Rows in PleaDeal.layout / MdtIntel.layout (Tools/UILayouts/gen_plea_intel.py)
	static const int MAX_PLACE_ROWS = 16;
	static const int MAX_INTEL_ROWS = 16;
	//! Markers of one category this close are one place (same as the map legend)
	static const float PLACE_RADIUS = 100;

	//------------------------------------------------------------------------------------------------
	//! On-duty CID (3), US Marshals (5) or Command (9)
	static bool CanUseIntel(SCR_ChimeraCharacter character)
	{
		if (!character || !character.IsPolice())
			return false;
		int dept = character.GetPoliceDept();
		return dept == EPoliceDept.CID || dept == EPoliceDept.USMS || dept == EPoliceDept.COMMAND;
	}
}

//! One revealed place
class RL_IntelEntry
{
	string m_sKey;			//!< "x:z" of the place, whole metres
	string m_sName;
	string m_sCategoryId;	//!< RL_MapLegendCategory.m_sId
	string m_sTime;			//!< "11-09 02:44 UTC", formatted on the server
	int m_iUnixTime;
	string m_sOfficer;
	string m_sSuspect;
	vector m_vPos;
	// Server only, for the per-suspect and per-officer limits; never sent to clients
	string m_sOfficerCid;
	string m_sSuspectCid;
}

class RL_IntelRegistry
{
	//! Server: revealed this session. Bounded: one entry per hidden illegal place of the world.
	protected static ref array<ref RL_IntelEntry> s_aServer = {};
	//! Client: the list the server last sent this player
	protected static ref array<ref RL_IntelEntry> s_aClient = {};
	protected static string s_sClientSignature;
	protected static ref ScriptInvokerVoid s_OnClientChanged;

	//------------------------------------------------------------------------------------------------
	// Places
	//------------------------------------------------------------------------------------------------
	//! Hidden illegal places of this world: one marker per place, in the legend's Illegal group, of a type police
	//! can't see (Illegal, CivOnly). Labelled markers win over unlabelled ones at the same place.
	static void GetHiddenIllegalPlaces(notnull array<RL_MapMarker> places)
	{
		places.Clear();
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		int illegalGroup = catalog.FindGroup("illegal");
		array<int> categories = {};

		foreach (RL_MapMarker marker : RL_MapUIComponent.GetRegisteredMarkers())
		{
			if (!marker)
				continue;
			RL_MARKER_TYPE type = marker.GetMarkerType();
			if (type != RL_MARKER_TYPE.Illegal && type != RL_MARKER_TYPE.CivOnly)
				continue;
			int category = catalog.CategoryOf(marker);
			if (category < 0 || catalog.GetCategory(category).m_iGroup != illegalGroup)
				continue;

			vector pos = marker.GetOwnerOrigin();
			int match = -1;
			for (int i = 0; i < places.Count(); i++)
			{
				if (categories[i] == category && vector.DistanceXZ(pos, places[i].GetOwnerOrigin()) < RL_IntelRules.PLACE_RADIUS)
				{
					match = i;
					break;
				}
			}
			if (match < 0)
			{
				places.Insert(marker);
				categories.Insert(category);
			}
			else if (places[match].GetText().IsEmpty() && !marker.GetText().IsEmpty())
			{
				places[match] = marker;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	static string PlaceKey(vector pos)
	{
		return Math.Round(pos[0]).ToString() + ":" + Math.Round(pos[2]).ToString();
	}

	//------------------------------------------------------------------------------------------------
	static string PlaceName(RL_MapMarker marker)
	{
		string name = marker.GetText();
		if (!name.IsEmpty())
			return name;
		RL_MapLegendCategory category = RL_MapLegendCatalog.Get().GetCategory(RL_MapLegendCatalog.Get().CategoryOf(marker));
		if (category)
			return category.m_sLabel;
		return "Unknown place";
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static bool IsRevealed(string key)
	{
		foreach (RL_IntelEntry entry : s_aServer)
		{
			if (entry.m_sKey == key)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one accepted deal per suspect per restart
	static bool SuspectHasDeal(string suspectCid)
	{
		foreach (RL_IntelEntry entry : s_aServer)
		{
			if (entry.m_sSuspectCid == suspectCid)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: accepted deals this officer got this restart
	static int OfficerDealCount(string officerCid)
	{
		int count;
		foreach (RL_IntelEntry entry : s_aServer)
		{
			if (entry.m_sOfficerCid == officerCid)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! False on maps with no hidden illegal places placed (Florida today)
	static bool HasHiddenPlaces()
	{
		array<RL_MapMarker> places = {};
		GetHiddenIllegalPlaces(places);
		return !places.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: places a suspect can still give up, nearest-name order is not needed, so world order
	static void GetRevealable(notnull array<string> keys, notnull array<string> names, notnull array<string> categoryIds)
	{
		keys.Clear();
		names.Clear();
		categoryIds.Clear();
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		array<RL_MapMarker> places = {};
		GetHiddenIllegalPlaces(places);
		foreach (RL_MapMarker place : places)
		{
			string key = PlaceKey(place.GetOwnerOrigin());
			if (IsRevealed(key))
				continue;
			keys.Insert(key);
			names.Insert(PlaceName(place));
			categoryIds.Insert(catalog.GetCategory(catalog.CategoryOf(place)).m_sId);
			if (keys.Count() >= RL_IntelRules.MAX_PLACE_ROWS)
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: records the place; null when the key is not a hidden place or was already given up
	static RL_IntelEntry Reveal(string key, string officer, string officerCid, string suspect, string suspectCid)
	{
		if (!Replication.IsServer() || IsRevealed(key))
			return null;

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		array<RL_MapMarker> places = {};
		GetHiddenIllegalPlaces(places);
		foreach (RL_MapMarker place : places)
		{
			vector pos = place.GetOwnerOrigin();
			if (PlaceKey(pos) != key)
				continue;

			RL_IntelEntry entry = new RL_IntelEntry();
			entry.m_sKey = key;
			entry.m_sName = PlaceName(place);
			entry.m_sCategoryId = catalog.GetCategory(catalog.CategoryOf(place)).m_sId;
			entry.m_sTime = FormatUtcNow();
			entry.m_iUnixTime = System.GetUnixTime();
			entry.m_sOfficer = officer;
			entry.m_sSuspect = suspect;
			entry.m_vPos = pos;
			entry.m_sOfficerCid = officerCid;
			entry.m_sSuspectCid = suspectCid;
			s_aServer.Insert(entry);
			return entry;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static array<ref RL_IntelEntry> GetServerEntries()
	{
		return s_aServer;
	}

	//------------------------------------------------------------------------------------------------
	protected static string FormatUtcNow()
	{
		int year, month, day, hour, minute, second;
		System.GetYearMonthDayUTC(year, month, day);
		System.GetHourMinuteSecondUTC(hour, minute, second);
		return TwoDigits(month) + "-" + TwoDigits(day) + " " + TwoDigits(hour) + ":" + TwoDigits(minute) + " UTC";
	}

	//------------------------------------------------------------------------------------------------
	protected static string TwoDigits(int value)
	{
		if (value < 10)
			return "0" + value.ToString();
		return value.ToString();
	}

	//------------------------------------------------------------------------------------------------
	// Client
	//------------------------------------------------------------------------------------------------
	//! Fires when the client's list changes (map markers, the MDT app)
	static ScriptInvokerVoid GetOnClientChanged()
	{
		if (!s_OnClientChanged)
			s_OnClientChanged = new ScriptInvokerVoid();
		return s_OnClientChanged;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: replace the list, or add to it (a new reveal)
	static void ClientApply(bool replace, array<string> keys, array<string> names, array<string> categoryIds, array<string> times,
		array<int> unixTimes, array<string> officers, array<string> suspects)
	{
		if (replace)
			s_aClient.Clear();

		int count = keys.Count();
		if (names.Count() != count || categoryIds.Count() != count || times.Count() != count || unixTimes.Count() != count
			|| officers.Count() != count || suspects.Count() != count)
			return;

		for (int i = 0; i < count; i++)
		{
			if (ClientFind(keys[i]))
				continue;
			RL_IntelEntry entry = new RL_IntelEntry();
			entry.m_sKey = keys[i];
			entry.m_sName = names[i];
			entry.m_sCategoryId = categoryIds[i];
			entry.m_sTime = times[i];
			entry.m_iUnixTime = unixTimes[i];
			entry.m_sOfficer = officers[i];
			entry.m_sSuspect = suspects[i];
			entry.m_vPos = KeyToPos(keys[i]);
			s_aClient.Insert(entry);
		}

		// Only tell listeners when something changed: every map open asks for the list again
		string signature;
		foreach (RL_IntelEntry entry : s_aClient)
		{
			signature += entry.m_sKey + ";";
		}
		if (signature == s_sClientSignature)
			return;
		s_sClientSignature = signature;
		if (s_OnClientChanged)
			s_OnClientChanged.Invoke();
	}

	//------------------------------------------------------------------------------------------------
	protected static RL_IntelEntry ClientFind(string key)
	{
		foreach (RL_IntelEntry entry : s_aClient)
		{
			if (entry.m_sKey == key)
				return entry;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static vector KeyToPos(string key)
	{
		array<string> parts = {};
		key.Split(":", parts, false);
		if (parts.Count() != 2)
			return vector.Zero;
		vector pos;
		pos[0] = parts[0].ToFloat();
		pos[2] = parts[1].ToFloat();
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	static array<ref RL_IntelEntry> GetClientEntries()
	{
		return s_aClient;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: true when this hidden illegal marker's place was given up (police see it on the map)
	static bool IsRevealedToPolice(RL_MapMarker marker)
	{
		if (!marker || s_aClient.IsEmpty())
			return false;
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		RL_MapLegendCategory category = catalog.GetCategory(catalog.CategoryOf(marker));
		if (!category)
			return false;

		vector pos = marker.GetOwnerOrigin();
		foreach (RL_IntelEntry entry : s_aClient)
		{
			if (entry.m_sCategoryId == category.m_sId && vector.DistanceXZ(pos, entry.m_vPos) < RL_IntelRules.PLACE_RADIUS)
				return true;
		}
		return false;
	}
}
