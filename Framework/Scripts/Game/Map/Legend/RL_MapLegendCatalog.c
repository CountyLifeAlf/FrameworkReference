//! One filter in the map legend (ATMs, General Stores, ...)
class RL_MapLegendCategory
{
	string m_sId;		//!< saved in MapLegend.json, keep stable
	string m_sLabel;
	string m_sIcon;		//!< mapMarkerIcons.imageset name shown in the panel
	int m_iGroup;
}

//! A group of filters (Services, Money, Shops, ...)
class RL_MapLegendGroup
{
	string m_sId;
	string m_sLabel;
	ref array<int> m_aCategories = {};
}

//! Which legend filter an RL_MapMarker belongs to. The category comes from the marker's icon name, with text rules for
//! icons two kinds of place share. Markers that are not places (players, emergencies, events, drug deliveries, zone
//! circles) get no category and are never filtered.
//! Built at first use instead of const tables: the Game module's constant initializer is at its limit.
class RL_MapLegendCatalog
{
	protected static ref RL_MapLegendCatalog s_Instance;

	protected ref array<ref RL_MapLegendCategory> m_aCategories = {};
	protected ref array<ref RL_MapLegendGroup> m_aGroups = {};
	protected ref map<string, int> m_mIconToCategory = new map<string, int>();
	protected ref map<string, int> m_mIdToCategory = new map<string, int>();

	//------------------------------------------------------------------------------------------------
	static RL_MapLegendCatalog Get()
	{
		if (!s_Instance)
		{
			s_Instance = new RL_MapLegendCatalog();
			s_Instance.Build();
		}
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected void Build()
	{
		int group = AddGroup("services", "Services");
		AddCategory(group, "police", "Sheriff's Offices", "LVSO", "LVSO,SHERIFF,FLORIDA_HIGHWAY_PATROL_STATION");
		AddCategory(group, "hospital", "Hospitals", "HOSPITAL", "HOSPITAL,MEDICAL1,MEDICAL2");
		AddCategory(group, "fire", "Fire Departments", "FIRE_STATION", "FIRE_STATION,FIREFIGHTER");
		AddCategory(group, "government", "Government", "COURTHOUSE", "COURTHOUSE,DMV,DPW,PRISON,CAPITOL_BUILDING,RECORDS");

		group = AddGroup("money", "Money");
		AddCategory(group, "atm", "ATMs", "ATM", "ATM");
		AddCategory(group, "bank", "Banks", "BANK", "BANK,GOLD_BARS");

		group = AddGroup("shops", "Shops");
		AddCategory(group, "general", "General Stores", "STORE", "STORE,SHOPPING,SHOPPING_CART");
		AddCategory(group, "gas", "Gas Stations", "GAS", "GAS");
		AddCategory(group, "pharmacy", "Pharmacies", "DRUGS", "DRUGS");
		AddCategory(group, "clothing", "Clothing", "CLOTHING", "CLOTHING");
		AddCategory(group, "barber", "Barber Shops", "BARBERSHOP", "BARBERSHOP");
		AddCategory(group, "hardware", "Hardware", "HARDWARE", "HARDWARE,TOOL_BOX");
		AddCategory(group, "furniture", "Furniture", "FURNITURE_STORE", "FURNITURE_STORE");
		AddCategory(group, "gunstore", "Gun Stores", "GUN", "GUN,GUN_2");

		group = AddGroup("vehicles", "Vehicles");
		AddCategory(group, "garage", "Garages", "GARAGE", "GARAGE");
		AddCategory(group, "dealer", "Vehicle Shops", "CAR", "CAR,CAR_SHOP,BOAT_SHOP,HELICOPTER_SHOP,BYCICLE,PLANE");

		group = AddGroup("jobs", "Jobs & Resources");
		AddCategory(group, "mines", "Mines", "MINING", "MINING,DIAMOND_ORE,COPPER_ORE,GOLD_ORE,COAL,SAND_MINE");
		AddCategory(group, "gather", "Farms, Logging & Oil", "LOGGING", "COTTON,LOGGING,OIL_PUMP,OIL_RIG,OFFSHORE_PLATFORM,APPLE,HONEY");
		AddCategory(group, "processing", "Processing", "FURNACE", "FURNACE,FABRIC,SAWMILL,DIAMOND,FACTORY");
		AddCategory(group, "traders", "Traders", "IRON_INGOT", "COAL_2,IRON_INGOT,GLASS,SHOAL,COPPER_INGOT,GOLD_INGOT,RUBY");
		AddCategory(group, "jobcenter", "Job Centers", "DELIVERY_POINT_JOB_START", "DELIVERY_POINT_JOB_START,TRASH,LUMBER_MILL");

		group = AddGroup("illegal", "Illegal");
		AddCategory(group, "drugfields", "Drug Fields", "OPIUM", "OPIUM");
		AddCategory(group, "druglabs", "Drug Labs", "HEROIN", "HEROIN,WEED_JOINT");
		AddCategory(group, "drugdealers", "Drug Dealers", "DRUG_DEALER", "DRUG_DEALER");
		AddCategory(group, "rebel", "Rebel & Military", "REBEL", "REBEL");
		AddCategory(group, "chopshop", "Chop Shop", "CAR", "");
		AddCategory(group, "capture", "Capture Points", "SWORDS", "SWORDS");

		group = AddGroup("leisure", "Leisure");
		AddCategory(group, "casino", "Casino", "CASINO", "CASINO");
		AddCategory(group, "gym", "Gyms", "PEACH", "PEACH");
		AddCategory(group, "racetrack", "Race Track", "RACING_FLAG", "RACING_FLAG");
	}

	//------------------------------------------------------------------------------------------------
	protected int AddGroup(string id, string label)
	{
		RL_MapLegendGroup group = new RL_MapLegendGroup();
		group.m_sId = id;
		group.m_sLabel = label;
		return m_aGroups.Insert(group);
	}

	//------------------------------------------------------------------------------------------------
	//! icons: comma-separated imageset names that mean this category
	protected void AddCategory(int group, string id, string label, string panelIcon, string icons)
	{
		RL_MapLegendCategory category = new RL_MapLegendCategory();
		category.m_sId = id;
		category.m_sLabel = label;
		category.m_sIcon = panelIcon;
		category.m_iGroup = group;
		int index = m_aCategories.Insert(category);
		m_aGroups[group].m_aCategories.Insert(index);
		m_mIdToCategory.Insert(id, index);

		array<string> names = {};
		icons.Split(",", names, true);
		foreach (string name : names)
		{
			m_mIconToCategory.Set(name, index);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Category index of a marker, or -1 when it is not a filterable place
	int CategoryOf(RL_MapMarker marker)
	{
		if (!marker || marker.GetPlayerMarkerEntity())
			return -1;

		RL_MARKER_TYPE type = marker.GetMarkerType();
		if (type != RL_MARKER_TYPE.Generic && type != RL_MARKER_TYPE.Illegal && type != RL_MARKER_TYPE.CivOnly && type != RL_MARKER_TYPE.GangOnly)
			return -1;

		// Zone circles (control zones, red zones)
		if (marker.GetMarkerRadius() > 0)
			return -1;

		string text = marker.GetText();
		text.ToLower();

		// Live markers that reuse place icons: drug deliveries, events
		if (text.IndexOf("deliver") == 0 || text.Contains("heli drop") || text.Contains("cartel") || text.Contains("chemical truck"))
			return -1;

		// Same icon, different place
		if (text.Contains("chop shop"))
			return FindCategory("chopshop");
		if (text.Contains("military"))
			return FindCategory("rebel");
		if (text.Contains("pharmacy"))
			return FindCategory("pharmacy");
		if (text.Contains("trader"))
			return FindCategory("traders");

		int index;
		if (m_mIconToCategory.Find(marker.GetMarkerIconName(), index))
			return index;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int FindCategory(string id)
	{
		int index;
		if (m_mIdToCategory.Find(id, index))
			return index;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int FindGroup(string id)
	{
		foreach (int i, RL_MapLegendGroup group : m_aGroups)
		{
			if (group.m_sId == id)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int CategoryCount()
	{
		return m_aCategories.Count();
	}

	//------------------------------------------------------------------------------------------------
	RL_MapLegendCategory GetCategory(int index)
	{
		if (index < 0 || index >= m_aCategories.Count())
			return null;
		return m_aCategories[index];
	}

	//------------------------------------------------------------------------------------------------
	int GroupCount()
	{
		return m_aGroups.Count();
	}

	//------------------------------------------------------------------------------------------------
	RL_MapLegendGroup GetGroup(int index)
	{
		if (index < 0 || index >= m_aGroups.Count())
			return null;
		return m_aGroups[index];
	}
}
