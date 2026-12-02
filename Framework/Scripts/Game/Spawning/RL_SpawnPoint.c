sealed enum RL_SPAWN_TYPE {
	Global = 0,
	Police = 1,
	EMS = 2,
	Debug = 3,
	Disabled = 4,
	Admin = 5,
	Faction = 6,
	Gang = 7
}

[EntityEditorProps(category: "Persistence/Respawn", description: "Character spawn point")]
class RL_SpawnPointClass : EPF_SpawnPointClass {}

class RL_SpawnPoint : EPF_SpawnPoint {
	[Attribute("Spawn Title", desc: "Spawn point title used in spawn menu.")]
	protected string m_sTitle;

	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "Spawn Type", enums: ParamEnumArray.FromEnum(RL_SPAWN_TYPE))]
	int m_iSpawnType;

	[Attribute("", desc: "Spawn point for faction")]
	protected string m_sFaction;

	[Attribute("0", desc: "CID Restrict")]
	protected int m_iCidRestrict;

	[Attribute("0", desc: "Gang ID Restrict")]
	protected int m_iGangIdRestrict;

	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "Disable this spawn while a specific major crime is in progress", enums: ParamEnumArray.FromEnum(RL_MajorCrimeType))]
	protected RL_MajorCrimeType m_eDisabledDuringMajor;

	string GetTitle() { return m_sTitle; }

	string GetFactionName() { return m_sFaction; }

	int GetType() { return m_iSpawnType; }

	void SetCidRestrict(int cid) { m_iCidRestrict = cid; }

	int GetCidRestrict() { return m_iCidRestrict; }

	void SetGangIdRestrict(int gangId) { m_iGangIdRestrict = gangId; }

	int GetGangIdRestrict() { return m_iGangIdRestrict; }

	RL_MajorCrimeType GetDisabledDuringMajor() { return m_eDisabledDuringMajor; }

	bool IsAvailableForPlayer(int playerCid, bool isPolice, bool isEms, bool isAdmin, string factionName = "", int gangId = -1) {
		bool canSpawn = (m_iSpawnType == 0) || (m_iSpawnType == 1 && isPolice) || (m_iSpawnType == 2 && isEms) || (m_iSpawnType == 5 && isAdmin) || (m_iSpawnType == 6 && m_sFaction != "" && factionName == m_sFaction) || (m_iSpawnType == 7 && gangId != -1 && gangId == m_iGangIdRestrict);
		
		if (m_iCidRestrict == -1)
			canSpawn = false;
		else if (m_iCidRestrict > 0)
			canSpawn = canSpawn && (playerCid == m_iCidRestrict);

		if (canSpawn && m_eDisabledDuringMajor != RL_MajorCrimeType.NONE) {
			BaseGameMode gameMode = GetGame().GetGameMode();
			if (gameMode) {
				RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
				if (majorCrimeManager && majorCrimeManager.GetActiveCrimeType() == m_eDisabledDuringMajor) canSpawn = false;
			}
		}

		return canSpawn;
	}

	static EPF_SpawnPoint GetDebugSpawnPoint() {
		if (!s_aSpawnPoints) return null;
		foreach (EPF_SpawnPoint spawnPoint : s_aSpawnPoints) {
			//todo can we optimize? it loops a lot server side
			//Print("[RL_SpawnPoint] GetDebugSpawnPoint foreach");
			RL_SpawnPoint castedSpawn = RL_SpawnPoint.Cast(spawnPoint);
			if (castedSpawn && castedSpawn.GetType() == 3) return spawnPoint;
		}
		return null;
	}

	static array<EPF_SpawnPoint> GetSpawnPointsForPlayer(int playerCid, bool isPolice, bool isEms, bool isAdmin, string factionName = "", int gangId = -1) {
		array<EPF_SpawnPoint> filteredSpawnPoints = {};
		if (!s_aSpawnPoints) return filteredSpawnPoints;

		foreach (EPF_SpawnPoint spawnPoint : s_aSpawnPoints) {
			//todo can we optimize? it loops a lot server side
			//Print("[RL_SpawnPoint] GetSpawnPointsForPlayer foreach");
			RL_SpawnPoint castedSpawn = RL_SpawnPoint.Cast(spawnPoint);
			if (castedSpawn && castedSpawn.IsAvailableForPlayer(playerCid, isPolice, isEms, isAdmin, factionName, gangId)) filteredSpawnPoints.Insert(spawnPoint);
		}

		return filteredSpawnPoints;
	}

	override static array<EPF_SpawnPoint> GetSpawnPoints() {
		if (Replication.IsServer()) {
			SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
			if (character) return GetSpawnPointsForPlayer(character.GetCharacterId().ToInt(), character.IsPolice(), character.IsMedic(), character.GetAdminLevel() > 0, character.GetCurrentFaction(), character.GetGangId());
		}
		return {};
	}

	override static RL_SpawnPoint GetRandomSpawnPoint() {
		array<EPF_SpawnPoint> spawnPoints = GetSpawnPoints();
		if (!spawnPoints || spawnPoints.IsEmpty()) return null;
		return spawnPoints.GetRandomElement();
	}
}
