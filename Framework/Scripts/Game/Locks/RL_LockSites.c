//! One secure site: a circle on the map (x and z only) inside which keycard doors and gates can be picked.
class RL_LockSite
{
	string m_sName;					// in the police dispatch: "Burglar alarm at <name>"
	RL_ELockDifficulty m_eDoors;	// keycard doors
	RL_ELockDifficulty m_eGates;	// gates (RL_LockSites.GATE_KEYS)
	bool m_bAlarm;					// a broken pick rings the door's alarm and sends the police a dispatch

	protected float m_fX;
	protected float m_fZ;
	protected float m_fRadiusSq;
	protected ref array<string> m_aDoorKeys = {};		// part of a door prefab's path, e.g. "Prison01/Cell_Door.et"
	protected ref array<int> m_aDoorDifficulties = {};	// RL_ELockDifficulty for that door prefab at this site

	//------------------------------------------------------------------------------------------------
	void RL_LockSite(string name, float x, float z, float radius, RL_ELockDifficulty doors, RL_ELockDifficulty gates, bool alarm)
	{
		m_sName = name;
		m_fX = x;
		m_fZ = z;
		m_fRadiusSq = radius * radius;
		m_eDoors = doors;
		m_eGates = gates;
		m_bAlarm = alarm;
	}

	//------------------------------------------------------------------------------------------------
	bool Contains(vector position)
	{
		float dx = position[0] - m_fX;
		float dz = position[2] - m_fZ;
		return dx * dx + dz * dz <= m_fRadiusSq;
	}

	//------------------------------------------------------------------------------------------------
	//! A door prefab (and every prefab made from it) that is harder or easier than the site's other doors
	void AddDoor(string prefabPathPart, RL_ELockDifficulty difficulty)
	{
		m_aDoorKeys.Insert(prefabPathPart);
		m_aDoorDifficulties.Insert(difficulty);
	}

	//------------------------------------------------------------------------------------------------
	//! The difficulty this site gives the door prefab, or -1 when it has none of its own
	int FindDoor(string prefabName)
	{
		foreach (int i, string key : m_aDoorKeys)
		{
			if (prefabName.Contains(key))
				return m_aDoorDifficulties[i];
		}

		return -1;
	}
}

//! Secure sites (Blake 11-16): the sheriff's offices and the prison. Inside one, a door or gate that needs a keycard
//! gets Pick Lock for anyone the keycard keeps out (RL_LockpickDoorAction), at the site's difficulty: the sheriff's
//! office doors Very Hard, prison doors Medium to Master Locksmith by door type, every gate Master Locksmith. A broken
//! pick rings the alarm. A door with its own Difficulty keeps it. The hospitals are not sites: their doors can't be
//! picked.
//! The sites are circles around where the buildings and their gates stand on the Lakeside map, because the gates are
//! placed in the world on their own and belong to no building. Move a station or the prison and its circle moves
//! here. Client and server read the same fixed list (six places, never grows).
sealed class RL_LockSites
{
	// A prefab made from one of these is a gate: the sliding vehicle and walk-through gates and the metal yard gates
	protected static const ref array<string> GATE_KEYS = {"RealzxPDGate/PDGate.et", "RealzxPDGate/RealzGate_Door.et", "MetalGate"};

	protected static ref array<ref RL_LockSite> s_aSites;

	//------------------------------------------------------------------------------------------------
	protected static void Build()
	{
		s_aSites = {};

		RL_ELockDifficulty office = RL_ELockDifficulty.VERY_HARD;
		RL_ELockDifficulty gates = RL_ELockDifficulty.MASTER;

		// SheriffsOffice_C11 placements (update1213.layer, MorrisonPoliceStation.layer) and the gates around them
		s_aSites.Insert(new RL_LockSite("the Lakeside Sheriff's Office", 8722.7, 7170.9, 80, office, gates, true));
		s_aSites.Insert(new RL_LockSite("the Lakeside Sheriff's Office", 8636.1, 7054.7, 15, office, gates, true));	// its far lot gate
		s_aSites.Insert(new RL_LockSite("the Morrison Sheriff's Office", 5368.8, 3169.3, 60, office, gates, true));
		s_aSites.Insert(new RL_LockSite("the Los Diablos Sheriff's Office", 3339.6, 7838.6, 60, office, gates, true));
		s_aSites.Insert(new RL_LockSite("the San Cristobal Sheriff's Office", 5217.7, 1304.2, 60, office, gates, true));
		s_aSites.Insert(new RL_LockSite("the Sheriff's training station", 9826.8, 9659.4, 100, office, gates, true));

		// Prison.et and the yard gates of Prison.layer, PrisonExtras.layer, PrisonHashi.layer and PoliceGates.layer.
		// Ordinary keycard doors and the tower doors are Medium
		RL_LockSite prison = new RL_LockSite("the prison", 9147.9, 9485.4, 130, RL_ELockDifficulty.MEDIUM, gates, true);
		prison.AddDoor("Prison01/Cell_Door.et", RL_ELockDifficulty.VERY_HARD);
		prison.AddDoor("Prison01/Bar_Door.et", RL_ELockDifficulty.VERY_HARD);
		prison.AddDoor("Prison01/Door_Solitary.et", RL_ELockDifficulty.MASTER);
		prison.AddDoor("Prison01/Door_LG_Gate_", RL_ELockDifficulty.MASTER);
		s_aSites.Insert(prison);
	}

	//------------------------------------------------------------------------------------------------
	//! The site this world position is in, or null
	static RL_LockSite Find(vector position)
	{
		if (!s_aSites)
			Build();

		foreach (RL_LockSite site : s_aSites)
		{
			if (site.Contains(position))
				return site;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! How hard the site makes this door: its own entry for the door's prefab, the gate difficulty for a gate, the
	//! site's door difficulty for the rest. Walks the door's prefab ancestry and compares strings: call it once per door
	static RL_ELockDifficulty GetDifficulty(notnull RL_LockSite site, notnull IEntity door)
	{
		int ownDifficulty = -1;
		bool isGate = false;

		BaseContainer container;
		EntityPrefabData prefabData = door.GetPrefabData();
		if (prefabData)
			container = prefabData.GetPrefab();

		while (container)
		{
			string prefabName = container.GetResourceName();
			if (!prefabName.IsEmpty())
			{
				if (ownDifficulty < 0)
					ownDifficulty = site.FindDoor(prefabName);

				if (!isGate)
				{
					foreach (string key : GATE_KEYS)
					{
						if (prefabName.Contains(key))
						{
							isGate = true;
							break;
						}
					}
				}
			}

			container = container.GetAncestor();
		}

		if (ownDifficulty >= 0)
		{
			RL_ELockDifficulty difficulty = RL_LockpickRules.ClampTier(ownDifficulty);
			return difficulty;
		}

		if (isGate)
			return site.m_eGates;

		return site.m_eDoors;
	}
}
