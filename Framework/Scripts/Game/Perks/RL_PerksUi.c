class RL_PerksUi : ChimeraMenuBase
{
	protected const string PERK_ICONS_IMAGESET = "{F5A85B3176986520}UI/Imagesets/PhoneIcons/phoneAppIcons.imageset";
	protected const string DEFAULT_PERK_ICON = "PERKS";

	protected const ResourceName SKILL_ROW_LAYOUT = "{91AA000000000100}UI/Layouts/Perks/SkillRow.layout";
	protected const ResourceName CHARACTER_HERO_LAYOUT = "{91AA000000000700}UI/Layouts/Perks/CharacterSkillHero.layout";
	protected const ResourceName PERK_CARD_LAYOUT = "{91AA000000000300}UI/Layouts/Perks/PerkCard.layout";
	protected const ResourceName PERK_CATEGORY_TAB_LAYOUT = "{91AA000000000200}UI/Layouts/Perks/PerkCategoryTab.layout";
	protected const ResourceName TIER_STEP_LAYOUT = "{91AA000000000500}UI/Layouts/Perks/TierStep.layout";
	protected const ResourceName REQUIREMENT_ROW_LAYOUT = "{91AA000000000600}UI/Layouts/Perks/RequirementRow.layout";

	protected const string REQ_CHECK_TEXTURE = "{E3DF9C670EABC4C1}UI/Imagesets/PerkIcons/check.edds";
	protected const string REQ_X_TEXTURE     = "{BDAAC512206ADAEF}UI/Imagesets/PerkIcons/x.edds";

	// Skills & Perks page art in the NLR themesheet (Tools/UILayouts/skills_perks_theme.py and gen_skills_perks.py)
	protected const int MAX_PIPS = 6;	// pips laid out on a skill row and a perk card
	protected const ResourceName TIER_TEXTURE = "{659EF92B99D3D20C}UI/Textures/SkillsPerks/sp_tier.edds";
	protected const ResourceName TIER_OWNED_TEXTURE = "{D22A6F5730036376}UI/Textures/SkillsPerks/sp_tier_on.edds";
	protected const ResourceName TIER_NEXT_TEXTURE = "{F4255B06E2AAEFD0}UI/Textures/SkillsPerks/sp_tier_next.edds";
	protected const ResourceName ICON_CHARACTER = "{F178D34B99C327A4}UI/Textures/SkillsPerks/sp_icon_character.edds";
	protected const ResourceName ICON_MINING = "{CFF57962F223FE18}UI/Textures/SkillsPerks/sp_icon_mining.edds";
	protected const ResourceName ICON_FARMING = "{534D325BC134A85D}UI/Textures/SkillsPerks/sp_icon_farming.edds";
	protected const ResourceName ICON_CRAFTING = "{DED4D1DC5CB92E39}UI/Textures/SkillsPerks/sp_icon_crafting.edds";
	protected const ResourceName ICON_DRUGS = "{E180C8D242E6DB23}UI/Textures/SkillsPerks/sp_icon_drugs.edds";
	protected const ResourceName ICON_FISHING = "{B1DF0A9587F72926}UI/Textures/SkillsPerks/sp_icon_fishing.edds";
	protected const ResourceName ICON_COOKING = "{1467EE5DB36CF960}UI/Textures/SkillsPerks/sp_icon_cooking.edds";
	protected const ResourceName ICON_ROBBERY = "{87DF1829C6BF45B0}UI/Textures/SkillsPerks/sp_icon_robbery.edds";
	protected const ResourceName ICON_LOGGING = "{959CB311634799E9}UI/Textures/SkillsPerks/sp_icon_logging.edds";
	protected const ResourceName ICON_FITNESS = "{9D8AF7E5DAFC6656}UI/Textures/SkillsPerks/sp_icon_fitness.edds";
	protected const ResourceName ICON_LOCKPICKING = "{7F7B71697CFCBF09}UI/Textures/SkillsPerks/sp_icon_lockpicking.edds";

	protected const int CARD_DISABLED_ICON_INT = 0xFF666666;
	protected const int CARD_ENABLED_ICON_INT = 0xFFFFFFFF;
	protected const float CARD_LOCKED_OPACITY = 0.5;

	protected SCR_ChimeraCharacter m_character;
	protected Widget m_wRoot;

	protected ref array<ref RL_PerkDefinition> m_allPerks = {};
	protected ref array<RL_PerkCategory> m_accessibleCategories = {};
	protected ref array<ref RL_PerkDefinition> m_currentCategoryPerks = {};

	protected ref array<ref RL_SkillData> m_playerSkills = {};

	protected RL_PerkCategory m_currentCategory = RL_PerkCategory.GATHERING;
	protected RL_PerkDefinition m_selectedPerk;

	protected int m_perkPointsTotal = 0;
	protected int m_perkPointsSpent = 0;
	protected int m_perkPointsAvailable = 0;

	protected bool m_perksLoaded = false;
	protected bool m_skillsLoaded = false;
	protected bool m_pointsLoaded = false;
	protected bool m_skillsListenerInstalled = false;
	protected bool m_perksListenersInstalled = false;

	protected TextWidget m_wAvailablePoints;
	protected TextWidget m_wSpentPoints;
	protected TextWidget m_wTotalPoints;
	protected TextWidget m_wSidebarAvailablePoints;
	protected Widget m_wSkillsList;
	protected Widget m_wCharacterHeroSlot;
	protected Widget m_wTabsContainer;
	protected GridLayoutWidget m_wPerksGrid;

	protected ImageWidget m_wDetailsHeroIcon;
	protected TextWidget m_wDetailsName;
	protected TextWidget m_wDetailsMeta;
	protected TextWidget m_wDetailsDesc;
	protected Widget m_wTierSection;
	protected Widget m_wTierStepsRow;
	protected Widget m_wReqSection;
	protected TextWidget m_wReqLabel;
	protected Widget m_wReqList;

	protected SCR_InputButtonComponent m_purchaseButton;

	protected SCR_InputButtonComponent m_leftBumper;
	protected SCR_InputButtonComponent m_rightBumper;
	protected SCR_InputButtonComponent m_backButton;
	protected SCR_InputButtonComponent m_levelUpButton;

	// Skill rank chains (Lockpicking: Novice to Master Locksmith) show on the skill itself, not in the perk grid
	protected ref array<ref RL_PerkDefinition> m_rankChains = {};
	// The Level Up button of every skill that can level up right now, and the chain it claims a rank of
	protected ref array<ref SCR_ModularButtonComponent> m_levelUpButtons = {};
	protected ref array<ref RL_PerkDefinition> m_levelUpChains = {};
	protected ref array<Widget> m_levelUpButtonWidgets = {};

	protected ScrollLayoutWidget m_wPerksScroll;
	protected bool m_bPageBuilt;	// the tabs and the grid are built once; later account updates only refresh

	protected ref array<ref SCR_ModularButtonComponent> m_perkCardButtons = {};
	protected ref array<ref RL_PerkDefinition> m_perkCardPerks = {};
	protected ref array<Widget> m_perkCardWidgets = {};
	protected ref array<Widget> m_perkCardButtonWidgets = {};
	protected const int PERK_GRID_COLUMNS = 3;
	protected int m_perkCardWidgetNameCounter = 0;

	protected ref array<ref SCR_ModularButtonComponent> m_categoryTabButtons = {};
	protected ref array<RL_PerkCategory> m_categoryTabCategories = {};
	protected ref array<TextWidget> m_categoryTabLabels = {};
	protected ref array<ImageWidget> m_categoryTabBgs = {};

	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		RL_Hud.SetFullscreenMenuOpen(true);

		InputManager input = GetGame().GetInputManager();
		if (input)
			input.AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		m_character = RL_Utils.GetLocalCharacter();
		m_wRoot = GetRootWidget();
		if (!m_wRoot)
			return;

		ResolveWidgets();
		BindButtons();
		ResetDetailsPanel();

		InstallPerksListeners();
		LoadPerkDefinitions();
		LoadPlayerSkills();
		LoadPerkPoints();
	}

	override void OnMenuClose()
	{
		InputManager input = GetGame().GetInputManager();
		if (input)
			input.RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		if (m_character && m_skillsListenerInstalled)
		{
			m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
			m_skillsListenerInstalled = false;
		}

		if (m_character && m_perksListenersInstalled)
		{
			m_character.GetOnPerkPointsLoaded().Remove(OnPerkPointsLoaded);
			m_character.GetOnPerkPurchased().Remove(OnPerkPurchased);
			m_perksListenersInstalled = false;
		}

		if (m_purchaseButton)
			m_purchaseButton.m_OnActivated.Remove(OnPurchaseClicked);
		if (m_leftBumper)
			m_leftBumper.m_OnActivated.Remove(OnLeftCategoryClicked);
		if (m_rightBumper)
			m_rightBumper.m_OnActivated.Remove(OnRightCategoryClicked);
		if (m_backButton)
			m_backButton.m_OnActivated.Remove(OnBackClicked);
		if (m_levelUpButton)
			m_levelUpButton.m_OnActivated.Remove(OnLevelUpPressed);
		GetGame().GetCallqueue().Remove(RefreshAfterPurchase);

		RL_Hud.SetFullscreenMenuOpen(false);

		super.OnMenuClose();
	}

	void CloseMenu()
	{
		RL_Utils.CloseMenu(this);
	}

	protected void ResolveWidgets()
	{
		m_wAvailablePoints        = TextWidget.Cast(m_wRoot.FindAnyWidget("pointsCellAvailableValue"));
		m_wSpentPoints            = TextWidget.Cast(m_wRoot.FindAnyWidget("pointsCellSpentValue"));
		m_wTotalPoints            = TextWidget.Cast(m_wRoot.FindAnyWidget("pointsCellTotalValue"));
		m_wSidebarAvailablePoints = TextWidget.Cast(m_wRoot.FindAnyWidget("perkPointsCellValue"));

		m_wSkillsList        = m_wRoot.FindAnyWidget("skillsList");
		m_wCharacterHeroSlot = m_wRoot.FindAnyWidget("characterHeroSlot");
		m_wTabsContainer     = m_wRoot.FindAnyWidget("tabsContainer");
		m_wPerksGrid         = GridLayoutWidget.Cast(m_wRoot.FindAnyWidget("perksGrid"));

		m_wDetailsHeroIcon   = ImageWidget.Cast(m_wRoot.FindAnyWidget("detailsHeroIcon"));
		m_wDetailsName       = TextWidget.Cast(m_wRoot.FindAnyWidget("detailsName"));
		m_wDetailsMeta       = TextWidget.Cast(m_wRoot.FindAnyWidget("detailsMeta"));
		m_wDetailsDesc       = TextWidget.Cast(m_wRoot.FindAnyWidget("detailsDesc"));

		m_wTierSection       = m_wRoot.FindAnyWidget("tierSection");
		m_wTierStepsRow      = m_wRoot.FindAnyWidget("tierStepsRow");
		m_wReqSection        = m_wRoot.FindAnyWidget("reqSection");
		m_wReqLabel          = TextWidget.Cast(m_wRoot.FindAnyWidget("reqLabel"));
		m_wReqList           = m_wRoot.FindAnyWidget("reqList");

		m_purchaseButton = RL_CoolButtonComponent.FindInputButton("purchaseButtonRoot", m_wRoot);
		m_leftBumper     = SCR_InputButtonComponent.GetInputButtonComponent("leftCategoryBumper",  m_wRoot);
		m_rightBumper    = SCR_InputButtonComponent.GetInputButtonComponent("rightCategoryBumper", m_wRoot);
		m_backButton     = SCR_InputButtonComponent.GetInputButtonComponent("backButton", m_wRoot);
		m_levelUpButton  = SCR_InputButtonComponent.GetInputButtonComponent("levelUpButton", m_wRoot);
		m_wPerksScroll   = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("perksScroll"));

		// Key hints and the Unlock button act on their key, wherever the focus is: the D-pad never lands on them
		SetNoFocus(m_wRoot.FindAnyWidget("leftCategoryBumper"));
		SetNoFocus(m_wRoot.FindAnyWidget("rightCategoryBumper"));
		SetNoFocus(m_wRoot.FindAnyWidget("levelUpButton"));
		SetNoFocus(m_wRoot.FindAnyWidget("backButton"));
		SetNoFocus(m_wRoot.FindAnyWidget("purchaseButtonRoot"));
	}

	protected void BindButtons()
	{
		if (m_purchaseButton)
		{
			m_purchaseButton.m_OnActivated.Insert(OnPurchaseClicked);
			m_purchaseButton.SetEnabled(false);
		}
		if (m_leftBumper)
			m_leftBumper.m_OnActivated.Insert(OnLeftCategoryClicked);
		if (m_rightBumper)
			m_rightBumper.m_OnActivated.Insert(OnRightCategoryClicked);
		if (m_backButton)
			m_backButton.m_OnActivated.Insert(OnBackClicked);
		if (m_levelUpButton)
			m_levelUpButton.m_OnActivated.Insert(OnLevelUpPressed);
	}

	protected void OnBackClicked(SCR_InputButtonComponent btn)
	{
		CloseMenu();
	}


	protected void LoadPerkDefinitions()
	{
		array<ref RL_PerkDefinition> all = RL_PerksRegistry.GetInstance().GetAll();
		if (!all)
		{
			Print("[RL_PerksUi] Perk registry returned no definitions", LogLevel.ERROR);
			return;
		}

		m_allPerks = all;
		m_rankChains.Clear();
		foreach (RL_PerkDefinition def : all)
		{
			if (def && def.IsRankChain())
				m_rankChains.Insert(def);
		}
		m_perksLoaded = true;
		TryReady();
	}

	protected void LoadPlayerSkills()
	{
		if (!m_character) return;

		if (!m_skillsListenerInstalled)
		{
			m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);
			m_skillsListenerInstalled = true;
		}

		m_character.FetchSkills();
	}

	void OnAccountUpdated()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_character) return;

		array<ref RL_SkillData> skills = m_character.GetAllSkills();
		if (skills)
			m_playerSkills = skills;
		else
			m_playerSkills = new array<ref RL_SkillData>();

		m_skillsLoaded = true;
		TryReady();
	}

	protected void InstallPerksListeners()
	{
		if (!m_character || m_perksListenersInstalled) return;
		m_character.GetOnPerkPointsLoaded().Insert(OnPerkPointsLoaded);
		m_character.GetOnPerkPurchased().Insert(OnPerkPurchased);
		m_perksListenersInstalled = true;
	}

	protected void LoadPerkPoints()
	{
		if (m_character)
			m_character.GetAvailablePerkPoints();
	}

	void OnPerkPointsLoaded(int total, int spent, int available)
	{
		m_perkPointsTotal = total;
		m_perkPointsSpent = spent;
		m_perkPointsAvailable = Math.Max(available, 0);
		m_pointsLoaded = true;
		UpdatePointsStrip();
		TryReady();
	}

	protected void TryReady()
	{
		if (!m_perksLoaded || !m_skillsLoaded || !m_pointsLoaded)
			return;

		// The account updates often (money, XP...). Rebuilding the grid each time threw the focus back to the first
		// card, which a controller player can't live with: after the first build only the contents are refreshed
		if (m_bPageBuilt)
		{
			PopulateSkills();
			for (int i = 0, count = m_perkCardWidgets.Count(); i < count; i++)
				RenderPerkCard(m_perkCardWidgets[i], m_perkCardPerks[i]);
			if (m_selectedPerk)
				RenderDetailsPanel(m_selectedPerk);
			return;
		}
		m_bPageBuilt = true;

		BuildAccessibleCategories();
		EnsureAccessibleCategory();

		PopulateSkills();
		PopulateCategoryTabs();
		PopulatePerkGrid();
		FocusFirstPerkCard();
	}

	//! This widget and every button inside it can't take the focus (it still takes clicks and its own key)
	protected void SetNoFocus(Widget widget)
	{
		if (!widget) return;
		widget.SetFlags(WidgetFlags.NOFOCUS);
		Widget child = widget.GetChildren();
		while (child)
		{
			SetNoFocus(child);
			child = child.GetSibling();
		}
	}

	protected void BuildAccessibleCategories()
	{
		m_accessibleCategories = {};
		array<int> all = {};
		SCR_Enum.GetEnumValues(RL_PerkCategory, all);

		foreach (int categoryValue : all)
		{
			RL_PerkCategory category = categoryValue;
			if (CategoryHasAccessiblePerks(category))
				m_accessibleCategories.Insert(category);
		}
	}

	protected bool CategoryHasAccessiblePerks(RL_PerkCategory category)
	{
		if (!m_character) return false;

		foreach (RL_PerkDefinition def : m_allPerks)
		{
			if (def && !def.IsRankChain() && def.perkCategory == category && RL_PerksUtils.IsAccessibleByFaction(def, m_character))
				return true;
		}
		return false;
	}

	protected void EnsureAccessibleCategory()
	{
		if (m_accessibleCategories.IsEmpty())
			return;

		if (m_accessibleCategories.Find(m_currentCategory) == -1)
			m_currentCategory = m_accessibleCategories[0];
	}


	protected void PopulateSkills()
	{
		if (!m_wSkillsList) return;

		// The rows are rebuilt: if a Level Up button had the focus, hand it to its replacement (or to the grid)
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		Widget focused = workspace.GetFocusedWidget();
		bool levelUpHadFocus = focused && m_levelUpButtonWidgets.Contains(focused);

		SCR_WidgetHelper.RemoveAllChildren(m_wSkillsList);
		m_levelUpButtons.Clear();
		m_levelUpChains.Clear();
		m_levelUpButtonWidgets.Clear();

		RenderCharacterHero(GetXpForCategory(RL_SkillsCategory.CHARACTER));

		array<int> categories = {};
		SCR_Enum.GetEnumValues(RL_SkillsCategory, categories);

		// Skills with ranks first, so a Level Up is never below the fold
		int row;
		foreach (int rankedValue : categories)
		{
			RL_SkillsCategory ranked = rankedValue;
			if (!FindRankChain(ranked)) continue;
			AddSkillRow(ranked, GetXpForCategory(ranked), row);
			row++;
		}
		foreach (int categoryValue : categories)
		{
			RL_SkillsCategory category = categoryValue;
			if (category == RL_SkillsCategory.CHARACTER || FindRankChain(category))
				continue;

			AddSkillRow(category, GetXpForCategory(category), row);
			row++;
		}

		Widget levelUpHint = m_wRoot.FindAnyWidget("levelUpButton");
		if (levelUpHint)
			levelUpHint.SetVisible(!m_levelUpChains.IsEmpty());

		LinkNavigation();
		if (levelUpHadFocus)
		{
			if (!m_levelUpButtonWidgets.IsEmpty() && m_levelUpButtonWidgets[0])
				workspace.SetFocusedWidget(m_levelUpButtonWidgets[0]);
			else
				FocusFirstPerkCard();
		}
	}

	protected float GetXpForCategory(RL_SkillsCategory category)
	{
		foreach (RL_SkillData skill : m_playerSkills)
		{
			if (skill && skill.GetCategory() == category)
				return skill.GetAmount();
		}
		return 0;
	}

	protected void RenderCharacterHero(float currentXp)
	{
		if (!m_wCharacterHeroSlot) return;
		SCR_WidgetHelper.RemoveAllChildren(m_wCharacterHeroSlot);

		Widget heroWidget = GetGame().GetWorkspace().CreateWidgets(CHARACTER_HERO_LAYOUT, m_wCharacterHeroSlot);
		if (!heroWidget) return;

		int level = RL_SkillsUtils.GetLevelFromXP(currentXp);
		SetText(heroWidget, "characterHeroName", "CHARACTER LEVEL " + level);
		SetText(heroWidget, "characterHeroLevel", level.ToString());
		SetText(heroWidget, "characterHeroXp", FormatXp(currentXp, level));
		SetBar(heroWidget, "characterHeroBarFill", "characterHeroBarSpacer", RL_SkillsUtils.GetProgressToNextLevel(currentXp));
	}

	protected void AddSkillRow(RL_SkillsCategory category, float currentXp, int row)
	{
		Widget rowWidget = GetGame().GetWorkspace().CreateWidgets(SKILL_ROW_LAYOUT, m_wSkillsList);
		if (!rowWidget) return;

		int level = RL_SkillsUtils.GetLevelFromXP(currentXp);
		string skillName = RL_SkillsUtils.CategoryIdToName(category);
		skillName.ToUpper();
		SetText(rowWidget, "skillName", skillName);
		SetText(rowWidget, "skillLevel", level.ToString());
		SetText(rowWidget, "skillXp", FormatXp(currentXp, level));
		SetBar(rowWidget, "skillBarFill", "skillBarSpacer", RL_SkillsUtils.GetProgressToNextLevel(currentXp));

		ImageWidget icon = ImageWidget.Cast(rowWidget.FindAnyWidget("skillIcon"));
		if (icon)
		{
			icon.LoadImageTexture(0, GetSkillIconTexture(category));
			icon.SetImage(0);
			icon.SetColor(GetSkillColor(category, 255));
		}

		// Every skill has its own colour: the icon, a wash and an edge on its tile, and its marker
		SetImageColor(rowWidget, "skillIconTileBg", GetSkillColor(category, 46));
		SetImageColor(rowWidget, "skillIconTileEdge", GetSkillColor(category, 210));
		SetImageColor(rowWidget, "skillMarker", GetSkillColor(category, 255));

		RL_PerkDefinition chain = FindRankChain(category);
		if (chain)
			RenderSkillRank(rowWidget, chain);
	}

	//! A skill with ranks: the rank badge and pips, and either the Level Up button or what the next rank needs
	protected void RenderSkillRank(Widget rowWidget, RL_PerkDefinition chain)
	{
		int rank = GetOwnedTier(chain);
		int ranks = chain.TierCount();
		bool maxed = rank >= ranks;
		bool canLevelUp = !maxed && RL_PerksUtils.AreRequirementsMet(chain, m_character, rank + 1);

		Widget rankRow = rowWidget.FindAnyWidget("skillRankRow");
		if (rankRow)
			rankRow.SetVisible(true);

		string rankName = chain.GetRankName(rank);
		rankName.ToUpper();
		SetText(rowWidget, "skillRankName", rankName);
		RL_SkillsCategory rankSkill = chain.rankSkill;
		SetImageColor(rowWidget, "skillRankBadgeBg", GetSkillColor(rankSkill, 255));
		TextWidget rankText = TextWidget.Cast(rowWidget.FindAnyWidget("skillRankName"));
		if (rankText)
			rankText.SetColor(GetSkillColor(rankSkill, 255));
		SetPips(rowWidget, "skillRankPip", ranks + 1, rank + 1);

		Widget levelUpRow = rowWidget.FindAnyWidget("skillLevelUpRow");
		if (!levelUpRow) return;
		levelUpRow.SetVisible(!maxed);
		if (maxed) return;

		Widget buttonSize = rowWidget.FindAnyWidget("skillLevelUpSize");
		if (buttonSize)
			buttonSize.SetVisible(canLevelUp);
		Widget focusFrame = rowWidget.FindAnyWidget("skillRowFocus");
		if (focusFrame)
			focusFrame.SetVisible(canLevelUp);

		string nextName = chain.GetRankName(rank + 1);
		nextName.ToUpper();
		if (!canLevelUp)
		{
			SetText(rowWidget, "skillLevelUpCaption", "NEXT RANK: " + nextName + " AT LEVEL " + GetRankLevel(chain, rank + 1));
			return;
		}

		SetText(rowWidget, "skillLevelUpCaption", nextName + " AVAILABLE");
		ButtonWidget button = ButtonWidget.Cast(rowWidget.FindAnyWidget("skillLevelUpButton"));
		SCR_ModularButtonComponent buttonComp = SCR_ModularButtonComponent.FindComponent(button);
		if (!button || !buttonComp) return;

		button.SetName("skillLevelUpButton_" + chain.perkId);
		buttonComp.m_OnClicked.Insert(OnSkillLevelUpClicked);
		m_levelUpButtons.Insert(buttonComp);
		m_levelUpChains.Insert(chain);
		m_levelUpButtonWidgets.Insert(button);
	}

	protected RL_PerkDefinition FindRankChain(RL_SkillsCategory category)
	{
		foreach (RL_PerkDefinition chain : m_rankChains)
		{
			if (chain && chain.rankSkill == category)
				return chain;
		}
		return null;
	}

	//! The level of the chain's own skill that a rank needs
	protected int GetRankLevel(RL_PerkDefinition chain, int rank)
	{
		RL_PerkTier tier = chain.GetTier(rank);
		if (!tier || !tier.skillRequirements) return 0;

		foreach (RL_PerkSkillRequirement requirement : tier.skillRequirements)
		{
			if (requirement && requirement.skillCategory == chain.rankSkill)
				return requirement.requiredLevel;
		}
		return 0;
	}

	protected void OnSkillLevelUpClicked(SCR_ModularButtonComponent button)
	{
		int idx = m_levelUpButtons.Find(button);
		if (idx != -1)
			TryLevelUp(m_levelUpChains[idx]);
	}

	//! The footer's Level Up key: the first skill that can level up
	protected void OnLevelUpPressed(SCR_InputButtonComponent btn)
	{
		if (!m_levelUpChains.IsEmpty())
			TryLevelUp(m_levelUpChains[0]);
	}

	//! Claim the chain's next rank. The server checks the same requirements (SCR_ChimeraCharacter.RpcAsk_PurchasePerk)
	protected void TryLevelUp(RL_PerkDefinition chain)
	{
		if (!m_character || !chain) return;
		if (m_character.IsSpamming()) return;

		int rank = GetOwnedTier(chain);
		if (chain.IsMaxed(rank)) return;
		if (!RL_PerksUtils.AreRequirementsMet(chain, m_character, rank + 1)) return;

		m_character.PurchasePerk(chain.perkId, rank + 1);
	}

	protected void SetText(Widget root, string widgetName, string value)
	{
		TextWidget textWidget = TextWidget.Cast(root.FindAnyWidget(widgetName));
		if (textWidget)
			textWidget.SetText(value);
	}

	protected string FormatXp(float currentXp, int level)
	{
		float xpForLevel = RL_SkillsUtils.GetXPForLevel(level);
		float xpForNext = RL_SkillsUtils.GetXPForLevel(level + 1);
		int inLevel = Math.Round(currentXp - xpForLevel);
		int range = Math.Round(xpForNext - xpForLevel);
		if (range < 0) range = 0;
		if (inLevel < 0) inLevel = 0;
		return inLevel.ToString() + " / " + range + " XP";
	}

	protected void SetBar(Widget root, string fillName, string spacerName, float progress)
	{
		Widget fill = root.FindAnyWidget(fillName);
		Widget spacer = root.FindAnyWidget(spacerName);
		if (!fill || !spacer) return;

		float clamped = Math.Clamp(progress, 0.0, 1.0);
		LayoutSlot.SetFillWeight(fill, Math.Max(clamped, 0.0001));
		LayoutSlot.SetFillWeight(spacer, Math.Max(1.0 - clamped, 0.0001));
	}

	//! prefix0..: the first `shown` pips are visible, the first `filled` of them lit
	protected void SetPips(Widget root, string prefix, int shown, int filled)
	{
		for (int i = 0; i < MAX_PIPS; i++)
		{
			ImageWidget pip = ImageWidget.Cast(root.FindAnyWidget(prefix + i));
			if (!pip) continue;

			Widget pipSize = pip.GetParent();
			if (pipSize)
				pipSize.SetVisible(i < shown);
			if (i < filled)
				pip.SetColor(Color.FromSRGBA(255, 176, 0, 255));
			else
				pip.SetColor(Color.FromSRGBA(255, 255, 255, 70));
		}
	}

	protected void SetImageColor(Widget root, string widgetName, Color color)
	{
		ImageWidget imageWidget = ImageWidget.Cast(root.FindAnyWidget(widgetName));
		if (imageWidget)
			imageWidget.SetColor(color);
	}

	//! A skill's own colour (Blake 11-14: white icons on grey cards looked drained)
	protected Color GetSkillColor(RL_SkillsCategory category, int alpha)
	{
		switch (category)
		{
			case RL_SkillsCategory.MINING:      return Color.FromSRGBA(255, 176, 0, alpha);
			case RL_SkillsCategory.FARMING:     return Color.FromSRGBA(92, 214, 120, alpha);
			case RL_SkillsCategory.CRAFTING:    return Color.FromSRGBA(0, 140, 255, alpha);
			case RL_SkillsCategory.DRUGS:       return Color.FromSRGBA(168, 85, 247, alpha);
			case RL_SkillsCategory.FISHING:     return Color.FromSRGBA(40, 200, 235, alpha);
			case RL_SkillsCategory.COOKING:     return Color.FromSRGBA(255, 128, 64, alpha);
			case RL_SkillsCategory.ROBBERY:     return Color.FromSRGBA(255, 84, 112, alpha);
			case RL_SkillsCategory.LOGGING:     return Color.FromSRGBA(214, 150, 84, alpha);
			case RL_SkillsCategory.FITNESS:     return Color.FromSRGBA(255, 96, 160, alpha);
			case RL_SkillsCategory.LOCKPICKING: return Color.FromSRGBA(255, 206, 84, alpha);
		}
		return Color.FromSRGBA(0, 102, 255, alpha);
	}

	//! A perk category's own colour: the ring round the icon and the wash over the card
	protected Color GetCategoryColor(RL_PerkCategory category, int alpha)
	{
		switch (category)
		{
			case RL_PerkCategory.GENERAL:   return Color.FromSRGBA(0, 140, 255, alpha);
			case RL_PerkCategory.GATHERING: return Color.FromSRGBA(92, 214, 120, alpha);
			case RL_PerkCategory.CRAFTING:  return Color.FromSRGBA(40, 200, 235, alpha);
			case RL_PerkCategory.CRIMINAL:  return Color.FromSRGBA(168, 85, 247, alpha);
			case RL_PerkCategory.FITNESS:   return Color.FromSRGBA(255, 96, 160, alpha);
			case RL_PerkCategory.POLICE:    return Color.FromSRGBA(64, 128, 255, alpha);
			case RL_PerkCategory.MEDICAL:   return Color.FromSRGBA(255, 84, 112, alpha);
			case RL_PerkCategory.VEHICLE:   return Color.FromSRGBA(255, 176, 0, alpha);
		}
		return Color.FromSRGBA(0, 140, 255, alpha);
	}

	protected ResourceName GetSkillIconTexture(RL_SkillsCategory category)
	{
		switch (category)
		{
			case RL_SkillsCategory.MINING:      return ICON_MINING;
			case RL_SkillsCategory.FARMING:     return ICON_FARMING;
			case RL_SkillsCategory.CRAFTING:    return ICON_CRAFTING;
			case RL_SkillsCategory.DRUGS:       return ICON_DRUGS;
			case RL_SkillsCategory.FISHING:     return ICON_FISHING;
			case RL_SkillsCategory.COOKING:     return ICON_COOKING;
			case RL_SkillsCategory.ROBBERY:     return ICON_ROBBERY;
			case RL_SkillsCategory.LOGGING:     return ICON_LOGGING;
			case RL_SkillsCategory.FITNESS:     return ICON_FITNESS;
			case RL_SkillsCategory.LOCKPICKING: return ICON_LOCKPICKING;
		}
		return ICON_CHARACTER;
	}


	protected void PopulateCategoryTabs()
	{
		if (!m_wTabsContainer) return;

		SCR_WidgetHelper.RemoveAllChildren(m_wTabsContainer);
		m_categoryTabButtons.Clear();
		m_categoryTabCategories.Clear();
		m_categoryTabLabels.Clear();
		m_categoryTabBgs.Clear();

		foreach (RL_PerkCategory category : m_accessibleCategories)
		{
			Widget tabRoot = GetGame().GetWorkspace().CreateWidgets(PERK_CATEGORY_TAB_LAYOUT, m_wTabsContainer);
			if (!tabRoot) continue;

			TextWidget label = TextWidget.Cast(tabRoot.FindAnyWidget("tabLabel"));
			if (label)
			{
				string tabName = RL_PerksUtils.CategoryIdToName(category);
				tabName.ToUpper();
				label.SetText(tabName);
			}

			ImageWidget tabBg = ImageWidget.Cast(tabRoot.FindAnyWidget("tabBg"));

			ButtonWidget btn = ButtonWidget.Cast(tabRoot.FindAnyWidget("perkCategoryTab"));
			SCR_ModularButtonComponent btnComp = SCR_ModularButtonComponent.FindComponent(btn);
			if (btn)
				btn.SetFlags(WidgetFlags.NOFOCUS);	// tabs switch with LT / RT (Z / C) or a click; the D-pad stays on the perks
			if (btnComp)
			{
				btnComp.m_OnClicked.Insert(OnCategoryTabClicked);
				m_categoryTabButtons.Insert(btnComp);
				m_categoryTabCategories.Insert(category);
				m_categoryTabLabels.Insert(label);
				m_categoryTabBgs.Insert(tabBg);
			}
		}

		RenderCategoryTabSelection();
	}

	protected void RenderCategoryTabSelection()
	{
		for (int i = 0, count = m_categoryTabButtons.Count(); i < count; i++)
		{
			SCR_ModularButtonComponent btn = m_categoryTabButtons[i];
			if (!btn) continue;
			bool active = (m_categoryTabCategories[i] == m_currentCategory);
			btn.SetToggled(active, false, true);

			TextWidget label = m_categoryTabLabels[i];
			if (label)
			{
				if (active)
					label.SetColor(Color.FromSRGBA(235, 235, 240, 255));
				else
					label.SetColor(Color.FromSRGBA(154, 154, 166, 255));
			}

			// tabBg is the Primary Flow underline of the selected tab
			ImageWidget tabBg = m_categoryTabBgs[i];
			if (tabBg)
			{
				if (active)
					tabBg.SetColor(Color.FromSRGBA(255, 255, 255, 255));
				else
					tabBg.SetColor(Color.FromSRGBA(255, 255, 255, 0));
			}
		}
	}

	protected void OnCategoryTabClicked(SCR_ModularButtonComponent button)
	{
		int idx = m_categoryTabButtons.Find(button);
		if (idx == -1) return;

		RL_PerkCategory category = m_categoryTabCategories[idx];
		if (m_currentCategory == category) return;

		m_currentCategory = category;
		RenderCategoryTabSelection();
		PopulatePerkGrid();
		ResetDetailsPanel();
		FocusFirstPerkCard();
	}


	protected void PopulatePerkGrid()
	{
		if (!m_wPerksGrid) return;

		SCR_WidgetHelper.RemoveAllChildren(m_wPerksGrid);
		m_perkCardButtons.Clear();
		m_perkCardPerks.Clear();
		m_perkCardWidgets.Clear();
		m_perkCardButtonWidgets.Clear();
		m_currentCategoryPerks = {};
		m_perkCardWidgetNameCounter = 0;

		foreach (RL_PerkDefinition def : m_allPerks)
		{
			if (def && !def.IsRankChain() && def.perkCategory == m_currentCategory && RL_PerksUtils.IsAccessibleByFaction(def, m_character))
				m_currentCategoryPerks.Insert(def);
		}

		int row = 0;
		int col = 0;

		foreach (RL_PerkDefinition def : m_currentCategoryPerks)
		{
			Widget cardWidget = GetGame().GetWorkspace().CreateWidgets(PERK_CARD_LAYOUT, m_wPerksGrid);
			if (!cardWidget) continue;

			GridSlot.SetColumn(cardWidget, col);
			GridSlot.SetRow(cardWidget, row);

			RenderPerkCard(cardWidget, def);

			ButtonWidget btn = ButtonWidget.Cast(cardWidget);
			SCR_ModularButtonComponent btnComp = SCR_ModularButtonComponent.FindComponent(btn);
			if (btn && btnComp)
			{
				btn.SetName(string.Format("perkCardButton_%1_%2", this, m_perkCardWidgetNameCounter));
				m_perkCardWidgetNameCounter++;

				btnComp.m_OnClicked.Insert(OnPerkCardClicked);
				btnComp.m_OnFocus.Insert(OnPerkCardFocused);
				m_perkCardButtons.Insert(btnComp);
				m_perkCardPerks.Insert(def);
				m_perkCardWidgets.Insert(cardWidget);
				m_perkCardButtonWidgets.Insert(btn);
			}

			col++;
			if (col >= PERK_GRID_COLUMNS)
			{
				col = 0;
				row++;
			}
		}

		LinkNavigation();
	}

	//! Explicit D-pad links for everything that takes the focus, so it can never wander off the page: the perk grid,
	//! and the Level Up buttons on the skills to its left. Every edge stops. Called whenever either set is rebuilt
	protected void LinkNavigation()
	{
		int cards = m_perkCardButtonWidgets.Count();
		int lastRow = 0;
		if (cards > 0)
			lastRow = (cards - 1) / PERK_GRID_COLUMNS;

		for (int i = 0; i < cards; i++)
		{
			Widget card = m_perkCardButtonWidgets[i];
			if (!card) continue;

			int column = i % PERK_GRID_COLUMNS;
			int down = i + PERK_GRID_COLUMNS;
			// A short last row: going down from above it lands on its last card
			if (down >= cards && i / PERK_GRID_COLUMNS < lastRow)
				down = cards - 1;

			LinkTo(card, WidgetNavigationDirection.UP, GetFocusName(m_perkCardButtonWidgets, i - PERK_GRID_COLUMNS));
			LinkTo(card, WidgetNavigationDirection.DOWN, GetFocusName(m_perkCardButtonWidgets, down));
			if (column > 0)
				LinkTo(card, WidgetNavigationDirection.LEFT, GetFocusName(m_perkCardButtonWidgets, i - 1));
			else
				LinkTo(card, WidgetNavigationDirection.LEFT, GetFocusName(m_levelUpButtonWidgets, 0));
			if (column < PERK_GRID_COLUMNS - 1)
				LinkTo(card, WidgetNavigationDirection.RIGHT, GetFocusName(m_perkCardButtonWidgets, i + 1));
			else
				LinkTo(card, WidgetNavigationDirection.RIGHT, string.Empty);
		}

		for (int j = 0, levelUps = m_levelUpButtonWidgets.Count(); j < levelUps; j++)
		{
			Widget levelUp = m_levelUpButtonWidgets[j];
			if (!levelUp) continue;

			LinkTo(levelUp, WidgetNavigationDirection.LEFT, string.Empty);
			LinkTo(levelUp, WidgetNavigationDirection.RIGHT, GetFocusName(m_perkCardButtonWidgets, 0));
			LinkTo(levelUp, WidgetNavigationDirection.UP, GetFocusName(m_levelUpButtonWidgets, j - 1));
			LinkTo(levelUp, WidgetNavigationDirection.DOWN, GetFocusName(m_levelUpButtonWidgets, j + 1));
		}
	}

	protected string GetFocusName(notnull array<Widget> widgets, int index)
	{
		if (index < 0 || index >= widgets.Count() || !widgets[index])
			return string.Empty;
		return widgets[index].GetName();
	}

	//! An empty target stops the focus at that edge
	protected void LinkTo(notnull Widget widget, WidgetNavigationDirection direction, string target)
	{
		if (target.IsEmpty())
			widget.SetNavigation(direction, WidgetNavigationRuleType.STOP, "");
		else
			widget.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, target);
	}

	//! Controller: the details follow the focused card, and the grid scrolls to keep it in view. With a mouse they
	//! follow a click instead, or hovering over other cards on the way to Unlock would change the perk
	protected void OnPerkCardFocused(SCR_ModularButtonComponent button)
	{
		int idx = m_perkCardButtons.Find(button);
		if (idx == -1) return;

		RL_MarketplaceVisuals.ScrollIntoView(m_wPerksScroll, m_perkCardButtonWidgets[idx]);
		if (GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.GAMEPAD) return;
		if (m_selectedPerk == m_perkCardPerks[idx]) return;

		OnPerkCardClicked(button);
	}

	protected void FocusFirstPerkCard()
	{
		if (m_perkCardButtonWidgets.IsEmpty()) return;
		GetGame().GetCallqueue().CallLater(DoFocusFirstPerkCard, 0, false);
	}

	protected void DoFocusFirstPerkCard()
	{
		if (m_perkCardButtonWidgets.IsEmpty()) return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace) return;

		Widget first = m_perkCardButtonWidgets[0];
		if (!first) return;

		workspace.SetFocusedWidget(first);
	}

	protected void RenderPerkCard(Widget cardWidget, RL_PerkDefinition def)
	{
		if (!cardWidget || !def) return;

		int ownedTier = GetOwnedTier(def);
		bool ownedAny = ownedTier > 0;

		int displayTier;
		if (ownedAny) displayTier = ownedTier;
		else          displayTier = 1;

		ImageWidget icon = ImageWidget.Cast(cardWidget.FindAnyWidget("perkIcon"));
		if (icon)
		{
			icon.LoadImageFromSet(0, PERK_ICONS_IMAGESET, def.ResolveIcon(displayTier, DEFAULT_PERK_ICON));
			SetIconState(icon, ownedAny);
		}

		string perkName = def.name;
		perkName.ToUpper();
		SetText(cardWidget, "perkName", perkName);
		SetPips(cardWidget, "perkPip", def.TierCount(), ownedTier);

		ApplyCardStateVisuals(cardWidget, def);
	}

	protected void ApplyCardStateVisuals(Widget cardWidget, RL_PerkDefinition def)
	{
		if (!cardWidget || !def) return;

		int ownedTier = GetOwnedTier(def);
		bool ownedAny = ownedTier > 0;
		bool selected = (def == m_selectedPerk);
		bool locked   = !ownedAny && !PerkNextTierRequirementsMet(def, ownedTier);

		Widget content = cardWidget.FindAnyWidget("perkCardContent");
		if (content)
		{
			if (locked)
				content.SetOpacity(CARD_LOCKED_OPACITY);
			else
				content.SetOpacity(1.0);
		}

		Widget lockSize = cardWidget.FindAnyWidget("perkLockSize");
		if (lockSize)
			lockSize.SetVisible(locked);

		// The Primary Flow frame stays on the selected card; focus and hover fade the same frame in (the layout's button effect)
		ImageWidget selectedFrame = ImageWidget.Cast(cardWidget.FindAnyWidget("perkCardSelected"));
		if (selectedFrame)
		{
			if (selected)
				selectedFrame.SetColor(Color.FromSRGBA(255, 255, 255, 255));
			else
				selectedFrame.SetColor(Color.FromSRGBA(255, 255, 255, 0));
		}

		// The category colour: a full ring and a stronger wash on an owned perk, lighter on one still to unlock
		if (ownedAny)
		{
			SetImageColor(cardWidget, "perkRing", GetCategoryColor(def.perkCategory, 255));
			SetImageColor(cardWidget, "perkCardTint", GetCategoryColor(def.perkCategory, 58));
		}
		else if (locked)
		{
			SetImageColor(cardWidget, "perkRing", GetCategoryColor(def.perkCategory, 120));
			SetImageColor(cardWidget, "perkCardTint", GetCategoryColor(def.perkCategory, 0));
		}
		else
		{
			SetImageColor(cardWidget, "perkRing", GetCategoryColor(def.perkCategory, 200));
			SetImageColor(cardWidget, "perkCardTint", GetCategoryColor(def.perkCategory, 26));
		}
	}

	protected void RefreshAllCardVisuals()
	{
		for (int i = 0, count = m_perkCardWidgets.Count(); i < count; i++)
			ApplyCardStateVisuals(m_perkCardWidgets[i], m_perkCardPerks[i]);
	}

	protected void SetIconState(ImageWidget icon, bool isOwned)
	{
		if (!icon) return;
		if (isOwned)
		{
			icon.SetSaturation(1.0);
			icon.SetColor(Color.FromInt(CARD_ENABLED_ICON_INT));
		}
		else
		{
			icon.SetSaturation(0.9);
			icon.SetColor(Color.FromSRGBA(215, 215, 222, 255));
		}
	}

	protected void OnPerkCardClicked(SCR_ModularButtonComponent button)
	{
		int idx = m_perkCardButtons.Find(button);
		if (idx == -1) return;

		m_selectedPerk = m_perkCardPerks[idx];
		RefreshAllCardVisuals();
		RenderDetailsPanel(m_selectedPerk);
	}


	protected void ResetDetailsPanel()
	{
		m_selectedPerk = null;

		if (m_wDetailsName) m_wDetailsName.SetText("SELECT A PERK");
		if (m_wDetailsMeta) m_wDetailsMeta.SetText("");
		if (m_wDetailsDesc) m_wDetailsDesc.SetText("Choose a perk to see details, requirements and tier progress.");

		if (m_wDetailsHeroIcon)
		{
			m_wDetailsHeroIcon.LoadImageFromSet(0, PERK_ICONS_IMAGESET, DEFAULT_PERK_ICON);
			SetIconState(m_wDetailsHeroIcon, false);
		}

		if (m_wTierSection) m_wTierSection.SetVisible(false);
		if (m_wReqSection)  m_wReqSection.SetVisible(false);

		if (m_purchaseButton)
		{
			m_purchaseButton.SetEnabled(false);
			m_purchaseButton.SetLabel("Unlock");
		}
	}

	protected void RenderDetailsPanel(RL_PerkDefinition def)
	{
		if (!def) return;

		int ownedTier = GetOwnedTier(def);
		int nextTier  = def.GetNextTierIndex(ownedTier);
		bool ownedAny = ownedTier > 0;
		bool maxed    = (nextTier == 0);
		bool tiered   = def.IsTiered();

		int iconTier;
		if (ownedAny) iconTier = ownedTier;
		else          iconTier = 1;

		if (m_wDetailsHeroIcon)
		{
			m_wDetailsHeroIcon.LoadImageFromSet(0, PERK_ICONS_IMAGESET, def.ResolveIcon(iconTier, DEFAULT_PERK_ICON));
			SetIconState(m_wDetailsHeroIcon, ownedAny);
		}

		if (m_wDetailsName)
		{
			string detailsName = def.name;
			detailsName.ToUpper();
			m_wDetailsName.SetText(detailsName);
		}
		if (m_wDetailsMeta)
		{
			m_wDetailsMeta.SetText(BuildMetaString(def));
			m_wDetailsMeta.SetColor(GetCategoryColor(def.perkCategory, 255));
		}

		int descTierLevel;
		if (!maxed) descTierLevel = nextTier;
		else        descTierLevel = ownedTier;
		if (descTierLevel <= 0) descTierLevel = 1;

		string descText = "";
		RL_PerkTier descTier = def.GetTier(descTierLevel);
		if (descTier)
			descText = descTier.description;
		if (m_wDetailsDesc) m_wDetailsDesc.SetText(descText);

		RenderTierProgress(def, tiered, ownedTier, nextTier);
		RenderRequirements(def, ownedTier, nextTier);
		RenderPurchaseControls(def, ownedTier, nextTier);
	}

	protected string BuildMetaString(RL_PerkDefinition def)
	{
		int ownedTier = GetOwnedTier(def);
		bool maxed = (def.GetNextTierIndex(ownedTier) == 0);

		string ownedLabel = "NOT OWNED";
		if (maxed && ownedTier > 0)
		{
			if (def.IsTiered())
				ownedLabel = "MAXED";
			else
				ownedLabel = "OWNED";
		}
		else if (ownedTier > 0)
		{
			ownedLabel = "OWNED TIER " + RL_PerkDefinition.TierRoman(ownedTier);
		}

		string categoryName = RL_PerksUtils.CategoryIdToName(def.perkCategory);
		categoryName.ToUpper();
		return categoryName + " PERK   |   " + ownedLabel;
	}

	protected void RenderTierProgress(RL_PerkDefinition def, bool tiered, int ownedTier, int nextTier)
	{
		if (!m_wTierSection) return;
		m_wTierSection.SetVisible(tiered);
		if (!tiered) return;
		if (!m_wTierStepsRow) return;

		SCR_WidgetHelper.RemoveAllChildren(m_wTierStepsRow);

		for (int level = 1, count = def.TierCount(); level <= count; level++)
		{
			RL_PerkTier tier = def.GetTier(level);
			if (!tier) continue;
			BuildTierStep(tier, level, ownedTier, nextTier);
		}
	}

	protected void BuildTierStep(RL_PerkTier tier, int tierLevel, int ownedTier, int nextTier)
	{
		Widget stepWidget = GetGame().GetWorkspace().CreateWidgets(TIER_STEP_LAYOUT, m_wTierStepsRow);
		if (!stepWidget) return;

		bool isOwnedTier = (tierLevel <= ownedTier);
		bool isNext      = (tierLevel == nextTier && nextTier != 0);

		ImageWidget bg    = ImageWidget.Cast(stepWidget.FindAnyWidget("tierStepBg"));
		TextWidget  roman = TextWidget.Cast(stepWidget.FindAnyWidget("tierStepRoman"));

		if (bg)
		{
			if (isOwnedTier)
				bg.LoadImageTexture(0, TIER_OWNED_TEXTURE);
			else if (isNext)
				bg.LoadImageTexture(0, TIER_NEXT_TEXTURE);
			else
				bg.LoadImageTexture(0, TIER_TEXTURE);
			bg.SetImage(0);
		}

		if (roman)
		{
			roman.SetText(RL_PerkDefinition.TierRoman(tierLevel));
			if (isOwnedTier)
				roman.SetColor(Color.FromSRGBA(255, 176, 0, 255));
			else if (isNext)
				roman.SetColor(Color.FromSRGBA(235, 235, 240, 255));
			else
				roman.SetColor(Color.FromSRGBA(154, 154, 166, 255));
		}
	}

	protected void RenderRequirements(RL_PerkDefinition def, int ownedTier, int nextTier)
	{
		if (!m_wReqSection || !m_wReqList) return;
		SCR_WidgetHelper.RemoveAllChildren(m_wReqList);

		if (nextTier == 0)
		{
			m_wReqSection.SetVisible(false);
			return;
		}

		RL_PerkTier tier = def.GetTier(nextTier);
		if (!tier)
		{
			m_wReqSection.SetVisible(false);
			return;
		}

		array<ref RL_PerkRequirementRow> rows = BuildRequirementRows(def, tier, nextTier);
		if (!rows || rows.IsEmpty())
		{
			m_wReqSection.SetVisible(false);
			return;
		}

		m_wReqSection.SetVisible(true);
		if (m_wReqLabel)
		{
			if (def.IsTiered())
				m_wReqLabel.SetText(string.Format("REQUIREMENTS FOR TIER %1", RL_PerkDefinition.TierRoman(nextTier)));
			else
				m_wReqLabel.SetText("REQUIREMENTS");
		}

		foreach (RL_PerkRequirementRow row : rows)
			BuildRequirementRow(row);
	}

	protected array<ref RL_PerkRequirementRow> BuildRequirementRows(RL_PerkDefinition def, RL_PerkTier tier, int nextTierLevel)
	{
		array<ref RL_PerkRequirementRow> rows = {};

		int cost = tier.perkPointCost;
		bool canAfford = (m_perkPointsAvailable >= cost);
		RL_PerkRequirementRow costRow = new RL_PerkRequirementRow();
		costRow.met = canAfford;
		if (def.IsTiered())
			costRow.text = string.Format("Tier %1 Cost", RL_PerkDefinition.TierRoman(nextTierLevel));
		else
			costRow.text = "Perk Cost";
		string costUnit;
		if (cost == 1) costUnit = "perk point";
		else           costUnit = "perk points";
		costRow.value = string.Format("%1 %2", cost, costUnit);
		rows.Insert(costRow);

		if (tier.skillRequirements)
		{
			foreach (RL_PerkSkillRequirement skillReq : tier.skillRequirements)
			{
				if (!skillReq) continue;
				int playerLevel = RL_SkillsUtils.GetPlayerSkillLevel(m_character, skillReq.skillCategory);
				bool met = playerLevel >= skillReq.requiredLevel;

				RL_PerkRequirementRow row = new RL_PerkRequirementRow();
				row.met = met;
				row.text = string.Format("%1 Skill", RL_SkillsUtils.CategoryIdToName(skillReq.skillCategory));
				row.value = string.Format("Lvl %1", skillReq.requiredLevel);
				rows.Insert(row);
			}
		}

		if (nextTierLevel == 1 && def.prerequisitePerks)
		{
			foreach (string raw : def.prerequisitePerks)
			{
				if (raw.IsEmpty()) continue;

				string prereqId;
				int requiredTier;
				if (!RL_PerkDefinition.ParsePrerequisite(raw, prereqId, requiredTier))
					continue;

				int playerTier = 0;
				if (m_character) playerTier = m_character.GetPerkTier(prereqId);

				RL_PerkRequirementRow row = new RL_PerkRequirementRow();
				row.met = playerTier >= requiredTier;
				row.text = GetPerkNameById(prereqId);
				if (requiredTier > 1)
					row.value = string.Format("Tier %1", RL_PerkDefinition.TierRoman(requiredTier));
				else
					row.value = "Prereq Perk";
				rows.Insert(row);
			}
		}

		return rows;
	}

	protected string GetPerkNameById(string perkId)
	{
		foreach (RL_PerkDefinition def : m_allPerks)
		{
			if (def && def.perkId == perkId)
				return def.name;
		}
		return perkId;
	}

	protected void BuildRequirementRow(RL_PerkRequirementRow row)
	{
		Widget rowWidget = GetGame().GetWorkspace().CreateWidgets(REQUIREMENT_ROW_LAYOUT, m_wReqList);
		if (!rowWidget) return;

		ImageWidget statusW = ImageWidget.Cast(rowWidget.FindAnyWidget("reqStatus"));
		TextWidget  textW   = TextWidget.Cast(rowWidget.FindAnyWidget("reqText"));

		if (statusW)
		{
			if (row.met)
			{
				statusW.LoadImageTexture(0, REQ_CHECK_TEXTURE);
				statusW.SetColor(Color.FromSRGBA(120, 214, 120, 255));
			}
			else
			{
				statusW.LoadImageTexture(0, REQ_X_TEXTURE);
				statusW.SetColor(Color.FromSRGBA(255, 104, 104, 255));
			}
		}

		if (textW)
		{
			string requirement = string.Format("%1   %2", row.text, row.value);
			requirement.ToUpper();
			textW.SetText(requirement);
		}
	}

	protected bool PerkNextTierRequirementsMet(RL_PerkDefinition def, int ownedTier)
	{
		if (!def) return false;
		int nextTier = def.GetNextTierIndex(ownedTier);
		if (nextTier == 0) return true;
		return RL_PerksUtils.AreRequirementsMet(def, m_character, nextTier);
	}

	protected int GetOwnedTier(RL_PerkDefinition def)
	{
		if (!def || !m_character) return 0;
		return m_character.GetPerkTier(def.perkId);
	}


	protected void RenderPurchaseControls(RL_PerkDefinition def, int ownedTier, int nextTier)
	{
		if (!def || !m_purchaseButton) return;

		bool tiered = def.IsTiered();
		bool ownedAny = ownedTier > 0;
		bool maxed = (nextTier == 0);

		if (maxed)
		{
			string label;
			if (ownedAny)
			{
				if (tiered) label = "Maxed";
				else        label = "Already Owned";
			}
			else
			{
				label = "Unavailable";
			}
			m_purchaseButton.SetLabel(label);
			m_purchaseButton.SetEnabled(false);
			return;
		}

		RL_PerkTier tier = def.GetTier(nextTier);
		if (!tier)
		{
			m_purchaseButton.SetLabel("Unavailable");
			m_purchaseButton.SetEnabled(false);
			return;
		}

		bool reqsMet   = RL_PerksUtils.AreRequirementsMet(def, m_character, nextTier);
		bool canAfford = (m_perkPointsAvailable >= tier.perkPointCost);

		string btnLabel;
		bool   btnEnabled;
		if (!reqsMet)
		{
			btnLabel = "Requirements Not Met";
			btnEnabled = false;
		}
		else if (!canAfford)
		{
			btnLabel = "Not Enough Points";
			btnEnabled = false;
		}
		else if (tiered)
		{
			btnLabel = string.Format("Unlock Tier %1 - %2", RL_PerkDefinition.TierRoman(nextTier), FormatPoints(tier.perkPointCost));
			btnEnabled = true;
		}
		else
		{
			btnLabel = "Unlock - " + FormatPoints(tier.perkPointCost);
			btnEnabled = true;
		}

		m_purchaseButton.SetLabel(btnLabel);
		m_purchaseButton.SetEnabled(btnEnabled);
	}

	protected void UpdatePointsStrip()
	{
		string availableStr = m_perkPointsAvailable.ToString();
		if (m_wAvailablePoints)        m_wAvailablePoints.SetText(availableStr);
		if (m_wSpentPoints)            m_wSpentPoints.SetText(m_perkPointsSpent.ToString());
		if (m_wTotalPoints)            m_wTotalPoints.SetText(m_perkPointsTotal.ToString());
		if (m_wSidebarAvailablePoints) m_wSidebarAvailablePoints.SetText(availableStr);
	}


	protected void OnPurchaseClicked(SCR_InputButtonComponent btn)
	{
		if (!m_character || !m_selectedPerk) return;
		if (m_character.IsSpamming()) return;

		int ownedTier = GetOwnedTier(m_selectedPerk);
		int nextTier  = m_selectedPerk.GetNextTierIndex(ownedTier);
		if (nextTier == 0) return;

		RL_PerkTier tier = m_selectedPerk.GetTier(nextTier);
		if (!tier) return;

		if (!RL_PerksUtils.AreRequirementsMet(m_selectedPerk, m_character, nextTier)) return;
		if (m_perkPointsAvailable < tier.perkPointCost) return;

		m_character.PurchasePerk(m_selectedPerk.perkId, nextTier);
	}

	void OnPerkPurchased(bool success, string perkId, int tierLevel, int pointCost)
	{
		RL_PerkDefinition purchased = RL_PerksRegistry.GetInstance().GetById(perkId);
		bool isRank = purchased && purchased.IsRankChain();
		if (!success)
		{
			if (isRank)
				RL_Utils.Notify("Could not level up. Try again in a moment.", "SKILLS", 5, RL_NotificationType.ERROR);
			else
				RL_Utils.Notify("Failed to purchase perk.", "PERKS", 5, RL_NotificationType.ERROR);
			return;
		}

		LoadPerkPoints();
		RefreshAfterPurchase();
		// The new tier is a replicated property, which can land a moment after this owner RPC: draw again then
		GetGame().GetCallqueue().Remove(RefreshAfterPurchase);
		GetGame().GetCallqueue().CallLater(RefreshAfterPurchase, 500, false);
	}

	//! A new rank changes the skill row and can be another perk's prerequisite; a new tier changes its card
	protected void RefreshAfterPurchase()
	{
		PopulateSkills();
		for (int i = 0, count = m_perkCardWidgets.Count(); i < count; i++)
			RenderPerkCard(m_perkCardWidgets[i], m_perkCardPerks[i]);

		if (m_selectedPerk)
			RenderDetailsPanel(m_selectedPerk);
	}

	protected string FormatPoints(int points)
	{
		if (points == 1)
			return "1 point";
		return points.ToString() + " points";
	}

	protected int FindPerkCardIndex(string perkId)
	{
		for (int i = 0, count = m_perkCardPerks.Count(); i < count; i++)
		{
			RL_PerkDefinition def = m_perkCardPerks[i];
			if (def && def.perkId == perkId)
				return i;
		}
		return -1;
	}

	protected void OnLeftCategoryClicked(SCR_InputButtonComponent btn)
	{
		NavigateCategory(-1);
	}

	protected void OnRightCategoryClicked(SCR_InputButtonComponent btn)
	{
		NavigateCategory(1);
	}

	protected void NavigateCategory(int direction)
	{
		int count = m_accessibleCategories.Count();
		if (count <= 1) return;

		int idx = m_accessibleCategories.Find(m_currentCategory);
		if (idx == -1) idx = 0;

		idx += direction;
		if (idx < 0)        idx = count - 1;
		if (idx >= count)   idx = 0;

		m_currentCategory = m_accessibleCategories[idx];
		RenderCategoryTabSelection();
		PopulatePerkGrid();
		ResetDetailsPanel();
		FocusFirstPerkCard();
	}
}

class RL_PerkRequirementRow
{
	bool met;
	string text;
	string value;
}
