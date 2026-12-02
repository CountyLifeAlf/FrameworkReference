//! Player map marker flags. Role bits come from the signed-in faction (rank > 0); state bits from the character.
enum RL_EPlayerMarkerFlag
{
	POLICE	= 1,
	EMS		= 2,
	DPW		= 4,
	GOV		= 8,
	GPS		= 16,
	CPR		= 32,
	DEAD	= 64,
	// Aircraft markers (RL_AircraftMarkerManager). POLICE / EMS on an aircraft marker mean an AIR / GUARDIAN unit.
	AIRCRAFT	= 128,
	HELI		= 256,
	//! Under the radar floor: the map shows the frozen last radar position, greyed
	RADAR_LOST	= 512,
	//! Pilots' MFD copy: never drawn on the map
	TRAFFIC		= 1024
}

//! Snapshot of one player for the visibility rules (server, and the client's own UI check).
class RL_MarkerSubjectInfo
{
	int m_iFlags;
	int m_iGangId = -1;

	//------------------------------------------------------------------------------------------------
	bool Has(RL_EPlayerMarkerFlag flag)
	{
		return (m_iFlags & flag) != 0;
	}

	//------------------------------------------------------------------------------------------------
	bool HasJob()
	{
		return (m_iFlags & (RL_EPlayerMarkerFlag.POLICE | RL_EPlayerMarkerFlag.EMS | RL_EPlayerMarkerFlag.DPW | RL_EPlayerMarkerFlag.GOV)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	bool InGang()
	{
		return m_iGangId > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Only players with a job or a gang can ever be tracked, so only they need a GPS count
	bool NeedsGps()
	{
		return HasJob() || InGang();
	}

	//------------------------------------------------------------------------------------------------
	bool Equals(RL_MarkerSubjectInfo other)
	{
		return other && m_iFlags == other.m_iFlags && m_iGangId == other.m_iGangId;
	}

	//------------------------------------------------------------------------------------------------
	void CopyFrom(RL_MarkerSubjectInfo other)
	{
		m_iFlags = other.m_iFlags;
		m_iGangId = other.m_iGangId;
	}

	//------------------------------------------------------------------------------------------------
	//! Builds the snapshot from a live character. hasGps is passed in because counting it walks the inventory.
	static void FromCharacter(notnull SCR_ChimeraCharacter character, bool hasGps, notnull RL_MarkerSubjectInfo outInfo)
	{
		int flags;
		if (character.IsPolice())
			flags |= RL_EPlayerMarkerFlag.POLICE;
		if (character.IsMedic())
			flags |= RL_EPlayerMarkerFlag.EMS;
		if (character.IsDpw())
			flags |= RL_EPlayerMarkerFlag.DPW;
		if (character.IsGovernment())
			flags |= RL_EPlayerMarkerFlag.GOV;
		if (hasGps)
			flags |= RL_EPlayerMarkerFlag.GPS;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (controller && controller.GetLifeState() == ECharacterLifeState.DEAD)
			flags |= RL_EPlayerMarkerFlag.DEAD;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		if (damageManager && damageManager.IsWaitingForCpr())
			flags |= RL_EPlayerMarkerFlag.CPR;

		outInfo.m_iFlags = flags;
		outInfo.m_iGangId = character.GetGangId();
	}
}

class RL_PlayerMarkerRules
{
	//------------------------------------------------------------------------------------------------
	//! Who sees whom. The server enforces this through streaming; clients run it again only as a UI check.
	static bool CanSee(RL_MarkerSubjectInfo viewer, RL_MarkerSubjectInfo subject)
	{
		if (!viewer || !subject)
			return false;

		if (subject.Has(RL_EPlayerMarkerFlag.DEAD) || viewer.Has(RL_EPlayerMarkerFlag.DEAD))
			return false;

		// Downed players waiting for CPR show to EMS with no tracker, and to nobody else
		if (subject.Has(RL_EPlayerMarkerFlag.CPR))
			return viewer.Has(RL_EPlayerMarkerFlag.EMS);

		if (!viewer.Has(RL_EPlayerMarkerFlag.GPS) || !subject.Has(RL_EPlayerMarkerFlag.GPS))
			return false;

		// Police and EMS see every job faction (Police, EMS, DPW, Government)
		if ((viewer.Has(RL_EPlayerMarkerFlag.POLICE) || viewer.Has(RL_EPlayerMarkerFlag.EMS)) && subject.HasJob())
			return true;

		if (viewer.Has(RL_EPlayerMarkerFlag.GOV) && subject.Has(RL_EPlayerMarkerFlag.GOV))
			return true;

		if (viewer.Has(RL_EPlayerMarkerFlag.DPW) && subject.Has(RL_EPlayerMarkerFlag.DPW))
			return true;

		return viewer.InGang() && viewer.m_iGangId == subject.m_iGangId;
	}

	//------------------------------------------------------------------------------------------------
	//! Map label: "[CALLSIGN] Name" for job factions with a callsign, otherwise just the name.
	//! Only used for map markers; the character name itself is never changed.
	static string BuildLabel(RL_MarkerSubjectInfo info, string name, string prefix)
	{
		if (!info.HasJob())
			return name;

		return FormatCallsignLabel(prefix, name);
	}

	//------------------------------------------------------------------------------------------------
	static string FormatCallsignLabel(string prefix, string name)
	{
		if (prefix.IsEmpty())
			return name;

		return "[" + prefix + "] " + name;
	}
}
