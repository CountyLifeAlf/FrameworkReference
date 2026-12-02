//! A crafting recipe as a rail card for the shared shop shell. id = recipe index in the
//! recipe config, prefab = output item, category = 1-based index into the station's
//! categories, donatorLevel = the recipe's required donator level.
class RL_CraftingShopItem : RL_BaseShopItem
{
	string m_sName;
}

// Crafting station on the shared shop shell (RL_ShopMenuBase): the station's categories
// as tabs, recipe cards (locked when unknown, skill-locked or above the donator level),
// output preview, ingredient and skill requirements, quantity and a timed craft. The
// client runs the craft timer and then asks the server to complete the craft; the server
// re-checks the station, recipe, skills, donator level and every ingredient
// (RpcAsk_CompleteCraft). Closing the menu or pressing back cancels a running timer.
class RL_CraftingMenuUI : RL_ShopMenuBase
{
	protected static const ResourceName CARD_LAYOUT = "{9675411B6ED75EA6}UI/Layouts/Shops/ItemShop_Card.layout";
	protected static const ResourceName REQUIREMENT_ROW_LAYOUT = "{91CF000000030000}UI/Layouts/Crafting/ListBox/RL_CraftingRequirementRow.layout";
	protected static const ResourceName SKILL_ICONS = "{F5A85B3176986520}UI/Imagesets/PhoneIcons/phoneAppIcons.imageset";
	// sRGB
	protected static const int COLOR_MET = 0xFF00D9FF;
	protected static const int COLOR_MISSING = 0xFFFF7366;
	protected static const int COLOR_MET_BG = 0x2E00D9FF;
	protected static const int COLOR_MISSING_BG = 0x2EFF7366;

	protected RL_CraftingStationComponent m_Station;
	protected ref array<string> m_aStationCategories = {};
	protected bool m_bSubscribedToCraft;

	// Widgets
	protected ItemPreviewWidget m_wItemPreview;
	protected ItemPreviewManagerEntity m_itemPreviewManager;
	protected PreviewRenderAttributes m_PreviewAttributes;
	protected TextWidget m_wOutputValue;
	protected TextWidget m_wTimeValue;
	protected TextWidget m_wXpValue;
	protected TextWidget m_wRecipeState;
	protected Widget m_wRequirementsScroll;
	protected Widget m_wIngredientsList;
	protected Widget m_wSkillsHeader;
	protected Widget m_wSkillsList;
	protected TextWidget m_wIngredientsSummary;
	protected TextWidget m_wSkillsSummary;
	protected TextWidget m_wTotalOutputValue;
	protected TextWidget m_wTotalTimeValue;
	protected TextWidget m_wTotalXpValue;
	protected SCR_EditBoxComponent m_wQuantityInput;
	protected SCR_InputButtonComponent m_wQuantityDownButton;
	protected SCR_InputButtonComponent m_wQuantityUpButton;
	protected Widget m_wProgressRoot;
	protected Widget m_wProgressTrack;
	protected SizeLayoutWidget m_wProgressFill;

	// Craft timer (client-side by design; the server validates everything else)
	protected bool m_bCrafting;
	protected float m_fCraftElapsed;
	protected float m_fCraftDuration;
	protected int m_iCraftRecipeIndex = -1;
	protected int m_iCraftQuantity;

	//------------------------------------------------------------------------------------------------
	// Lifecycle
	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (world) m_itemPreviewManager = world.GetItemPreviewManager();

		m_wItemPreview = ItemPreviewWidget.Cast(m_wRoot.FindAnyWidget("ItemPreview"));
		m_wOutputValue = TextWidget.Cast(m_wRoot.FindAnyWidget("outputValue"));
		m_wTimeValue = TextWidget.Cast(m_wRoot.FindAnyWidget("timeValue"));
		m_wXpValue = TextWidget.Cast(m_wRoot.FindAnyWidget("xpValue"));
		m_wRecipeState = TextWidget.Cast(m_wRoot.FindAnyWidget("recipeState"));
		m_wRequirementsScroll = m_wRoot.FindAnyWidget("RequirementsScroll");
		m_wIngredientsList = m_wRoot.FindAnyWidget("ingredientsList");
		m_wSkillsHeader = m_wRoot.FindAnyWidget("skillsHeader");
		m_wSkillsList = m_wRoot.FindAnyWidget("skillsList");
		m_wIngredientsSummary = TextWidget.Cast(m_wRoot.FindAnyWidget("ingredientsSummary"));
		m_wSkillsSummary = TextWidget.Cast(m_wRoot.FindAnyWidget("skillsSummary"));
		m_wTotalOutputValue = TextWidget.Cast(m_wRoot.FindAnyWidget("totalOutputValue"));
		m_wTotalTimeValue = TextWidget.Cast(m_wRoot.FindAnyWidget("totalTimeValue"));
		m_wTotalXpValue = TextWidget.Cast(m_wRoot.FindAnyWidget("totalXpValue"));
		m_wProgressRoot = m_wRoot.FindAnyWidget("CraftProgressSize");
		m_wProgressTrack = m_wRoot.FindAnyWidget("CraftProgressTrack");
		m_wProgressFill = SizeLayoutWidget.Cast(m_wRoot.FindAnyWidget("CraftProgressFillSize"));

		Widget quantityWidget = m_wRoot.FindAnyWidget("QuantityEditBox");
		if (quantityWidget) m_wQuantityInput = SCR_EditBoxComponent.Cast(quantityWidget.FindHandler(SCR_EditBoxComponent));
		if (m_wQuantityInput)
		{
			m_wQuantityInput.m_OnChanged.Insert(OnQuantityTextChanged);
			WatchTextEdit(m_wQuantityInput, true);
		}
		m_wQuantityDownButton = SCR_InputButtonComponent.GetInputButtonComponent("QuantityDownButton", m_wRoot);
		if (m_wQuantityDownButton) m_wQuantityDownButton.m_OnActivated.Insert(OnQuantityDown);
		m_wQuantityUpButton = SCR_InputButtonComponent.GetInputButtonComponent("QuantityUpButton", m_wRoot);
		if (m_wQuantityUpButton) m_wQuantityUpButton.m_OnActivated.Insert(OnQuantityUp);

		SetProgress(0);
		ShowSelection(null);
		SetPending(false);
		ApplyLayoutState();
	}

	override void OnMenuClose()
	{
		// A running timer belongs to this menu: closing it cancels the craft (nothing was sent).
		m_bCrafting = false;

		if (m_wQuantityInput)
		{
			m_wQuantityInput.m_OnChanged.Remove(OnQuantityTextChanged);
			WatchTextEdit(m_wQuantityInput, false);
		}
		if (m_wQuantityDownButton) m_wQuantityDownButton.m_OnActivated.Remove(OnQuantityDown);
		if (m_wQuantityUpButton) m_wQuantityUpButton.m_OnActivated.Remove(OnQuantityUp);
		UnsubscribeCraft();
		if (m_wIngredientsList) RemoveAllChildren(m_wIngredientsList);
		if (m_wSkillsList) RemoveAllChildren(m_wSkillsList);

		super.OnMenuClose();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (!m_bCrafting) return;

		m_fCraftElapsed += tDelta;
		if (m_fCraftElapsed >= m_fCraftDuration)
		{
			FinishCraftTimer();
			return;
		}
		SetProgress(m_fCraftElapsed / m_fCraftDuration);
		UpdatePendingText();
	}

	//! Called by RL_CraftingStationComponent right after opening the menu.
	void SetStation(IEntity stationEntity, IEntity user, RL_CraftingStationComponent station)
	{
		SetEntities(stationEntity, user);
		m_Station = station;
		if (!m_character || !m_Station)
		{
			SetStatus("This station is unavailable right now.");
			return;
		}

		if (!m_bSubscribedToCraft)
		{
			m_character.GetOnCraftResult().Insert(OnCraftResult);
			m_bSubscribedToCraft = true;
		}
		// Loads skills for the lock states; also refreshes the server's copy that gates crafting.
		m_character.FetchSkills();

		BuildRecipeCatalog();
		if (!m_shopData || m_shopData.IsEmpty())
		{
			SetStatus("This station has no recipes.");
			return;
		}
		ShowCatalog();
		if (m_wShopSubtitle)
			m_wShopSubtitle.SetText(string.Format("%1 RECIPES  -  %2 CATEGORIES", m_shopData.Count(), m_aTabCategories.Count()));
	}

	protected void UnsubscribeCraft()
	{
		if (!m_bSubscribedToCraft) return;
		m_bSubscribedToCraft = false;
		if (m_character) m_character.GetOnCraftResult().Remove(OnCraftResult);
	}

	//! One card per recipe this station offers (same rule the server applies).
	protected void BuildRecipeCatalog()
	{
		m_shopData = {};
		m_aStationCategories.Clear();
		array<string> categories = m_Station.GetAvailableCategories();
		if (categories) m_aStationCategories.Copy(categories);

		RL_CraftingRecipeList recipeList = SCR_ChimeraCharacter.GetCraftingRecipeList();
		if (!recipeList || !recipeList.Recipes) return;

		foreach (int index, RL_CraftingRecipe recipe : recipeList.Recipes)
		{
			if (!recipe || recipe.outputItem.IsEmpty() || !m_Station.OffersRecipe(recipe)) continue;

			RL_CraftingShopItem item = new RL_CraftingShopItem();
			item.id = index;
			item.prefab = recipe.outputItem;
			item.price = 0;
			item.category = m_aStationCategories.Find(recipe.category) + 1;
			item.donatorLevel = recipe.requiredDonatorLevel;
			item.m_sName = recipe.name;
			m_shopData.Insert(item);
		}
	}

	// Recipes come from config, not the backend shop loader.
	override void FillShop()
	{
	}

	//------------------------------------------------------------------------------------------------
	// Shop hooks
	//------------------------------------------------------------------------------------------------
	override protected ResourceName GetCardLayout()
	{
		return CARD_LAYOUT;
	}

	override protected ItemPreviewManagerEntity GetCardPreviewManager()
	{
		return m_itemPreviewManager;
	}

	override protected string GetShopTitle()
	{
		if (!m_Station) return "CRAFTING";
		string title = m_Station.GetCraftingTableType();
		title.ToUpper();
		return title;
	}

	override protected string GetCategoryLabel(int categoryId)
	{
		if (categoryId < 1 || categoryId > m_aStationCategories.Count()) return "OTHER";
		string label = m_aStationCategories[categoryId - 1];
		label.ToUpper();
		return label;
	}

	override protected string GetItemName(RL_BaseShopItem item)
	{
		RL_CraftingShopItem craftItem = RL_CraftingShopItem.Cast(item);
		if (craftItem && !craftItem.m_sName.IsEmpty()) return craftItem.m_sName;
		return super.GetItemName(item);
	}

	override protected string GetCardPriceText(RL_BaseShopItem item)
	{
		RL_CraftingRecipe recipe = GetRecipe(item);
		if (!recipe) return "-";
		return string.Format("MAKES x%1", recipe.outputQuantity);
	}

	override protected bool IsCardLocked(RL_BaseShopItem item)
	{
		return GetLockLabel(GetRecipe(item)) != string.Empty;
	}

	override protected string GetGunBannerText(RL_BaseShopItem item)
	{
		RL_CraftingRecipe recipe = GetRecipe(item);
		if (!recipe || RL_CraftingAccess.IsDonatorLocked(m_character, recipe)) return string.Empty;
		if (RL_CraftingAccess.IsRecipeUnknown(m_character, recipe)) return "UNKNOWN RECIPE";

		array<RL_CraftingSkillRequirement> missing = {};
		RL_CraftingAccess.GetMissingSkills(m_character, recipe, missing);
		if (missing.IsEmpty()) return string.Empty;
		string skillName = RL_SkillsUtils.CategoryIdToName(missing[0].skillCategory);
		skillName.ToUpper();
		return string.Format("NEEDS %1 %2", skillName, missing[0].skillLevel);
	}

	override protected bool IsBrowsingFrozen()
	{
		return m_bCrafting || m_bTxnPending;
	}

	override protected bool HandleBackOverride()
	{
		if (!m_bCrafting) return false;
		CancelCraft();
		RL_Utils.Notify("Crafting cancelled.", "CRAFTING", 3, RL_NotificationType.WARNING);
		return true;
	}

	//! Browsing stays visible while crafting; frozen only blocks changing the selection.
	override protected void ApplyLayoutState()
	{
		super.ApplyLayoutState();
		bool visible = !m_bInspecting;
		if (m_wDetailsPanel) m_wDetailsPanel.SetVisible(visible);
		if (m_wItemRail) m_wItemRail.SetVisible(visible);
		if (m_wSearchGroup) m_wSearchGroup.SetVisible(visible);
		if (m_wProgressRoot) m_wProgressRoot.SetVisible(visible && (m_bCrafting || m_bTxnPending));
	}

	override protected void OnPreviewInput(float timeSlice)
	{
		if (m_PreviewInput && m_PreviewAttributes && m_PreviewInput.Update(timeSlice, m_PreviewAttributes, m_bInspecting))
			RefreshPreviewWidget();
	}

	override protected void OnAccountUpdated()
	{
		super.OnAccountUpdated();
		// Skills or known recipes changed: refresh lock states and requirements.
		RefreshCardStates();
		ApplyDonatorSelection(m_SelectedItem);
		RefreshDetails();
	}

	//------------------------------------------------------------------------------------------------
	// Recipe state
	//------------------------------------------------------------------------------------------------
	protected RL_CraftingRecipe GetRecipe(RL_BaseShopItem item)
	{
		if (!item) return null;
		RL_CraftingRecipeList recipeList = SCR_ChimeraCharacter.GetCraftingRecipeList();
		if (!recipeList || !recipeList.Recipes || !recipeList.Recipes.IsIndexValid(item.GetId())) return null;
		return recipeList.Recipes[item.GetId()];
	}

	//! Why the recipe can't be crafted yet, or empty when it can (ingredients aside).
	protected string GetLockLabel(RL_CraftingRecipe recipe)
	{
		if (!recipe) return "UNAVAILABLE";
		if (RL_CraftingAccess.IsDonatorLocked(m_character, recipe)) return "DONATOR LOCKED";
		if (RL_CraftingAccess.IsRecipeUnknown(m_character, recipe)) return "RECIPE UNKNOWN";
		array<RL_CraftingSkillRequirement> missing = {};
		RL_CraftingAccess.GetMissingSkills(m_character, recipe, missing);
		if (!missing.IsEmpty()) return "SKILL LOCKED";
		return string.Empty;
	}

	protected void RefreshCardStates()
	{
		foreach (int i, RL_ItemShopCardComponent card : m_aCards)
		{
			if (i >= m_aRailItems.Count()) break;
			card.SetDonator(m_aRailItems[i].IsDonatorItem(), IsCardLocked(m_aRailItems[i]));
			card.SetGunBanner(GetGunBannerText(m_aRailItems[i]));
		}
	}

	protected int GetCraftSeconds(RL_CraftingRecipe recipe)
	{
		if (!recipe) return 0;
		float multiplier = RL_PerksUtils.GetReductionMultiplier(m_character, "FASTER_CRAFTING", {0.10});
		return Math.Round(recipe.craftingTime * multiplier);
	}

	//------------------------------------------------------------------------------------------------
	// Selection, requirements and preview
	//------------------------------------------------------------------------------------------------
	override protected void ShowSelection(RL_BaseShopItem item)
	{
		super.ShowSelection(item);
		ShowPreview(item);
		RefreshDetails();
	}

	//! Stats, lock state, requirements and totals for the selected recipe (keeps the preview).
	protected void RefreshDetails()
	{
		RL_CraftingRecipe recipe = GetRecipe(m_SelectedItem);
		if (!recipe)
		{
			SetText(m_wOutputValue, "-");
			SetText(m_wTimeValue, "-");
			SetText(m_wXpValue, "-");
			SetRecipeState(string.Empty);
			if (m_wRequirementsScroll) m_wRequirementsScroll.SetVisible(false);
			RefreshTotals();
			UpdateActionButtons();
			return;
		}

		SetText(m_wOutputValue, string.Format("x%1", recipe.outputQuantity));
		SetText(m_wTimeValue, string.Format("%1s", GetCraftSeconds(recipe)));
		SetText(m_wXpValue, string.Format("+%1", recipe.xpGain));

		// Unknown recipes keep their ingredients secret until discovered.
		bool unknown = RL_CraftingAccess.IsRecipeUnknown(m_character, recipe) && !RL_CraftingAccess.IsDonatorLocked(m_character, recipe);
		if (unknown) SetRecipeState("UNKNOWN RECIPE - DISCOVER TO CRAFT");
		else SetRecipeState(GetMissingSkillsText(recipe));
		if (m_wRequirementsScroll) m_wRequirementsScroll.SetVisible(!unknown);

		RefreshRequirements();
		RefreshTotals();
		UpdateActionButtons();
	}

	protected string GetMissingSkillsText(RL_CraftingRecipe recipe)
	{
		array<RL_CraftingSkillRequirement> missing = {};
		RL_CraftingAccess.GetMissingSkills(m_character, recipe, missing);
		if (missing.IsEmpty()) return string.Empty;

		string text = "NEEDS ";
		foreach (int i, RL_CraftingSkillRequirement requirement : missing)
		{
			string skillName = RL_SkillsUtils.CategoryIdToName(requirement.skillCategory);
			skillName.ToUpper();
			if (i > 0) text += ", ";
			text += string.Format("%1 LEVEL %2", skillName, requirement.skillLevel);
		}
		return text;
	}

	protected void SetRecipeState(string text)
	{
		if (!m_wRecipeState) return;
		m_wRecipeState.SetText(text);
		m_wRecipeState.SetVisible(!text.IsEmpty());
	}

	//! Ingredient rows (have/need for the chosen quantity) and skill rows.
	protected void RefreshRequirements()
	{
		if (m_wIngredientsList) RemoveAllChildren(m_wIngredientsList);
		if (m_wSkillsList) RemoveAllChildren(m_wSkillsList);

		RL_CraftingRecipe recipe = GetRecipe(m_SelectedItem);
		if (!recipe) return;

		int quantity = GetQuantitySafe();
		int ingredientsMet, ingredientCount;
		if (recipe.ingredients)
		{
			foreach (RL_CraftingIngredient ingredient : recipe.ingredients)
			{
				if (!ingredient) continue;
				int needed = ingredient.GetQuantity() * quantity;
				int have = Math.Max(0, RL_InventoryUtils.GetAmount(m_character, ingredient.GetPrefab(), true));
				bool met = have >= needed;
				if (met) ingredientsMet++;
				ingredientCount++;
				AddRequirementRow(m_wIngredientsList, ingredient.GetName(), string.Format("%1/%2", have, needed), met, ingredient.GetPrefab(), string.Empty);
			}
		}
		SetSummary(m_wIngredientsSummary, ingredientsMet, ingredientCount);

		int skillsMet, skillCount;
		if (recipe.skills)
		{
			foreach (RL_CraftingSkillRequirement requirement : recipe.skills)
			{
				if (!requirement) continue;
				int level = RL_SkillsUtils.GetPlayerSkillLevel(m_character, requirement.skillCategory);
				bool met = level >= requirement.skillLevel;
				if (met) skillsMet++;
				skillCount++;
				string label = string.Format("%1 Skill", RL_SkillsUtils.CategoryIdToName(requirement.skillCategory));
				AddRequirementRow(m_wSkillsList, label, string.Format("Lvl %1/%2", level, requirement.skillLevel), met, ResourceName.Empty, RL_SkillsUtils.GetSkillCategoryIcon(requirement.skillCategory));
			}
		}
		SetSummary(m_wSkillsSummary, skillsMet, skillCount);
		if (m_wSkillsHeader) m_wSkillsHeader.SetVisible(skillCount > 0);
		if (m_wSkillsList) m_wSkillsList.SetVisible(skillCount > 0);
	}

	protected void AddRequirementRow(Widget list, string label, string count, bool met, ResourceName prefab, string skillIcon)
	{
		if (!list) return;
		Widget row = GetGame().GetWorkspace().CreateWidgets(REQUIREMENT_ROW_LAYOUT, list);
		if (!row) return;

		ItemPreviewWidget preview = ItemPreviewWidget.Cast(row.FindAnyWidget("reqIcoPreview"));
		ImageWidget skillImage = ImageWidget.Cast(row.FindAnyWidget("reqIcoSkill"));
		if (preview)
		{
			preview.SetVisible(!prefab.IsEmpty());
			if (!prefab.IsEmpty() && m_itemPreviewManager) m_itemPreviewManager.SetPreviewItemFromPrefab(preview, prefab);
		}
		if (skillImage)
		{
			skillImage.SetVisible(!skillIcon.IsEmpty());
			if (!skillIcon.IsEmpty() && !skillImage.LoadImageFromSet(0, SKILL_ICONS, skillIcon))
				Print("[RL_CraftingMenuUI] Missing skill icon " + skillIcon, LogLevel.WARNING);
		}

		TextWidget labelText = TextWidget.Cast(row.FindAnyWidget("reqText"));
		if (labelText) labelText.SetText(label);
		TextWidget countText = TextWidget.Cast(row.FindAnyWidget("reqCountText"));
		if (countText) countText.SetText(count);

		int accent = COLOR_MISSING;
		int background = COLOR_MISSING_BG;
		if (met)
		{
			accent = COLOR_MET;
			background = COLOR_MET_BG;
		}
		Widget countBg = row.FindAnyWidget("reqCountBg");
		if (countBg) countBg.SetColor(Color.FromIntSRGB(background));
		Widget countAccent = row.FindAnyWidget("reqCountAccent");
		if (countAccent) countAccent.SetColor(Color.FromIntSRGB(accent));
		if (countText) countText.SetColor(Color.FromIntSRGB(accent));
	}

	protected void SetSummary(TextWidget summary, int met, int total)
	{
		if (!summary) return;
		if (total <= 0) summary.SetText(string.Empty);
		else summary.SetText(string.Format("%1 OF %2 MET", met, total));
		if (total > 0 && met < total) summary.SetColor(Color.FromIntSRGB(COLOR_MISSING));
		else summary.SetColor(Color.FromIntSRGB(COLOR_MET));
	}

	protected bool AreIngredientsMet(RL_CraftingRecipe recipe, int quantity)
	{
		array<ResourceName> prefabs = {};
		array<int> amounts = {};
		if (!RL_CraftingAccess.GetIngredientTotals(recipe, quantity, prefabs, amounts)) return false;
		foreach (int i, ResourceName prefab : prefabs)
		{
			if (RL_InventoryUtils.GetAmount(m_character, prefab, true) < amounts[i]) return false;
		}
		return true;
	}

	protected void RefreshTotals()
	{
		RL_CraftingRecipe recipe = GetRecipe(m_SelectedItem);
		if (!recipe)
		{
			SetText(m_wTotalOutputValue, "-");
			SetText(m_wTotalTimeValue, "-");
			SetText(m_wTotalXpValue, "-");
			return;
		}
		int quantity = GetQuantitySafe();
		SetText(m_wTotalOutputValue, string.Format("x%1", recipe.outputQuantity * quantity));
		SetText(m_wTotalTimeValue, string.Format("%1s", GetCraftSeconds(recipe) * quantity));
		SetText(m_wTotalXpValue, string.Format("+%1", recipe.xpGain * quantity));
	}

	protected void ShowPreview(RL_BaseShopItem item)
	{
		if (m_PreviewInput) m_PreviewInput.Reset(null);
		m_PreviewAttributes = null;
		if (m_wItemPreview) m_wItemPreview.SetVisible(item != null);
		if (!item || !m_itemPreviewManager || !m_wItemPreview || item.GetPrefab().IsEmpty()) return;

		m_PreviewAttributes = FindPreviewAttributes(m_itemPreviewManager.ResolvePreviewEntityForPrefab(item.GetPrefab()));
		if (m_PreviewInput) m_PreviewInput.Reset(m_PreviewAttributes);
		m_itemPreviewManager.SetPreviewItemFromPrefab(m_wItemPreview, item.GetPrefab(), m_PreviewAttributes);
	}

	protected void RefreshPreviewWidget()
	{
		if (!m_itemPreviewManager || !m_wItemPreview || !m_SelectedItem) return;
		m_itemPreviewManager.SetPreviewItemFromPrefab(m_wItemPreview, m_SelectedItem.GetPrefab(), m_PreviewAttributes, true);
	}

	protected PreviewRenderAttributes FindPreviewAttributes(IEntity entity)
	{
		if (!entity) return null;
		InventoryItemComponent itemComp = InventoryItemComponent.Cast(entity.FindComponent(InventoryItemComponent));
		if (!itemComp) return null;
		ItemAttributeCollection collection = itemComp.GetAttributes();
		if (!collection) return null;
		return PreviewRenderAttributes.Cast(collection.FindAttribute(PreviewRenderAttributes));
	}

	//------------------------------------------------------------------------------------------------
	// Quantity
	//------------------------------------------------------------------------------------------------
	protected void OnQuantityUp(SCR_InputButtonComponent btn)
	{
		if (IsBrowsingFrozen()) return;
		SetQuantity(GetQuantitySafe() + 1);
	}

	protected void OnQuantityDown(SCR_InputButtonComponent btn)
	{
		if (IsBrowsingFrozen()) return;
		SetQuantity(GetQuantitySafe() - 1);
	}

	// Signature of SCR_EditBoxComponent.m_OnChanged: (SCR_EditBoxComponent comp, string text)
	protected void OnQuantityTextChanged(SCR_EditBoxComponent editBox, string text)
	{
		RefreshRequirements();
		RefreshTotals();
		UpdateActionButtons();
	}

	protected void SetQuantity(int quantity)
	{
		quantity = Math.ClampInt(quantity, 1, SCR_ChimeraCharacter.CRAFTING_MAX_QUANTITY);
		if (m_wQuantityInput) m_wQuantityInput.SetValue(quantity.ToString());
		RefreshRequirements();
		RefreshTotals();
		UpdateActionButtons();
	}

	protected int GetQuantitySafe()
	{
		if (!m_wQuantityInput) return 1;
		return Math.ClampInt(m_wQuantityInput.GetValue().ToInt(), 1, SCR_ChimeraCharacter.CRAFTING_MAX_QUANTITY);
	}

	//------------------------------------------------------------------------------------------------
	// Crafting
	//------------------------------------------------------------------------------------------------
	//! Top-bar slot shows the crafting level instead of cash.
	override protected void UpdatePlayerCash()
	{
		if (!m_character) return;
		int level = RL_SkillsUtils.GetPlayerSkillLevel(m_character, RL_SkillsCategory.CRAFTING);
		SetText(m_wPlayerCashValue, string.Format("LEVEL %1", level));
	}

	override protected void UpdateActionButtons()
	{
		if (!m_buyButton) return;
		RL_CraftingRecipe recipe = GetRecipe(m_SelectedItem);
		string label = "Craft - Hold";
		bool enabled = false;
		if (m_bCrafting || m_bTxnPending)
		{
			label = "Crafting...";
		}
		else if (recipe)
		{
			string lockLabel = GetLockLabel(recipe);
			if (!lockLabel.IsEmpty()) label = lockLabel;
			else if (!AreIngredientsMet(recipe, GetQuantitySafe())) label = "Missing Ingredients";
			else
			{
				label = string.Format("Craft %1s - Hold", GetCraftSeconds(recipe) * GetQuantitySafe());
				enabled = true;
			}
		}
		m_buyButton.SetLabel(label);
		m_buyButton.SetEnabled(enabled);

		bool idle = !m_bCrafting && !m_bTxnPending;
		if (m_wQuantityDownButton) m_wQuantityDownButton.SetEnabled(idle);
		if (m_wQuantityUpButton) m_wQuantityUpButton.SetEnabled(idle);
	}

	override protected void UpdatePendingText()
	{
		if (!m_wPendingText) return;
		m_wPendingText.SetVisible(m_bCrafting || m_bTxnPending);
		TextWidget pendingText = TextWidget.Cast(m_wPendingText);
		if (!pendingText) return;
		if (m_bTxnPending) pendingText.SetText("Finishing...");
		else if (m_bCrafting)
		{
			int remaining = Math.Ceil(Math.Max(0, m_fCraftDuration - m_fCraftElapsed));
			pendingText.SetText(string.Format("Crafting...  %1s left", remaining));
		}
	}

	override protected void OnPurchase(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bCrafting || m_bTxnPending || m_character.IsSpamming()) return;

		RL_CraftingRecipe recipe = GetRecipe(m_SelectedItem);
		if (!recipe) return;
		if (RejectIfLocked(m_SelectedItem)) return;

		string lockLabel = GetLockLabel(recipe);
		if (!lockLabel.IsEmpty())
		{
			RL_Utils.Notify("You can't craft this yet.", "CRAFTING", 5, RL_NotificationType.ERROR);
			return;
		}

		int quantity = GetQuantitySafe();
		if (!AreIngredientsMet(recipe, quantity))
		{
			RL_Utils.Notify("You do not have the required items", "CRAFTING", 5, RL_NotificationType.ERROR);
			return;
		}

		m_iCraftRecipeIndex = m_SelectedItem.GetId();
		m_iCraftQuantity = quantity;
		m_fCraftDuration = GetCraftSeconds(recipe) * quantity;
		m_fCraftElapsed = 0;
		m_bCrafting = true;
		SetProgress(0);
		ApplyLayoutState();
		UpdatePendingText();

		if (m_fCraftDuration <= 0) FinishCraftTimer();
	}

	protected void FinishCraftTimer()
	{
		if (!m_bCrafting) return;
		m_bCrafting = false;
		SetProgress(1);
		if (!m_character || m_character.IsDeleted())
		{
			ApplyLayoutState();
			return;
		}

		SetPending(true);
		ApplyLayoutState();
		m_character.AskCompleteCraft(m_iCraftRecipeIndex, m_iCraftQuantity);
	}

	protected void CancelCraft()
	{
		m_bCrafting = false;
		SetProgress(0);
		ApplyLayoutState();
		UpdatePendingText();
		UpdateActionButtons();
	}

	protected void OnCraftResult(bool success)
	{
		SetPending(false);
		SetProgress(0);
		ApplyLayoutState();
		if (success) PlayShopSound("SOUND_ATMBEEP");
		// Skills and XP changed on the server; refetch (also refreshes the lock states).
		if (m_character && !m_character.IsDeleted()) m_character.FetchSkills();
		RefreshDetails();
	}

	override protected void OnPendingTimeout()
	{
		if (!m_bTxnPending) return;
		SetPending(false);
		ApplyLayoutState();
	}

	protected void SetProgress(float fraction)
	{
		if (!m_wProgressFill || !m_wProgressTrack) return;
		float width, height;
		m_wProgressTrack.GetScreenSize(width, height);
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (workspace) width = workspace.DPIUnscale(width);
		m_wProgressFill.SetWidthOverride(width * Math.Clamp(fraction, 0, 1));
	}
}
