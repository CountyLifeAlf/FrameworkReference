// Central vehicle classification, shared by the dealership, the garage and the server:
//   Make     - which model family it is (Tahoe, HaulHogan...): the dealership and garage tab
//   Category - what kind of vehicle it is (car, truck, commercial, oversize, admin)
//   Type     - what it moves on (car, helicopter, boat, plane): which garages can store it
// Each vehicle prefab sets them on its RL_VehicleManagerComponent; set them once on a family's base prefab and every
// variant inherits them. They are read from the prefab resource (Resource.Load, nothing is spawned) and cached per
// prefab. Prefab files store the enum NAMES, so never rename a value; add new ones at the end.

enum RL_EVehicleMake
{
	OTHER = 0,
	BEGAL = 1,
	RL_S105 = 2,
	HAULHOGAN = 3,
	TOESUCKA = 4,
	TRAILMASTER = 5,
	LUMPERWHINI = 6,
	DODGER = 7,
	ALTIS_XR = 8,
	SHITVETTE = 9,
	MERC = 10,
	RAMSEY = 11,
	WAGON = 12,
	WAGON_OFFROAD = 13,
	UTILITY_JOB = 14,
	HELICOPTER = 15,
	BOATS = 16,
	BEARCAT = 17,
	ESCALADE = 18,
	THE_HOE = 19,
	VICTORY_CROWN = 20,
	TUSKANG = 21,
	ADMIN = 22,
	AMBULANCE = 23,
	FIRETRUCK = 24,
	BUS = 25,
	CHALLENGED = 26,
	LORI = 27,
	MAYBEBACH = 28,
	YAHOE = 29,
	CROWN_TRICK = 30,
	BAJA_BLASTER = 31,
	HAWGCRANKA = 32,
	TIERRIA = 33,
	CARGO_VAN = 34,
	LOADLORD = 35,
	M998 = 36,
	SXS_OFFROAD = 37,
	COMBER_SQUAREBODY = 38,
	S1203 = 39,
	THE_RANGE = 40,
	TACO_PRO = 41,
	MCLOVIN_P1 = 42,
	TAURUS = 43,
	ENFORCER = 44,
	THE_BEAST = 45,
	EVIL_LANCER = 46,
	FLYLINE = 47,
	AIRPLANE = 48,
	THE_OUTLAW = 49
}

enum RL_EVehicleCategory
{
	UNSET = 0,
	CAR = 1,
	TRUCK = 2,
	COMMERCIAL = 3,
	OVERSIZE = 4,
	ADMIN = 5
}

enum RL_EVehicleType
{
	CAR = 0,
	HELICOPTER = 1,
	BOAT = 2,
	PLANE = 3
}

class RL_VehicleClassInfo
{
	RL_EVehicleMake m_eMake;
	RL_EVehicleCategory m_eCategory;
	RL_EVehicleType m_eType;
	bool m_bHasManager;		// false: the prefab did not load or has no RL_VehicleManagerComponent
}

class RL_VehicleClassification
{
	// Sort position for OTHER: after every known make.
	static const int OTHER_GROUP = 1000;
	// One entry per vehicle prefab looked up (the vehicle catalogue, a few hundred); cleared if it ever passes this.
	protected static const int CACHE_MAX = 1024;
	protected static ref map<ResourceName, ref RL_VehicleClassInfo> s_mCache = new map<ResourceName, ref RL_VehicleClassInfo>();

	//------------------------------------------------------------------------------------------------
	//! Make, category and type of a vehicle prefab, read from its RL_VehicleManagerComponent without spawning it.
	//! Client or server. A prefab that does not load, or has no component, reads as OTHER / UNSET / CAR.
	static RL_VehicleClassInfo Get(ResourceName prefab)
	{
		string key = prefab.Trim();
		RL_VehicleClassInfo info = s_mCache.Get(key);
		if (info)
			return info;

		info = new RL_VehicleClassInfo();
		if (!key.IsEmpty())
		{
			Resource resource = Resource.Load(key);
			IEntityComponentSource component = SCR_BaseContainerTools.FindComponentSource(resource, RL_VehicleManagerComponent);
			if (component)
			{
				info.m_bHasManager = true;
				int value;
				if (component.Get("m_eVehicleMake", value))
					info.m_eMake = value;
				if (component.Get("m_eVehicleCategory", value))
					info.m_eCategory = value;
				if (component.Get("m_eVehicleType", value))
					info.m_eType = value;
			}
		}

		if (s_mCache.Count() >= CACHE_MAX)
			s_mCache.Clear();
		s_mCache.Set(key, info);
		return info;
	}

	static RL_EVehicleMake GetMake(ResourceName prefab) { return Get(prefab).m_eMake; }
	static RL_EVehicleCategory GetCategory(ResourceName prefab) { return Get(prefab).m_eCategory; }
	static RL_EVehicleType GetType(ResourceName prefab) { return Get(prefab).m_eType; }

	//------------------------------------------------------------------------------------------------
	// Labels and grouping
	//------------------------------------------------------------------------------------------------
	// Labels are switches, not static const arrays: every module constant is set up in one shared, size-limited
	// initializer, and adding constant arrays pushed it over ("Too many instructions per function" in vanilla files).
	//! Display name of a make ("HawgCranka"); empty for Other and unknown values.
	static string MakeName(int make)
	{
		switch (make)
		{
			case RL_EVehicleMake.BEGAL: return "Begal";
			case RL_EVehicleMake.RL_S105: return "Rl S105";
			case RL_EVehicleMake.HAULHOGAN: return "HaulHogan";
			case RL_EVehicleMake.TOESUCKA: return "Toesucka";
			case RL_EVehicleMake.TRAILMASTER: return "Trailmaster";
			case RL_EVehicleMake.LUMPERWHINI: return "Lumperwhini";
			case RL_EVehicleMake.DODGER: return "Dodger";
			case RL_EVehicleMake.ALTIS_XR: return "Altis XR";
			case RL_EVehicleMake.SHITVETTE: return "Shitvette";
			case RL_EVehicleMake.MERC: return "Merc";
			case RL_EVehicleMake.RAMSEY: return "Ramsey";
			case RL_EVehicleMake.WAGON: return "Wagon";
			case RL_EVehicleMake.WAGON_OFFROAD: return "Wagon Offroad";
			case RL_EVehicleMake.UTILITY_JOB: return "Utility & Job Vehicles";
			case RL_EVehicleMake.HELICOPTER: return "Helicopter";
			case RL_EVehicleMake.BOATS: return "Boats";
			case RL_EVehicleMake.BEARCAT: return "Bearcat";
			case RL_EVehicleMake.ESCALADE: return "Escalade";
			case RL_EVehicleMake.THE_HOE: return "The Hoe";
			case RL_EVehicleMake.VICTORY_CROWN: return "Victory Crown";
			case RL_EVehicleMake.TUSKANG: return "Tuskang";
			case RL_EVehicleMake.ADMIN: return "Admin Vehicles";
			case RL_EVehicleMake.AMBULANCE: return "Ambulance";
			case RL_EVehicleMake.FIRETRUCK: return "Firetruck";
			case RL_EVehicleMake.BUS: return "Bus";
			case RL_EVehicleMake.CHALLENGED: return "Challenged";
			case RL_EVehicleMake.LORI: return "Lori";
			case RL_EVehicleMake.MAYBEBACH: return "Maybebach";
			case RL_EVehicleMake.YAHOE: return "Yahoe";
			case RL_EVehicleMake.CROWN_TRICK: return "Crown Trick";
			case RL_EVehicleMake.BAJA_BLASTER: return "Baja Blaster";
			case RL_EVehicleMake.HAWGCRANKA: return "HawgCranka";
			case RL_EVehicleMake.TIERRIA: return "Tierria";
			case RL_EVehicleMake.CARGO_VAN: return "Cargo Van";
			case RL_EVehicleMake.LOADLORD: return "Loadlord";
			case RL_EVehicleMake.M998: return "M998";
			case RL_EVehicleMake.SXS_OFFROAD: return "SXS Off-road";
			case RL_EVehicleMake.COMBER_SQUAREBODY: return "Comber Squarebody";
			case RL_EVehicleMake.S1203: return "S1203";
			case RL_EVehicleMake.THE_RANGE: return "The Range";
			case RL_EVehicleMake.TACO_PRO: return "Taco Pro";
			case RL_EVehicleMake.MCLOVIN_P1: return "McLovin P1";
			case RL_EVehicleMake.TAURUS: return "Taurus";
			case RL_EVehicleMake.ENFORCER: return "Enforcer";
			case RL_EVehicleMake.THE_BEAST: return "The Beast";
			case RL_EVehicleMake.EVIL_LANCER: return "Evil-Lancer";
			case RL_EVehicleMake.FLYLINE: return "Flyline";
			case RL_EVehicleMake.AIRPLANE: return "Airplane";
			case RL_EVehicleMake.THE_OUTLAW: return "The Outlaw";
		}
		return "";
	}

	static bool IsKnownMake(int make)
	{
		return make >= 1 && !MakeName(make).IsEmpty();
	}

	//! Tab key for a make: the make itself, or OTHER_GROUP (sorted last) for OTHER and unknown values.
	static int MakeGroup(int make)
	{
		if (!IsKnownMake(make))
			return OTHER_GROUP;
		return make;
	}

	static string MakeLabel(int make)
	{
		if (!IsKnownMake(make))
			return "OTHER";
		string label = MakeName(make);
		label.ToUpper();
		return label;
	}

	static string CategoryLabel(int category)
	{
		switch (category)
		{
			case RL_EVehicleCategory.CAR: return "Car";
			case RL_EVehicleCategory.TRUCK: return "Truck";
			case RL_EVehicleCategory.COMMERCIAL: return "Commercial Vehicle";
			case RL_EVehicleCategory.OVERSIZE: return "Oversize Vehicle";
			case RL_EVehicleCategory.ADMIN: return "Admin";
		}
		return "Not set";
	}

	static string TypeLabel(int type)
	{
		switch (type)
		{
			case RL_EVehicleType.HELICOPTER: return "Helicopter";
			case RL_EVehicleType.BOAT: return "Boat";
			case RL_EVehicleType.PLANE: return "Plane";
		}
		return "Car";
	}
}
