enum RL_PerkCategory
{
	GENERAL = 1,
	GATHERING = 2,
	CRAFTING = 3,
	CRIMINAL = 4,
	FITNESS = 5,
	POLICE = 6,
	MEDICAL = 7,
	VEHICLE = 9
};

enum RL_PerkFaction
{
	ALL = 1,
	CIV = 2,
	EMS = 3,
	POLICE = 4
};

[BaseContainerProps()]
class RL_PerkSkillRequirement
{
	[Attribute(defvalue: "1", category: "Skill", desc: "Skill Category", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_SkillsCategory))]
	RL_SkillsCategory skillCategory;

	[Attribute(defvalue: "0", category: "Skill", desc: "Required Level")]
	int requiredLevel;
}

[BaseContainerProps()]
class RL_PerkTier
{
	[Attribute(defvalue: "", category: "Display", desc: "Rank name for a skill rank chain (Apprentice, Journeyman...). Ordinary perks leave it empty")]
	string name;

	[Attribute(defvalue: "", category: "Display", desc: "Effect description shown for this tier")]
	string description;

	[Attribute(defvalue: "1", category: "Cost", desc: "Perk Point Cost")]
	int perkPointCost;

	[Attribute(defvalue: "", category: "Visual", desc: "Optional icon override; falls back to the chain icon when empty")]
	string icon;

	[Attribute(category: "Requirements", desc: "Skill levels required to purchase this tier")]
	ref array<ref RL_PerkSkillRequirement> skillRequirements;
}

[BaseContainerProps()]
class RL_PerkDefinition
{
	[Attribute(defvalue: "", category: "Basic", desc: "Stable chain id")]
	string perkId;

	[Attribute(defvalue: "", category: "Basic", desc: "Display name for the chain")]
	string name;

	[Attribute(defvalue: "1", category: "Display", desc: "Organisational category shown in the perks UI", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_PerkCategory))]
	RL_PerkCategory perkCategory;

	[Attribute(defvalue: "1", category: "Display", desc: "Restricts the perk to a specific faction.", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_PerkFaction))]
	RL_PerkFaction perkFaction;

	[Attribute(defvalue: "", category: "Visual", desc: "Default icon used when a tier doesn't override")]
	string icon;

	[Attribute(defvalue: "0", category: "Rank", desc: "Skill rank chain: the RL_SkillsCategory number of the skill whose ranks this chain holds (11 = Lockpicking). Each tier is a rank the player claims with Level Up once the tier's skill requirement is met; give the tiers a name and Perk Point Cost 0. 0: an ordinary perk")]
	int rankSkill;

	[Attribute(defvalue: "", category: "Rank", desc: "Skill rank chain: the rank before the first tier (Novice)")]
	string baseRankName;

	[Attribute(category: "Prerequisites", desc: "Cross-chain prereq ids. Format: 'perkId' or 'perkId:tier' for a min-tier requirement.")]
	ref array<string> prerequisitePerks;

	[Attribute(category: "Tiers", desc: "Ordered tiers. First entry is Tier I, last entry is the cap.")]
	ref array<ref RL_PerkTier> tiers;

	int TierCount()
	{
		if (!tiers) return 0;
		return tiers.Count();
	}

	bool IsTiered()
	{
		return TierCount() > 1;
	}

	//! A skill's ranks (Lockpicking: Novice to Master Locksmith), claimed with Level Up, rather than a perk bought with points
	bool IsRankChain()
	{
		return rankSkill > 0;
	}

	//! Rank chain: the name of rank 0 (before the first tier) to TierCount()
	string GetRankName(int rank)
	{
		RL_PerkTier tier = GetTier(rank);
		if (tier && !tier.name.IsEmpty())
			return tier.name;
		if (rank <= 0 && !baseRankName.IsEmpty())
			return baseRankName;
		return "Rank " + rank;
	}

	RL_PerkTier GetTier(int tierLevel)
	{
		if (tierLevel < 1 || tierLevel > TierCount())
			return null;
		return tiers[tierLevel - 1];
	}

	string ResolveIcon(int tierLevel, string fallback = "")
	{
		RL_PerkTier tier = GetTier(tierLevel);
		if (tier && !tier.icon.IsEmpty())
			return tier.icon;
		if (!icon.IsEmpty())
			return icon;
		return fallback;
	}

	int GetNextTierIndex(int ownedTier)
	{
		if (ownedTier >= TierCount())
			return 0;
		return ownedTier + 1;
	}

	bool IsMaxed(int ownedTier)
	{
		return ownedTier >= TierCount();
	}

	static bool ParsePrerequisite(string raw, out string sperkId, out int requiredTier)
	{
		sperkId = "";
		requiredTier = 1;
		if (raw.IsEmpty()) return false;

		int colon = raw.IndexOf(":");
		if (colon < 0)
		{
			sperkId = raw;
			return true;
		}

		sperkId = raw.Substring(0, colon);
		string tierPart = raw.Substring(colon + 1, raw.Length() - colon - 1);
		requiredTier = tierPart.ToInt();
		if (requiredTier < 1) requiredTier = 1;
		return !sperkId.IsEmpty();
	}

	static string TierRoman(int tierLevel)
	{
		switch (tierLevel)
		{
			case 1: return "I";
			case 2: return "II";
			case 3: return "III";
			case 4: return "IV";
			case 5: return "V";
			case 6: return "VI";
			case 7: return "VII";
			case 8: return "VIII";
			case 9: return "IX";
			case 10: return "X";
		}
		return tierLevel.ToString();
	}
}
