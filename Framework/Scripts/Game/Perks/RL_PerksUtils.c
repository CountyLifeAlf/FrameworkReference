class RL_PerksUtils
{
	static bool AreRequirementsMet(RL_PerkDefinition def, SCR_ChimeraCharacter character, int tierLevel)
	{
		if (!def || !character) return false;
		if (!IsAccessibleByFaction(def, character)) return false;

		RL_PerkTier tier = def.GetTier(tierLevel);
		if (!tier) return false;

		if (tierLevel == 1 && !AreCrossChainPrereqsMet(def, character))
			return false;

		if (tier.skillRequirements)
		{
			foreach (RL_PerkSkillRequirement req : tier.skillRequirements)
			{
				if (!req) continue;
				if (RL_SkillsUtils.GetPlayerSkillLevel(character, req.skillCategory) < req.requiredLevel)
					return false;
			}
		}

		return true;
	}

	static bool IsAccessibleByFaction(RL_PerkDefinition def, SCR_ChimeraCharacter character)
	{
		if (!def || !character) return false;

		switch (def.perkFaction)
		{
			case RL_PerkFaction.POLICE: return character.IsPolice();
			case RL_PerkFaction.EMS:    return character.IsMedic();
			case RL_PerkFaction.CIV:    return !character.IsPolice() && !character.IsMedic();
		}

		return true;
	}

	static string FactionIdToName(RL_PerkFaction faction)
	{
		switch (faction)
		{
			case RL_PerkFaction.ALL:    return "All";
			case RL_PerkFaction.CIV:    return "Civilian";
			case RL_PerkFaction.EMS:    return "EMS";
			case RL_PerkFaction.POLICE: return "Police";
		}
		return "All";
	}

	static bool AreCrossChainPrereqsMet(RL_PerkDefinition def, SCR_ChimeraCharacter character)
	{
		if (!def || !character) return false;
		if (!def.prerequisitePerks || def.prerequisitePerks.IsEmpty())
			return true;

		foreach (string raw : def.prerequisitePerks)
		{
			string requiredId;
			int requiredTier;
			if (!RL_PerkDefinition.ParsePrerequisite(raw, requiredId, requiredTier))
				continue;

			if (character.GetPerkTier(requiredId) < requiredTier)
				return false;
		}

		return true;
	}

	static int GetTier(SCR_ChimeraCharacter character, string perkId)
	{
		if (!character || character.IsDeleted() || perkId.IsEmpty())
			return 0;
		return character.GetActivePerkTier(perkId);
	}

	static float GetReductionMultiplier(SCR_ChimeraCharacter character, string perkId, array<float> reductionPerTier)
	{
		int tier = GetTier(character, perkId);
		if (tier < 1 || !reductionPerTier || tier > reductionPerTier.Count())
			return 1.0;
		float reduction = reductionPerTier[tier - 1];
		return Math.Clamp(1.0 - reduction, 0.05, 1.0);
	}

	static float GetBonusMultiplier(SCR_ChimeraCharacter character, string perkId, array<float> bonusPerTier)
	{
		int tier = GetTier(character, perkId);
		if (tier < 1 || !bonusPerTier || tier > bonusPerTier.Count())
			return 1.0;
		return 1.0 + bonusPerTier[tier - 1];
	}

	static float GetFlatBonus(SCR_ChimeraCharacter character, string perkId, array<float> bonusPerTier)
	{
		int tier = GetTier(character, perkId);
		if (tier < 1 || !bonusPerTier || tier > bonusPerTier.Count())
			return 0.0;
		return bonusPerTier[tier - 1];
	}

	static bool RollPerkChance(SCR_ChimeraCharacter character, string perkId, array<float> chancePerTier)
	{
		int tier = GetTier(character, perkId);
		if (tier < 1 || !chancePerTier || tier > chancePerTier.Count())
			return false;
		float chance = chancePerTier[tier - 1];
		if (chance <= 0.0) return false;
		return Math.RandomFloat01() <= chance;
	}

	static string CategoryIdToName(RL_PerkCategory category)
	{
		switch (category)
		{
			case RL_PerkCategory.GENERAL:   return "General";
			case RL_PerkCategory.GATHERING: return "Gathering";
			case RL_PerkCategory.CRAFTING:  return "Crafting";
			case RL_PerkCategory.CRIMINAL:  return "Criminal";
			case RL_PerkCategory.FITNESS:   return "Fitness";
			case RL_PerkCategory.POLICE:    return "Police";
			case RL_PerkCategory.MEDICAL:   return "Medical";
			case RL_PerkCategory.VEHICLE:   return "Vehicle";
		}
		return "General";
	}
}
