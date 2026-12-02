// Crafting: the client runs the craft timer, then asks the server to complete the craft.
// The server derives everything else itself: a usable station within reach that offers
// the recipe, donator level, known recipe, skill levels, quantity bounds and every
// ingredient (checked in full before anything is removed), then swaps them for the output.
modded class SCR_ChimeraCharacter
{
	static const ResourceName CRAFTING_RECIPES_CONFIG = "{8E0737055689D2D4}Configs/Crafting/Recipes/RL_CraftingRecipes.conf";
	static const int CRAFTING_MAX_QUANTITY = 99;

	protected static ref RL_CraftingRecipeList s_CraftingRecipeList;

	// Client: (bool success) for the open crafting menu.
	protected ref ScriptInvoker m_OnCraftResult;

	static RL_CraftingRecipeList GetCraftingRecipeList()
	{
		if (!s_CraftingRecipeList) s_CraftingRecipeList = SCR_ConfigHelperT<RL_CraftingRecipeList>.GetConfigObject(CRAFTING_RECIPES_CONFIG);
		return s_CraftingRecipeList;
	}

	ScriptInvoker GetOnCraftResult()
	{
		if (!m_OnCraftResult) m_OnCraftResult = new ScriptInvoker();
		return m_OnCraftResult;
	}

	void AskCompleteCraft(int recipeIndex, int quantity)
	{
		if (IsDeleted()) return;
		if (quantity < 1 || quantity > CRAFTING_MAX_QUANTITY) return;
		Rpc(RpcAsk_CompleteCraft, recipeIndex, quantity);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CompleteCraft(int recipeIndex, int quantity)
	{
		RL_Utils.LogRpcAsk("RpcAsk_CompleteCraft", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		string reason;
		bool success = ServerCompleteCraft(recipeIndex, quantity, reason);
		if (!success && !reason.IsEmpty()) Notify(reason, "CRAFTING", 5, RL_NotificationType.ERROR);
		Rpc(RpcDo_CraftResult, success);
	}

	protected bool ServerCompleteCraft(int recipeIndex, int quantity, out string reason)
	{
		reason = string.Empty;
		string characterId = GetCharacterId();
		if (characterId.IsEmpty() || characterId == "-1") return false;
		if (quantity < 1 || quantity > CRAFTING_MAX_QUANTITY) return false;
		if (!RL_CraftingAccess.IsCharacterAbleToCraft(this, reason)) return false;

		RL_CraftingRecipeList recipeList = GetCraftingRecipeList();
		if (!recipeList || !recipeList.Recipes || !recipeList.Recipes.IsIndexValid(recipeIndex)) return false;
		RL_CraftingRecipe recipe = recipeList.Recipes[recipeIndex];
		if (!recipe || recipe.outputItem.IsEmpty() || recipe.outputQuantity < 1 || recipe.outputQuantity > int.MAX / quantity)
		{
			Print(string.Format("[RL_CraftingCharacter] Misconfigured recipe index=%1", recipeIndex), LogLevel.WARNING);
			return false;
		}

		IEntity stationEntity;
		if (!RL_CraftingAccess.FindStationForRecipe(this, recipe, stationEntity, reason)) return false;
		if (!RL_CraftingAccess.MeetsRecipeRequirements(this, recipe, reason)) return false;

		array<ResourceName> prefabs = {};
		array<int> amounts = {};
		if (!RL_CraftingAccess.GetIngredientTotals(recipe, quantity, prefabs, amounts))
		{
			Print(string.Format("[RL_CraftingCharacter] Misconfigured ingredients recipe index=%1", recipeIndex), LogLevel.WARNING);
			reason = "This recipe can't be crafted right now.";
			return false;
		}

		// Check every ingredient before removing any, so a short one never eats the others.
		foreach (int i, ResourceName prefab : prefabs)
		{
			if (RL_InventoryUtils.GetAmount(this, prefab, true) < amounts[i])
			{
				reason = "You do not have the required items";
				return false;
			}
		}

		array<int> removed = {};
		bool allRemoved = true;
		foreach (int i, ResourceName prefab : prefabs)
		{
			int amountRemoved = RL_InventoryUtils.RemoveAmount(this, prefab, amounts[i], "crafting", true);
			removed.Insert(amountRemoved);
			if (amountRemoved < amounts[i])
			{
				allRemoved = false;
				break;
			}
		}
		if (!allRemoved)
		{
			foreach (int i, int amountRemoved : removed)
			{
				if (amountRemoved > 0) RL_InventoryUtils.AddAmount(this, prefabs[i], amountRemoved, true, "crafting_refund", characterId.ToInt());
			}
			reason = "Could not remove required ingredients from inventory";
			return false;
		}

		int totalOutputQuantity = recipe.outputQuantity * quantity;
		array<string> addedItemEpfIds;
		int amountAdded = RL_InventoryUtils.AddAmountWithEpfIds(this, recipe.outputItem, totalOutputQuantity, addedItemEpfIds, true, "crafting", characterId.ToInt());

		ServerAddSkillXpWithCharacterXp((int)RL_SkillsCategory.CRAFTING, recipe.xpGain * quantity, 0);

		string quantityText = string.Empty;
		if (amountAdded > 1) quantityText = string.Format(" (x%1)", amountAdded);
		Notify(string.Format("Items Crafted%1", quantityText), "CRAFTING", 5, RL_NotificationType.SUCCESS);

		string tableType;
		RL_CraftingStationComponent station = RL_Comp<RL_CraftingStationComponent>.Find(stationEntity);
		if (station) tableType = station.GetCraftingTableType();

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("characterId", characterId);
		jsonData.WriteValue("characterName", GetCharacterName());
		jsonData.WriteValue("craftingTableType", tableType);
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("outputItem", EPF_Utils.GetPrefabGUID(recipe.outputItem));
		jsonData.WriteValue("outputQuantity", totalOutputQuantity);
		jsonData.WriteValue("epf_ids", RL_Utils.ArrayToString(addedItemEpfIds));
		PlayerLog("Crafting Log", jsonData.SaveToString());
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CraftResult(bool success)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		if (m_OnCraftResult) m_OnCraftResult.Invoke(success);
	}
}
