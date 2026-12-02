[ComponentEditorProps(category: "RL/Evidence", description: "Evidence system")]
class RL_EvidenceComponentClass: ScriptComponentClass {};

class RL_EvidenceComponent: ScriptComponent
{
	[Attribute(defvalue: "0.6", desc: "Base chance of evidence being left behind 0-1", category: "Evidence")]
	protected float m_fEvidenceChance;

	[Attribute(defvalue: "1", desc: "Enable: Suspect was seen carrying a weapon", category: "Evidence Types")]
	protected bool m_bEnableWeaponSpotted;

	[Attribute(defvalue: "1", desc: "Enable: Vehicle with plate spotted nearby", category: "Evidence Types")]
	protected bool m_bEnableVehicleSpotted;

	[Attribute(defvalue: "1", desc: "Enable: Suspect clothing description", category: "Evidence Types")]
	protected bool m_bEnableClothingIdentified;

	[Attribute(defvalue: "0", desc: "Enable: Full suspect identification", category: "Evidence Types")]
	protected bool m_bEnableFullId;

	[Attribute(defvalue: "1", desc: "Enable: Fingerprints found", category: "Evidence Types")]
	protected bool m_bEnableFingerprints;

	[Attribute(defvalue: "1", desc: "Enable: Suspect race/appearance description", category: "Evidence Types")]
	protected bool m_bEnableRaceIdentified;

	[RplProp()]
	protected bool m_bHasEvidence = false;

	[RplProp()]
	protected string m_sEvidenceCharacterName = string.Empty;

	[RplProp()]
	protected int m_iEvidenceTimestamp = 0;

	[RplProp()]
	protected int m_iEvidenceType = 0;

	[RplProp()]
	protected string m_sEvidenceMessage = string.Empty;

	ref ScriptInvoker m_OnEvidenceGenerated = new ScriptInvoker();

	protected static const float VEHICLE_SEARCH_RADIUS = 50;

	protected static const float CHANCE_FULL_ID = 0.05;
	protected static const float CHANCE_FINGERPRINTS = 0.15;

	protected static const float CHANCE_STACK_WEAPON = 0.50;
	protected static const float CHANCE_STACK_VEHICLE = 0.40;
	protected static const float CHANCE_VEHICLE_PLATE = 0.10;
	protected static const float CHANCE_STACK_CLOTHING = 1.0;

	protected static const string PREFAB_ASIAN_MALE = "{C465F15DDF56A6D8}";
	protected static const string PREFAB_BLACK_MALE = "{BFD6AFB8A1D8E2F9}";
	protected static const string PREFAB_WHITE_MALE = "{CE23D4366B47E9B9}";

	bool HasEvidence()
	{
		return m_bHasEvidence;
	}

	string GetEvidenceMessage()
	{
		return m_sEvidenceMessage;
	}

	string GetEvidenceCharacterName()
	{
		return m_sEvidenceCharacterName;
	}

	int GetEvidenceTimestamp()
	{
		return m_iEvidenceTimestamp;
	}

	int GetEvidenceType()
	{
		return m_iEvidenceType;
	}

	void TryGenerateEvidence(SCR_ChimeraCharacter criminal)
	{
		if (!Replication.IsServer()) return;
		if (!criminal) return;

		bool detailedEvidence = Math.RandomFloat(0, 1) < m_fEvidenceChance;
		GatherAndSetEvidence(criminal, detailedEvidence);
	}

	void Reset()
	{
		if (!Replication.IsServer()) return;

		m_bHasEvidence = false;
		m_sEvidenceCharacterName = string.Empty;
		m_iEvidenceTimestamp = 0;
		m_iEvidenceType = 0;
		m_sEvidenceMessage = string.Empty;
		Replication.BumpMe();
	}

	bool IsEvidenceUncovered()
	{
		return m_bHasEvidence && m_iEvidenceType == RL_EEvidenceType.UNCOVERED;
	}

	void ConsumeEvidence()
	{
		if (!Replication.IsServer()) return;
		m_iEvidenceType = RL_EEvidenceType.UNCOVERED;
		Replication.BumpMe();
	}

	protected void GatherAndSetEvidence(SCR_ChimeraCharacter criminal, bool detailedEvidence = true)
	{
		string characterName = criminal.GetCharacterName();
		if (characterName.IsEmpty())
			characterName = "Unknown";

		if (!detailedEvidence)
		{
			CommitEvidence(characterName, RL_EEvidenceType.NO_DETAILS,
				"There is evidence of a robbery taking place but details are unclear");
			return;
		}

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(criminal);

		bool hasFaceCovering = HasClothingOfAreaType(clothing, RL_Mask);
		bool hasGloves = HasClothingOfAreaType(clothing, LoadoutHandwearSlotArea);

		if (m_bEnableFullId && !hasFaceCovering)
		{
			if (Math.RandomFloat(0, 1) < CHANCE_FULL_ID)
			{
				CommitEvidence(characterName, RL_EEvidenceType.FULL_ID,
					string.Format("Suspect identified as %1", characterName));
				return;
			}
		}

		if (m_bEnableFingerprints && !hasGloves)
		{
			if (Math.RandomFloat(0, 1) < CHANCE_FINGERPRINTS)
			{
				CommitEvidence(characterName, RL_EEvidenceType.FINGERPRINTS,
					string.Format("Fingerprints found matching %1", characterName));
				return;
			}
		}

		array<string> evidencePieces = {};
		int primaryType = -1;

		string raceDescription = string.Empty;
		if (m_bEnableRaceIdentified && !hasFaceCovering)
		{
			raceDescription = GetCriminalRaceDescription(criminal);
			if (!raceDescription.IsEmpty())
			{
				evidencePieces.Insert(string.Format("Suspect described as a %1", raceDescription));
				primaryType = RL_EEvidenceType.RACE_IDENTIFIED;
			}
		}

		if (m_bEnableWeaponSpotted)
		{
			string weaponName = GetCriminalWeaponName(criminal);
			if (!weaponName.IsEmpty() && Math.RandomFloat(0, 1) < CHANCE_STACK_WEAPON)
			{
				evidencePieces.Insert(string.Format("Seen carrying a %1", weaponName));
				if (primaryType == -1) primaryType = RL_EEvidenceType.WEAPON_SPOTTED;
			}
		}

		if (m_bEnableVehicleSpotted)
		{
			IEntity criminalVehicle = FindCriminalVehicle(criminal);
			if (criminalVehicle)
			{
				string vehicleName = GetVehicleDisplayName(criminalVehicle);
				if (!vehicleName.IsEmpty() && Math.RandomFloat(0, 1) < CHANCE_STACK_VEHICLE)
				{
					string plateText = GetVehiclePlateText(criminalVehicle);
					if (!plateText.IsEmpty() && Math.RandomFloat(0, 1) < CHANCE_VEHICLE_PLATE)
						evidencePieces.Insert(string.Format("A %1 with plate %2 seen nearby", vehicleName, plateText));
					else
						evidencePieces.Insert(string.Format("A %1 seen nearby", vehicleName));

					if (primaryType == -1) primaryType = RL_EEvidenceType.VEHICLE_SPOTTED;
				}
			}
		}

		if (m_bEnableClothingIdentified)
		{
			array<string> clothingNames = GetRandomClothingNames(clothing, 2);
			if (clothingNames.Count() > 0 && Math.RandomFloat(0, 1) < CHANCE_STACK_CLOTHING)
			{
				if (clothingNames.Count() >= 2)
					evidencePieces.Insert(string.Format("Wearing %1 and %2", clothingNames[0], clothingNames[1]));
				else
					evidencePieces.Insert(string.Format("Wearing %1", clothingNames[0]));

				if (primaryType == -1) primaryType = RL_EEvidenceType.CLOTHING_IDENTIFIED;
			}
		}

		if (evidencePieces.Count() == 0)
		{
			CommitEvidence(characterName, RL_EEvidenceType.NO_DETAILS,
				"There is evidence of a robbery taking place but details are unclear");
			return;
		}

		string combinedMessage = string.Empty;
		for (int i = 0; i < evidencePieces.Count(); i++)
		{
			if (i > 0)
				combinedMessage = combinedMessage + ". ";
			combinedMessage = combinedMessage + evidencePieces[i];
		}

		CommitEvidence(characterName, primaryType, combinedMessage);
	}

	protected void CommitEvidence(string characterName, int evidenceType, string message)
	{
		m_bHasEvidence = true;
		m_sEvidenceCharacterName = characterName;
		m_iEvidenceTimestamp = System.GetUnixTime();
		m_iEvidenceType = evidenceType;
		m_sEvidenceMessage = message;
		Replication.BumpMe();

		if (m_OnEvidenceGenerated) m_OnEvidenceGenerated.Invoke(this);
	}

	protected string GetCriminalWeaponName(SCR_ChimeraCharacter criminal)
	{
		CharacterControllerComponent cc = RL_Comp<CharacterControllerComponent>.Find(criminal);
		if (!cc) return string.Empty;

		BaseWeaponManagerComponent weaponMgr = cc.GetWeaponManagerComponent();
		if (!weaponMgr) return string.Empty;

		BaseWeaponComponent weapon = weaponMgr.GetCurrentWeapon();
		if (!weapon) return string.Empty;

		IEntity weaponEntity = weapon.GetOwner();
		if (!weaponEntity || weaponEntity.IsDeleted()) return string.Empty;

		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(weaponEntity);
		if (prefab.IsEmpty()) return string.Empty;

		string displayName = RL_ShopUtils.GetEntityDisplayName(prefab);
		if (displayName.IsEmpty() || displayName == prefab)
			return string.Empty;

		return displayName;
	}

	protected IEntity FindCriminalVehicle(SCR_ChimeraCharacter criminal)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return null;

		array<IEntity> nearbyVehicles = RL_Utils.GetNearbyVehicles(owner.GetOrigin(), VEHICLE_SEARCH_RADIUS);
		if (!nearbyVehicles || nearbyVehicles.Count() == 0) return null;

		foreach (IEntity vehicle : nearbyVehicles)
		{
			RL_VehicleManagerComponent vehMgr = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (!vehMgr || !vehMgr.IsOwner(criminal)) continue;

			return vehicle;
		}

		return null;
	}

	protected string GetVehicleDisplayName(IEntity vehicle)
	{
		if (!vehicle || vehicle.IsDeleted()) return string.Empty;

		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(vehicle);
		if (prefab.IsEmpty()) return string.Empty;

		string displayName = RL_ShopUtils.GetEntityDisplayName(prefab);
		if (displayName.IsEmpty() || displayName == prefab)
			return string.Empty;

		return displayName;
	}

	protected string GetVehiclePlateText(IEntity vehicle)
	{
		return RL_LicensePlateUtils.GetPlateTextFromVehicle(vehicle);
	}

	protected array<string> GetRandomClothingNames(array<IEntity> clothing, int count)
	{
		array<string> results = {};
		if (!clothing || clothing.Count() == 0) return results;

		array<int> indices = {};
		for (int i = 0; i < clothing.Count(); i++)
			indices.Insert(i);

		for (int i = indices.Count() - 1; i > 0; i--)
		{
			int j = Math.RandomInt(0, i + 1);
			int tmp = indices[i];
			indices[i] = indices[j];
			indices[j] = tmp;
		}

		foreach (int idx : indices)
		{
			if (results.Count() >= count)
				break;

			IEntity clothingItem = clothing[idx];
			if (!clothingItem) continue;

			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(clothingItem);
			if (prefab.IsEmpty()) continue;

			string displayName = RL_ShopUtils.GetEntityDisplayName(prefab);
			if (displayName.IsEmpty() || displayName == prefab)
				continue;

			results.Insert(displayName);
		}

		return results;
	}

	protected bool HasClothingOfAreaType(array<IEntity> clothing, typename targetAreaType)
	{
		if (!clothing || clothing.Count() == 0) return false;

		foreach (IEntity clothingItem : clothing)
		{
			if (!clothingItem) continue;

			BaseLoadoutClothComponent clothComp = BaseLoadoutClothComponent.Cast(
				clothingItem.FindComponent(BaseLoadoutClothComponent)
			);
			if (!clothComp) continue;

			LoadoutAreaType areaType = clothComp.GetAreaType();
			if (!areaType) continue;

			if (areaType.Type() == targetAreaType)
				return true;
		}

		return false;
	}

	protected string GetCriminalRaceDescription(SCR_ChimeraCharacter criminal)
	{
		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(criminal);
		if (prefab.IsEmpty()) return string.Empty;

		string prefabStr = prefab;

		if (prefabStr.Contains(PREFAB_ASIAN_MALE))
			return "Asian Male";

		if (prefabStr.Contains(PREFAB_BLACK_MALE))
			return "Black Male";

		if (prefabStr.Contains(PREFAB_WHITE_MALE))
			return "Caucasian Male";

		return "Male";
	}
};
