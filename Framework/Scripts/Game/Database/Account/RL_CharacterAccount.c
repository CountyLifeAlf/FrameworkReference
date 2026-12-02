class RL_CharacterAccount : Managed
{

	protected int id;
	protected string name;
	protected string prefab;
	protected string uid;
	protected int jailTime;
	protected string currentJob;
	protected string currentFaction;
	protected ref array<ref RL_FactionsData> factions;
	protected string licenses;
	protected string recipes;
	protected int gangId;
	protected int gangRank;
	protected int age;
	protected int apartmentId;
	protected string apartment;
	protected int playTime;
	protected int connectedAt;
	protected bool hasWarrant;
	protected ref array<ref RL_PerkOwnedEntry> perkTiers;
	protected string ownedHouseId;
	protected string ownedHousePrefab;
	protected int donatorLevel;
	protected int adminLevel;

	string GetCharacterId()
	{
		if (!id) return string.Empty;
		return id.ToString();
	}
	string GetIdentityId()
	{
		if (!uid) return string.Empty;
		return uid;
	}
	string GetName()
	{
		if (!name) return string.Empty;
		return name;
	}
	int GetAge()
	{
		if (!age) return 1;
		return age;
	}
	string GetPrefab()
	{
		if (!prefab) return string.Empty;
		return prefab;
	}

	ref array<ref RL_FactionsData> GetFactions()
	{
		return factions;
	}

	string GetCurrentJob()
	{
		if (!currentJob) return string.Empty;
		return currentJob;
	}

	void SetCurrentJob(string newJob)
	{
		currentJob = newJob;
	}

	string GetCurrentFaction()
	{
		if (!currentFaction) return string.Empty;
		return currentFaction;
	}

	bool SetCurrentFaction(string newFaction)
	{
		if (newFaction == "None")
		{
			currentFaction = "";
			return true;
		}

		foreach (RL_FactionsData faction : factions)
		{
			if (faction.GetFactionName() == newFaction)
			{
				currentFaction = newFaction;
				return true;
			}
		}

		currentFaction = "";
		return false;
	}

	int GetJailTime()
	{
		if (!jailTime) return 0;
		return jailTime;
	}
	void SetJailTime(int newJailTime)
	{
		jailTime = newJailTime;
	}

	string GetLicenses()
	{
		if (!licenses) return string.Empty;
		return licenses;
	}

	void SetLicenses(string newLicenses)
	{
		licenses = newLicenses;
	}

	string GetRecipes()
	{
		if (!recipes) return string.Empty;
		return recipes;
	}

	void SetRecipes(string newRecipes)
	{
		recipes = newRecipes;
	}

	int GetGangId()
	{
		if (!gangId) return 0;
		return gangId;
	}

	int GetGangRank()
	{
		if (!gangRank) return 0;
		return gangRank;
	}

	int GetDonatorLevel()
	{
		if (!donatorLevel) return 0;
		return donatorLevel;
	}

	int GetAdminLevel()
	{
		if (!adminLevel) return 0;
		return adminLevel;
	}

	int GetPlayTime()
	{
		if (!playTime) return 0;
		return playTime;
	}

	void SetConnectedAt()
	{
		connectedAt = System.GetTickCount();
	}

	int GetConnectedAt()
	{
		if (!connectedAt) return 0;
		return connectedAt;
	}

	bool HasLicense(string license)
	{
		if (!licenses || licenses.IsEmpty())
			return false;

		array<string> licenseArray = {};
		licenses.Split(",", licenseArray, true);

		foreach (string lic : licenseArray)
		{
			//Print("[RL_CharacterAccount] HasLicense foreach loop");
			if (lic == license)
				return true;
		}

		return false;
	}

	int GetApartmentLocationId()
	{
		if (!apartmentId) return 0;
		return apartmentId;
	}

	string GetApartment()
	{
		if (!apartment) return string.Empty;
		return apartment;
	}

	bool GetHasWarrant()
	{
		return hasWarrant;
	}

	void SetHasWarrant(bool newHasWarrant)
	{
		hasWarrant = newHasWarrant;
	}

	array<ref RL_PerkOwnedEntry> GetPerkTiers()
	{
		return perkTiers;
	}

	void SetPerkTiers(array<ref RL_PerkOwnedEntry> newPerkTiers)
	{
		perkTiers = newPerkTiers;
	}

	string GetOwnedHouseId()
	{
		return ownedHouseId;
	}

	void SetOwnedHouseId(string newOwnedHouseId)
	{
		ownedHouseId = newOwnedHouseId;
	}

	string GetOwnedHousePrefab()
	{
		return ownedHousePrefab;
	}

	void SetOwnedHousePrefab(string newOwnedHousePrefab)
	{
		ownedHousePrefab = newOwnedHousePrefab;
	}

	static RL_CharacterAccount Create(string newUid, string characterName, int newAge, string newPrefab)
	{
		RL_CharacterAccount character();
		character.uid = newUid;
		character.name = characterName;
		character.age = newAge;
		character.prefab = newPrefab;
		return character;
	}

}
