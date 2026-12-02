sealed enum RL_SkillsCategory
{
	MINING    = 1,
	FARMING   = 2,
	CRAFTING  = 3,
	DRUGS     = 4,
	FISHING   = 5,
	CHARACTER = 6,
	COOKING   = 7,
	ROBBERY   = 8,
	LOGGING   = 9,
	FITNESS   = 10,
	LOCKPICKING = 11	// XP from opening locks; its level sets the picker's rank (RL_LockpickRules)
};
sealed class RL_SkillsUtils
{

	protected static float m_fLevelMultiplier = 1000.0;
	
	// XP needed for a specific level, if you change this make sure to change it in perks.rs
	static float GetXPForLevel(int level)
	{
		return m_fLevelMultiplier * Math.Pow(level, 1.25);
	}

	// Level based on current XP, if you change this make sure to change it in perks.rs
	static int GetLevelFromXP(float xp)
	{
		return Math.Floor(Math.Pow(xp / m_fLevelMultiplier, 0.8));
	}
	// Progress to next level based on current xp (0.5 for 50%)
	static float GetProgressToNextLevel(float xp)
	{
		int currentLevel = GetLevelFromXP(xp);
		float xpCurrent = GetXPForLevel(currentLevel);
		float xpNext = GetXPForLevel(currentLevel + 1);

		if (xpNext == xpCurrent) // avoid division by zero (shouldn't happen, but safety)
			return 0.0;

		return Math.Clamp((xp - xpCurrent) / (xpNext - xpCurrent), 0.0, 1.0);
	}
	// Convert multi word enum to pretty name
	// There might be a base game function for this already
	static string CategoryIdToName(int categoryId)
	{
		string categoryName = "";
		string enumName = SCR_Enum.GetEnumName(RL_SkillsCategory, categoryId);
		array<string> strs = {};
		enumName.Split("_", strs, true);
 
		for ( int i = 0; i < strs.Count(); i++ )
		{
			string word = strs.Get(i);
			string firstLetter = word[0];
			word.ToLower();
			firstLetter.ToUpper();
			
			// Add space if not first word
			if(i>0)
				categoryName = categoryName + " ";

			categoryName = categoryName + string.Format("%1%2", firstLetter, word.Substring(1, word.Length() - 1))

		}
		return categoryName;
	}

	static string GetSkillCategoryIcon(RL_SkillsCategory category)
	{
		switch(category)
		{
			case RL_SkillsCategory.MINING:
				return "MINING_PERK";
			case RL_SkillsCategory.FARMING:
				return "FARMING_PERK";
			case RL_SkillsCategory.CRAFTING:
				return "CRAFTING_PERK";
			case RL_SkillsCategory.DRUGS:
				return "MANUFACTURE_PERK";
			case RL_SkillsCategory.FISHING:
				return "MARKET";
			case RL_SkillsCategory.CHARACTER:
				return "SETTINGS";
			case RL_SkillsCategory.COOKING:
				return "MARKET";
			case RL_SkillsCategory.ROBBERY:
				return "ROBBERY_PERK";
			case RL_SkillsCategory.LOGGING:
				return "MARKET";
			case RL_SkillsCategory.FITNESS:
				return "FITNESS";
			case RL_SkillsCategory.LOCKPICKING:
				return "PICKLOCK1";
			default:
				return "MARKET";
		}
		
		return "MARKET";
	}

	static int GetPlayerSkillLevel(SCR_ChimeraCharacter character, RL_SkillsCategory category)
	{
		if (!character || character.IsDeleted())
			return 0;
			
		array<ref RL_SkillData> skills = character.GetAllSkills();
		if (!skills)
			return 0;
		
		int baseLevel = 0;
		foreach (RL_SkillData skill : skills)
		{
			if (skill.GetCategory() == category)
			{
				baseLevel = RL_SkillsUtils.GetLevelFromXP(skill.GetAmount());
				break;
			}
		}
		
		// XP reaches the backend in batches, so on the server the loaded copy lags behind what has been paid since:
		// count that too, or a requirement is refused right after the XP that met it
		if (Replication.IsServer())
			baseLevel = Math.Max(baseLevel, RL_SkillsUtils.GetLevelFromXP(character.GetKnownSkillXp(category)));

		if (category == RL_SkillsCategory.CRAFTING)
		{
			//int buffBonus = RL_FoodEffectUtils.GetCraftingLevelBonus(character);
			//baseLevel = Math.Max(0, baseLevel + buffBonus);
		}
		
		return baseLevel;
	}
	
	static bool CheckSkillRequirements(SCR_ChimeraCharacter character, array<ref RL_CraftingSkillRequirement> skillRequirements)
	{
		if (!skillRequirements || skillRequirements.IsEmpty())
			return true;
			
		if (!character || character.IsDeleted())
			return false;
			
		foreach (RL_CraftingSkillRequirement skillReq : skillRequirements)
		{
			int playerLevel = GetPlayerSkillLevel(character, skillReq.skillCategory);
			if (playerLevel < skillReq.skillLevel)
			{
				string skillName = CategoryIdToName(skillReq.skillCategory);
				RL_Utils.Notify(string.Format("Insufficient %1 level. Required: %2, Current: %3", skillName, skillReq.skillLevel, playerLevel), "SKILLS");
				return false;
			}
		}
		return true;
	}

}