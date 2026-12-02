// Shared crafting rules. The client menu uses them to show lock states; the server
// re-runs them on every craft request (RpcAsk_CompleteCraft) and never trusts the client.
class RL_CraftingAccess
{
	//! Reach to a station's origin, plus tolerance for movement and replication delay
	//! (the menu closes itself beyond RL_ShopMenuBase.SHOP_CLOSE_DISTANCE, also 6 m).
	static const float STATION_MAX_DISTANCE = 6.0;

	//! Same ownership rules as RL_UseCraftingStation: apartment and public benches are
	//! open, house benches need the house owner, placed benches need their owner.
	static bool CanUseStation(SCR_ChimeraCharacter character, IEntity stationEntity, RL_CraftingStationComponent station, out string reason)
	{
		reason = string.Empty;
		if (!character || !stationEntity || !station) return false;

		IEntity parent = stationEntity.GetParent();
		if (parent && RL_Comp<RL_ApartmentComponent>.Find(parent)) return true;

		RL_HouseComponent house;
		if (parent) house = RL_Comp<RL_HouseComponent>.Find(parent);
		if (house)
		{
			if (!house.IsOwned())
			{
				reason = "House is not owned";
				return false;
			}
			if (!house.IsPlayerOwner(character.GetCharacterId().ToInt()))
			{
				reason = "You are not the owner of this house";
				return false;
			}
			return true;
		}

		RL_PickupComponent pickup = RL_Comp<RL_PickupComponent>.Find(stationEntity);
		if (pickup)
		{
			if (pickup.GetOwnerUid() != character.GetCharacterId())
			{
				reason = "You are not the owner of this crafting station";
				return false;
			}
			return true;
		}

		if (station.IsPublicCraftingBench()) return true;

		reason = "House, apartment, or pickup component not found";
		return false;
	}

	//! Server: an authorized station within reach that offers this recipe.
	static bool FindStationForRecipe(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe, out IEntity stationEntity, out string reason)
	{
		stationEntity = null;
		reason = string.Empty;
		if (!character || !recipe) return false;

		RL_CraftingStationQuery query = new RL_CraftingStationQuery(character, recipe, STATION_MAX_DISTANCE);
		if (query.Run())
		{
			stationEntity = query.m_FoundStation;
			return true;
		}

		reason = query.m_sDenyReason;
		if (reason.IsEmpty()) reason = "You need to be at a crafting station.";
		return false;
	}

	static bool IsCharacterAbleToCraft(SCR_ChimeraCharacter character, out string reason)
	{
		reason = string.Empty;
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE || RL_MedicalUtils.IsWaitingForCpr(character))
		{
			reason = "You can't craft right now.";
			return false;
		}
		if (character.IsRestrained())
		{
			reason = "You can't craft while restrained.";
			return false;
		}
		if (character.IsInVehicle())
		{
			reason = "You can't craft from a vehicle.";
			return false;
		}
		return true;
	}

	static bool IsDonatorLocked(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe)
	{
		if (!recipe || recipe.requiredDonatorLevel <= 0) return false;
		if (!character) return true;
		return character.GetDonatorLevel() < recipe.requiredDonatorLevel;
	}

	static bool IsRecipeUnknown(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe)
	{
		if (!recipe || recipe.recipeId == -1) return false;
		if (!character) return true;
		return !character.HasRecipe(recipe.recipeId.ToString());
	}

	//! Skill requirements the character doesn't meet yet (uses the character's loaded skills).
	static void GetMissingSkills(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe, notnull array<RL_CraftingSkillRequirement> missing)
	{
		missing.Clear();
		if (!recipe || !recipe.skills) return;

		foreach (RL_CraftingSkillRequirement requirement : recipe.skills)
		{
			if (!requirement) continue;
			if (RL_SkillsUtils.GetPlayerSkillLevel(character, requirement.skillCategory) < requirement.skillLevel)
				missing.Insert(requirement);
		}
	}

	//! Server: donator level, known recipe and skill levels.
	static bool MeetsRecipeRequirements(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe, out string reason)
	{
		reason = string.Empty;
		if (IsDonatorLocked(character, recipe))
		{
			reason = string.Format("Donator Level %1 required.", recipe.requiredDonatorLevel);
			return false;
		}
		if (IsRecipeUnknown(character, recipe))
		{
			reason = string.Format("You do not know the recipe: %1", recipe.recipeName);
			return false;
		}

		array<RL_CraftingSkillRequirement> missing = {};
		GetMissingSkills(character, recipe, missing);
		if (missing.IsEmpty()) return true;

		// The server learns skills when the client fetches them (the menu does on open).
		if (!character.GetAllSkills())
			reason = "Your skills are still loading, try again in a moment.";
		else
			reason = string.Format("Requires %1 level %2.", RL_SkillsUtils.CategoryIdToName(missing[0].skillCategory), missing[0].skillLevel);
		return false;
	}

	//! Ingredient amounts for a quantity, summed per prefab. False for a misconfigured
	//! recipe (empty prefab, quantity below 1) or an amount that would overflow.
	static bool GetIngredientTotals(RL_CraftingRecipe recipe, int quantity, notnull array<ResourceName> prefabs, notnull array<int> amounts)
	{
		prefabs.Clear();
		amounts.Clear();
		if (!recipe || !recipe.ingredients || quantity < 1) return false;

		foreach (RL_CraftingIngredient ingredient : recipe.ingredients)
		{
			if (!ingredient) continue;
			ResourceName prefab = ingredient.GetPrefab();
			int perCraft = ingredient.GetQuantity();
			if (prefab.IsEmpty() || perCraft < 1 || perCraft > int.MAX / quantity) return false;

			int amount = perCraft * quantity;
			int index = prefabs.Find(prefab);
			if (index == -1)
			{
				prefabs.Insert(prefab);
				amounts.Insert(amount);
				continue;
			}
			if (amounts[index] > int.MAX - amount) return false;
			amounts[index] = amounts[index] + amount;
		}
		return true;
	}
}

class RL_CraftingStationQuery
{
	protected SCR_ChimeraCharacter m_Character;
	protected RL_CraftingRecipe m_Recipe;
	protected vector m_vOrigin;
	protected float m_fMaxDistance;

	IEntity m_FoundStation;
	string m_sDenyReason;

	void RL_CraftingStationQuery(SCR_ChimeraCharacter character, RL_CraftingRecipe recipe, float maxDistance)
	{
		m_Character = character;
		m_Recipe = recipe;
		m_vOrigin = character.GetOrigin();
		m_fMaxDistance = maxDistance;
	}

	bool Run()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return false;
		world.QueryEntitiesBySphere(m_vOrigin, m_fMaxDistance, OnEntityFound);
		return m_FoundStation != null;
	}

	// Returns false to stop the query once a usable station is found.
	protected bool OnEntityFound(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return true;
		RL_CraftingStationComponent station = RL_CraftingStationComponent.Cast(entity.FindComponent(RL_CraftingStationComponent));
		if (!station || !station.HasValidSettings()) return true;
		if (vector.DistanceSq(entity.GetOrigin(), m_vOrigin) > m_fMaxDistance * m_fMaxDistance) return true;

		if (!station.OffersRecipe(m_Recipe))
		{
			if (m_sDenyReason.IsEmpty()) m_sDenyReason = "This station can't craft that.";
			return true;
		}

		string reason;
		if (!RL_CraftingAccess.CanUseStation(m_Character, entity, station, reason))
		{
			m_sDenyReason = reason;
			return true;
		}

		m_FoundStation = entity;
		return false;
	}
}
