// Shared shell for the Narcos shops (same layout/theme everywhere): category tabs,
// free-text search over the cached catalogue, a card rail with a drag bar, spotlight
// preview with inspect mode, controller-friendly hints, and donator presentation
// (gold star, gold spotlight with sparkles, and a lock for items above the player's
// donator level). Presentation only: every purchase is re-validated on the server,
// including the donator level (RL_ShopAccessUtils.IsDonatorLocked).
class RL_ShopMenuBase : RL_BasePreviewShop
{
	protected static const ResourceName TAB_LAYOUT = "{C1FD87893205281F}UI/Layouts/Shops/ItemShop_CategoryTab.layout";

	protected static const float SHOP_CLOSE_DISTANCE = 6.0;
	protected static const float DISTANCE_CHECK_INTERVAL = 0.5;
	protected static const int PENDING_TIMEOUT_MS = 12000;
	protected static const int SEARCH_DELAY_MS = 150;
	protected static const int SEARCH_MAX_RESULTS = 60;
	// Input buttons and menu listeners can both see one press; state swaps must fire once.
	protected static const int ACTION_DEBOUNCE_MS = 250;
	protected static const int SPECIAL_TAB_ID = -2;
	protected static const int SPARKLE_COUNT = 10;
	protected static const int COLOR_GOLD_BEAM = 0xFFFFD98A;
	protected static const int COLOR_GOLD_CORE = 0xFFFFE9B0;
	protected static const int COLOR_GOLD_FLOOR = 0xFFFFC94A;

	// Shared widgets (names are the same in every shop layout)
	protected Widget m_wTopBar;
	protected Widget m_wDetailsPanel;
	protected Widget m_wPurchasePanel;
	protected Widget m_wItemRail;
	protected Widget m_wCategoryTabs;
	protected Widget m_wRailList;
	protected Widget m_wRailEmpty;
	protected Widget m_wPendingText;
	protected Widget m_wSearchGroup;
	protected Widget m_wSearchRoot;
	protected Widget m_wDonatorLockBox;
	protected Widget m_wDonatorStar;
	protected Widget m_wDonatorGlow;
	protected Widget m_wDonatorSparkles;
	protected SCR_EditBoxComponent m_wSearchInput;
	protected TextWidget m_wShowUiHint;
	protected TextWidget m_wShopSubtitle;
	protected TextWidget m_wStatusText;
	protected TextWidget m_wRailTitle;
	protected TextWidget m_wRailCount;
	protected TextWidget m_wSelectedCategory;
	protected TextWidget m_wSelectedItemName;
	protected TextWidget m_wSelectedItemMeta;
	protected TextWidget m_wPlayerCashValue;
	protected TextWidget m_wDonatorLockText;
	protected SCR_InputButtonComponent m_wBackHint;
	protected SCR_InputButtonComponent m_wTabLeftHint;
	protected SCR_InputButtonComponent m_wTabRightHint;
	protected SCR_InputButtonComponent m_wInspectHint;
	protected SCR_InputButtonComponent m_wSearchHint;

	// Donator spotlight
	protected ref array<Widget> m_aSparkles = {};
	protected ref array<Widget> m_aSpotlightWidgets = {};
	protected ref array<ref Color> m_aSpotlightColors = {};
	protected ref array<int> m_aSpotlightGold = {};
	protected float m_fSparkleTime;
	protected bool m_bDonatorSpotlight;

	// Catalogue (client copy of the server's cached shop list; display only)
	protected ref map<int, ref array<ref RL_BaseShopItem>> m_mItemsByCategory;
	protected ref array<int> m_aTabCategories = {};
	protected ref map<ResourceName, string> m_mDisplayNameCache;
	protected ref map<ResourceName, string> m_mSearchNameCache;

	// Browse state
	protected ref array<RL_ItemShopTabComponent> m_aTabs = {};
	protected ref array<RL_ItemShopCardComponent> m_aCards = {};
	protected ref array<ref RL_BaseShopItem> m_aRailItems = {};
	protected RL_ItemShopTabComponent m_SpecialTab;
	// Tabs laid out in the category rows: every category, then the special tab while shown.
	protected ref array<RL_ItemShopTabComponent> m_aRowTabs = {};
	protected ref RL_ShopCategoryTabs m_CategoryRows = new RL_ShopCategoryTabs();
	protected bool m_bSpecialActive;
	protected int m_iSelectedTab = -1;
	protected int m_iLastCategoryTab;
	protected int m_iSelectedCard = -1;
	protected ref RL_BaseShopItem m_SelectedItem;
	protected string m_sSearchQuery;
	protected bool m_bSuppressSearch;

	protected ref RL_ItemShopPreviewInput m_PreviewInput;
	protected ref RL_ItemShopRailScroll m_RailScroll;
	protected bool m_bInspecting;
	protected bool m_bTxnPending;
	// Client mirror of the server checkout cooldown (UX only); tick it ends, 0 = none.
	protected int m_iCheckoutCooldownEndTick;
	protected bool m_bSubscribedToCharacter;
	protected vector m_vShopOrigin;
	protected float m_fDistanceCheckTimer;
	protected ref map<string, int> m_mActionTicks = new map<string, int>();
	// Esc/B while typing also reaches MenuBack (MenuTextEditContext); it must only end typing.
	protected bool m_bTextEditing;
	protected int m_iTextEditEndedTick;
	// "You have no cash" popup; Esc/B that dismisses it must not also close the shop.
	protected SCR_ConfigurableDialogUi m_NoCashDialog;
	protected int m_iNoCashDialogClosedTick;

	//------------------------------------------------------------------------------------------------
	// Hooks for each shop
	//------------------------------------------------------------------------------------------------
	protected ResourceName GetCardLayout() { return ResourceName.Empty; }
	protected ItemPreviewManagerEntity GetCardPreviewManager() { return null; }
	protected string GetShopTitle() { return "SHOP"; }
	protected string GetSpecialTabLabel() { return string.Empty; }
	protected int NormalizeCategory(int categoryId) { return categoryId; }
	//! Tab an item belongs to before NormalizeCategory; by default its shop listing's category.
	protected int GetItemCategory(RL_BaseShopItem item) { return item.GetCategory(); }
	protected void OnCatalogItemAdded(RL_BaseShopItem item, int categoryId) {}
	protected void ShowSpecialTab() {}
	//! Text for the banner across a card's thumbnail; empty hides it.
	protected string GetGunBannerText(RL_BaseShopItem item) { return string.Empty; }
	//! Catalogue and tabs are built; runs before the first tab is shown.
	protected void OnShopBuilt() {}
	//! The player chose this card (click/confirm, or moved focus onto it), not an automatic selection.
	protected void OnRailItemPicked(RL_BaseShopItem item) {}
	protected bool IsBrowsingFrozen() { return false; }
	protected bool HandleBackOverride() { return false; }
	protected bool CanInspect() { return m_SelectedItem != null; }
	//! Shops paid in cash: opening one with no cash shows a popup the player must acknowledge.
	protected bool RequiresCash() { return false; }
	protected void OnPreviewInput(float timeSlice) {}
	protected void UpdateActionButtons() {}
	protected void UpdatePlayerCash() {}
	protected void OnTxnResult(bool success, bool selling) {}

	protected string GetCategoryLabel(int categoryId)
	{
		return "OTHER";
	}

	//! Name on cards and in the details panel.
	protected string GetItemName(RL_BaseShopItem item)
	{
		return GetCachedDisplayName(item.GetPrefab());
	}

	//! Text under a card's name.
	protected string GetCardPriceText(RL_BaseShopItem item)
	{
		return FormatPrice(item.GetPrice());
	}

	//! Lock badge on a card; by default the donator lock.
	protected bool IsCardLocked(RL_BaseShopItem item)
	{
		return IsLocked(item);
	}

	//! Subclasses fill their own panels and call super for the shared details/donator state.
	protected void ShowSelection(RL_BaseShopItem item)
	{
		m_SelectedItem = item;
		ApplyDonatorSelection(item);
		if (!item)
		{
			SetText(m_wSelectedCategory, string.Empty);
			SetText(m_wSelectedItemName, "Select an item");
			SetText(m_wSelectedItemMeta, string.Empty);
			UpdateActionButtons();
			return;
		}
		SetText(m_wSelectedCategory, GetCategoryLabel(NormalizeCategory(GetItemCategory(item))));
		SetText(m_wSelectedItemName, GetItemName(item));
	}

	protected void FocusAfterInspect()
	{
		FocusCard(m_iSelectedCard);
	}

	//------------------------------------------------------------------------------------------------
	// Lifecycle
	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		// Menu-level listeners only for actions whose buttons can be hidden (inspect mode).
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		input.AddActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);
		input.AddActionListener("MenuConnectManual", EActionTrigger.DOWN, OnInspectAction);

		m_wTopBar = m_wRoot.FindAnyWidget("TopBar");
		m_wDetailsPanel = m_wRoot.FindAnyWidget("DetailsPanel");
		m_wPurchasePanel = m_wRoot.FindAnyWidget("PurchasePanel");
		m_wItemRail = m_wRoot.FindAnyWidget("ItemRail");
		m_wCategoryTabs = m_wRoot.FindAnyWidget("CategoryTabs");
		m_wRailList = m_wRoot.FindAnyWidget("RailList");
		m_wRailEmpty = m_wRoot.FindAnyWidget("RailEmpty");
		m_wPendingText = m_wRoot.FindAnyWidget("PendingText");
		m_wSearchGroup = m_wRoot.FindAnyWidget("SearchGroup");
		m_wDonatorLockBox = m_wRoot.FindAnyWidget("DonatorLockBox");
		m_wDonatorStar = m_wRoot.FindAnyWidget("selectedDonatorStar");
		m_wDonatorGlow = m_wRoot.FindAnyWidget("DonatorGlow");
		m_wDonatorSparkles = m_wRoot.FindAnyWidget("DonatorSparkles");
		m_wShowUiHint = TextWidget.Cast(m_wRoot.FindAnyWidget("ShowUiHint"));
		m_wShopSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("shopSubtitle"));
		m_wStatusText = TextWidget.Cast(m_wRoot.FindAnyWidget("StatusText"));
		m_wRailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("RailTitle"));
		m_wRailCount = TextWidget.Cast(m_wRoot.FindAnyWidget("RailCount"));
		m_wSelectedCategory = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedCategory"));
		m_wSelectedItemName = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedItemName"));
		m_wSelectedItemMeta = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedItemMeta"));
		m_wPlayerCashValue = TextWidget.Cast(m_wRoot.FindAnyWidget("playerCashValue"));
		m_wDonatorLockText = TextWidget.Cast(m_wRoot.FindAnyWidget("DonatorLockText"));

		m_wSearchRoot = m_wRoot.FindAnyWidget("SearchEditBox");
		if (m_wSearchRoot)
			m_wSearchInput = SCR_EditBoxComponent.Cast(m_wSearchRoot.FindHandler(SCR_EditBoxComponent));
		if (m_wSearchInput)
		{
			m_wSearchInput.SetPlaceholderText("Search the shop...");
			m_wSearchInput.m_OnChanged.Insert(OnSearchTextChanged);
			WatchTextEdit(m_wSearchInput, true);
		}

		m_wBackHint = SCR_InputButtonComponent.GetInputButtonComponent("BackHint", m_wRoot);
		if (m_wBackHint) m_wBackHint.m_OnActivated.Insert(OnBackButton);
		m_wTabLeftHint = SCR_InputButtonComponent.GetInputButtonComponent("TabLeftHint", m_wRoot);
		if (m_wTabLeftHint) m_wTabLeftHint.m_OnActivated.Insert(OnPreviousTab);
		m_wTabRightHint = SCR_InputButtonComponent.GetInputButtonComponent("TabRightHint", m_wRoot);
		if (m_wTabRightHint) m_wTabRightHint.m_OnActivated.Insert(OnNextTab);
		m_wInspectHint = SCR_InputButtonComponent.GetInputButtonComponent("InspectHint", m_wRoot);
		if (m_wInspectHint) m_wInspectHint.m_OnActivated.Insert(OnInspectButton);
		m_wSearchHint = SCR_InputButtonComponent.GetInputButtonComponent("SearchHint", m_wRoot);
		if (m_wSearchHint) m_wSearchHint.m_OnActivated.Insert(OnSearchHint);

		InitDonatorSpotlight();

		m_PreviewInput = new RL_ItemShopPreviewInput();
		m_PreviewInput.Attach(m_wRoot.FindAnyWidget("ItemPreviewContainer"));
		m_RailScroll = new RL_ItemShopRailScroll();
		m_RailScroll.Attach(m_wItemRail);

		SetStatus("Loading shop...");
	}

	override void OnMenuClose()
	{
		// Teardown lives here so forced closes (death, other menus) clean up too.
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);
		input.RemoveActionListener("MenuConnectManual", EActionTrigger.DOWN, OnInspectAction);
		CloseNoCashDialog();

		GetGame().GetCallqueue().Remove(OnPendingTimeout);
		GetGame().GetCallqueue().Remove(UpdateCheckoutCooldown);
		GetGame().GetCallqueue().Remove(ApplySearch);

		if (m_wSearchInput)
		{
			m_wSearchInput.m_OnChanged.Remove(OnSearchTextChanged);
			WatchTextEdit(m_wSearchInput, false);
		}
		if (m_buyButton) m_buyButton.m_OnActivated.Remove(OnPurchase);
		if (m_wBackHint) m_wBackHint.m_OnActivated.Remove(OnBackButton);
		if (m_wTabLeftHint) m_wTabLeftHint.m_OnActivated.Remove(OnPreviousTab);
		if (m_wTabRightHint) m_wTabRightHint.m_OnActivated.Remove(OnNextTab);
		if (m_wInspectHint) m_wInspectHint.m_OnActivated.Remove(OnInspectButton);
		if (m_wSearchHint) m_wSearchHint.m_OnActivated.Remove(OnSearchHint);

		if (m_PreviewInput) m_PreviewInput.Detach();
		m_PreviewInput = null;
		if (m_RailScroll) m_RailScroll.Detach();
		m_RailScroll = null;

		UnsubscribeCharacter();
		ClearRail();
		ClearTabs();

		super.OnMenuClose();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		m_CategoryRows.Update(m_wCategoryTabs, m_aRowTabs);
		OnPreviewInput(tDelta);
		if (m_RailScroll && !m_bInspecting && !IsBrowsingFrozen()) m_RailScroll.Update(tDelta);
		UpdateSparkles(tDelta);

		m_fDistanceCheckTimer += tDelta;
		if (m_fDistanceCheckTimer < DISTANCE_CHECK_INTERVAL) return;
		m_fDistanceCheckTimer = 0;

		// Mirror the server's proximity rule so the menu doesn't linger after walking away.
		if (m_character && m_vShopOrigin != vector.Zero && vector.Distance(m_character.GetOrigin(), m_vShopOrigin) > SHOP_CLOSE_DISTANCE)
		{
			RL_Utils.Notify("You walked away from the shop.", "SHOP", 3, RL_NotificationType.WARNING);
			CloseMenu();
		}
	}

	override void SetEntities(IEntity owner, IEntity player)
	{
		super.SetEntities(owner, player);
		if (owner) m_vShopOrigin = owner.GetOrigin();
		SubscribeCharacter();
		UpdatePlayerCash();
		if (RequiresCash() && m_character && m_character.GetCash() < 1) ShowNoCashDialog();
	}

	protected void ShowNoCashDialog()
	{
		if (m_NoCashDialog) return;
		// Vanilla single-OK warning dialog, centered and modal.
		m_NoCashDialog = SCR_ConfigurableDialogUi.CreateFromPreset(SCR_CommonDialogs.DIALOGS_CONFIG, "request_error");
		if (!m_NoCashDialog)
		{
			RL_Utils.Notify("You have no cash", "SHOP", 5, RL_NotificationType.WARNING);
			return;
		}
		m_NoCashDialog.SetTitle("NO CASH");
		m_NoCashDialog.SetMessage("You have no cash");
		m_NoCashDialog.m_OnClose.Insert(OnNoCashDialogClosed);
	}

	protected void OnNoCashDialogClosed(SCR_ConfigurableDialogUi dialog)
	{
		if (dialog) dialog.m_OnClose.Remove(OnNoCashDialogClosed);
		m_NoCashDialog = null;
		m_iNoCashDialogClosedTick = System.GetTickCount();
	}

	protected void CloseNoCashDialog()
	{
		if (!m_NoCashDialog) return;
		SCR_ConfigurableDialogUi dialog = m_NoCashDialog;
		m_NoCashDialog = null;
		dialog.m_OnClose.Remove(OnNoCashDialogClosed);
		dialog.Close();
	}

	protected void SubscribeCharacter()
	{
		if (!m_character || m_bSubscribedToCharacter) return;
		m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);
		m_character.GetOnItemShopTxn().Insert(OnShopTxn);
		m_bSubscribedToCharacter = true;
	}

	protected void UnsubscribeCharacter()
	{
		if (!m_bSubscribedToCharacter) return;
		m_bSubscribedToCharacter = false;
		if (!m_character) return;
		m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
		m_character.GetOnItemShopTxn().Remove(OnShopTxn);
	}

	protected void OnAccountUpdated()
	{
		UpdatePlayerCash();
	}

	protected void OnShopTxn(bool success, bool selling)
	{
		OnTxnResult(success, selling);
	}

	//! True at most once per ACTION_DEBOUNCE_MS for a key (one press seen by two listeners).
	protected bool AcceptAction(string key)
	{
		int now = System.GetTickCount();
		int last;
		if (m_mActionTicks.Find(key, last) && now - last < ACTION_DEBOUNCE_MS) return false;
		m_mActionTicks.Set(key, now);
		return true;
	}

	protected void WatchTextEdit(SCR_EditBoxComponent editBox, bool watch)
	{
		if (!editBox) return;
		if (watch)
		{
			editBox.m_OnWriteModeEnter.Insert(OnTextEditEnter);
			editBox.m_OnWriteModeLeave.Insert(OnTextEditLeave);
			return;
		}
		editBox.m_OnWriteModeEnter.Remove(OnTextEditEnter);
		editBox.m_OnWriteModeLeave.Remove(OnTextEditLeave);
	}

	protected void OnTextEditEnter()
	{
		m_bTextEditing = true;
	}

	protected void OnTextEditLeave(string text)
	{
		m_bTextEditing = false;
		m_iTextEditEndedTick = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	// Catalogue
	//------------------------------------------------------------------------------------------------
	override void OnShopLoaded(bool success, string results)
	{
		if (!success || results.IsEmpty())
		{
			SetStatus("This shop is unavailable right now.");
			return;
		}

		if (!ParseShopData(results))
		{
			SetStatus("This shop has nothing for sale.");
			return;
		}

		ShowCatalog();
	}

	//! Fills m_shopData from the backend rows; false when there is nothing to show.
	protected bool ParseShopData(string results)
	{
		RL_BaseShopArray castedResults = new RL_BaseShopArray();
		castedResults.ExpandFromRAW(results);
		if (!castedResults.data || castedResults.data.IsEmpty()) return false;
		m_shopData = castedResults.data;
		return true;
	}

	//! Builds the catalogue, tabs and first rail from m_shopData.
	protected void ShowCatalog()
	{
		BuildCatalog();
		BuildTabs();
		OnShopBuilt();

		if (m_aTabCategories.IsEmpty())
		{
			SetStatus("This shop has nothing for sale.");
			return;
		}

		SetStatus(string.Empty);
		SelectTab(0);
	}

	protected void BuildCatalog()
	{
		m_mItemsByCategory = new map<int, ref array<ref RL_BaseShopItem>>();
		m_mDisplayNameCache = new map<ResourceName, string>();
		m_mSearchNameCache = new map<ResourceName, string>();
		m_aTabCategories = {};

		int itemCount;
		foreach (RL_BaseShopItem shopItem : m_shopData)
		{
			if (!shopItem) continue;
			ResourceName prefab = shopItem.GetPrefab();
			string displayName = GetCachedDisplayName(prefab);
			if (displayName.IsEmpty()) continue;

			string searchName = displayName;
			searchName.ToLower();
			m_mSearchNameCache.Set(prefab, searchName);

			int categoryId = NormalizeCategory(GetItemCategory(shopItem));
			if (!m_mItemsByCategory.Contains(categoryId))
				m_mItemsByCategory.Set(categoryId, new array<ref RL_BaseShopItem>());
			m_mItemsByCategory.Get(categoryId).Insert(shopItem);
			itemCount++;

			OnCatalogItemAdded(shopItem, categoryId);
		}

		for (int i = 0; i < m_mItemsByCategory.Count(); i++)
		{
			m_aTabCategories.Insert(m_mItemsByCategory.GetKey(i));
			SortItemsByName(m_mItemsByCategory.GetElement(i));
		}
		m_aTabCategories.Sort();

		if (m_wShopTitle) m_wShopTitle.SetText(GetShopTitle());
		if (m_wShopSubtitle)
			m_wShopSubtitle.SetText(string.Format("%1 ITEMS  -  %2 CATEGORIES", itemCount, m_aTabCategories.Count()));
	}

	//------------------------------------------------------------------------------------------------
	// Tabs
	//------------------------------------------------------------------------------------------------
	protected void BuildTabs()
	{
		ClearTabs();
		if (!m_wCategoryTabs) return;

		foreach (int categoryId : m_aTabCategories)
		{
			RL_ItemShopTabComponent tab = CreateTab(categoryId, GetCategoryLabel(categoryId), m_mItemsByCategory.Get(categoryId).Count());
			if (tab) m_aTabs.Insert(tab);
		}

		// Optional contextual tab (e.g. FOR THIS GUN), shown by the shop when relevant.
		string specialLabel = GetSpecialTabLabel();
		if (!specialLabel.IsEmpty())
		{
			m_SpecialTab = CreateTab(SPECIAL_TAB_ID, specialLabel, 0);
			SetSpecialTabVisible(false);
		}
		RefreshCategoryRows();
	}

	protected void RefreshCategoryRows()
	{
		m_aRowTabs.Copy(m_aTabs);
		if (IsSpecialTabVisible()) m_aRowTabs.Insert(m_SpecialTab);
		m_CategoryRows.Invalidate();
		m_CategoryRows.Update(m_wCategoryTabs, m_aRowTabs);
	}

	protected RL_ItemShopTabComponent CreateTab(int categoryId, string label, int count)
	{
		Widget tabWidget = GetGame().GetWorkspace().CreateWidgets(TAB_LAYOUT, m_wCategoryTabs);
		if (!tabWidget)
		{
			Print("[RL_ShopMenuBase] Failed to create tab from " + TAB_LAYOUT, LogLevel.ERROR);
			return null;
		}
		RL_ItemShopTabComponent tab = RL_ItemShopTabComponent.Cast(tabWidget.FindHandler(RL_ItemShopTabComponent));
		if (!tab)
		{
			tabWidget.RemoveFromHierarchy();
			return null;
		}
		tab.SetData(categoryId, label, count);
		tab.GetOnActivated().Insert(OnTabActivated);
		return tab;
	}

	protected void ClearTabs()
	{
		m_aTabs.Clear();
		m_aRowTabs.Clear();
		m_SpecialTab = null;
		m_iSelectedTab = -1;
		m_bSpecialActive = false;
		RemoveAllChildren(m_wCategoryTabs);
	}

	protected void OnTabActivated(RL_ItemShopTabComponent tab)
	{
		if (!tab || IsBrowsingFrozen()) return;
		if (tab == m_SpecialTab)
		{
			ShowSpecialTab();
			return;
		}
		int index = m_aTabs.Find(tab);
		if (index >= 0) SelectTab(index);
	}

	protected bool IsSpecialTabVisible()
	{
		if (!m_SpecialTab) return false;
		Widget root = m_SpecialTab.GetRootWidget();
		return root && root.IsVisible();
	}

	protected void SetSpecialTabVisible(bool visible)
	{
		if (!m_SpecialTab) return;
		Widget root = m_SpecialTab.GetRootWidget();
		if (!root || root.IsVisible() == visible) return;
		root.SetVisible(visible);
		RefreshCategoryRows();
	}

	// Tab hints fire on click and on their action (LB/RB, Q/E); cycling includes the special tab.
	protected void OnPreviousTab(SCR_InputButtonComponent btn)
	{
		if (m_aTabs.IsEmpty() || IsBrowsingFrozen() || !AcceptAction("tab")) return;
		if (m_bSpecialActive)
		{
			SelectTab(m_aTabs.Count() - 1);
			return;
		}
		int index = m_iSelectedTab - 1;
		if (m_iSelectedTab < 0) index = m_iLastCategoryTab;
		if (index < 0)
		{
			if (IsSpecialTabVisible())
			{
				ShowSpecialTab();
				return;
			}
			index = m_aTabs.Count() - 1;
		}
		SelectTab(index);
	}

	protected void OnNextTab(SCR_InputButtonComponent btn)
	{
		if (m_aTabs.IsEmpty() || IsBrowsingFrozen() || !AcceptAction("tab")) return;
		if (m_bSpecialActive)
		{
			SelectTab(0);
			return;
		}
		int index = m_iSelectedTab + 1;
		if (m_iSelectedTab < 0) index = m_iLastCategoryTab;
		if (index >= m_aTabs.Count())
		{
			if (IsSpecialTabVisible())
			{
				ShowSpecialTab();
				return;
			}
			index = 0;
		}
		SelectTab(index);
	}

	protected void SelectTab(int index)
	{
		if (index < 0 || index >= m_aTabs.Count() || index >= m_aTabCategories.Count()) return;
		ClearSearchText();
		m_iSelectedTab = index;
		m_iLastCategoryTab = index;
		m_bSpecialActive = false;
		HighlightTabs();

		int categoryId = m_aTabCategories[index];
		FillRail(m_mItemsByCategory.Get(categoryId), GetCategoryLabel(categoryId), true);
	}

	//! For the special tab: shows a custom list with that tab highlighted.
	protected void ShowSpecialRail(array<ref RL_BaseShopItem> items, string title)
	{
		ClearSearchText();
		m_iSelectedTab = -1;
		m_bSpecialActive = true;
		HighlightTabs();
		FillRail(items, title, true);
	}

	protected void HighlightTabs()
	{
		foreach (int i, RL_ItemShopTabComponent tab : m_aTabs)
			tab.SetSelected(!m_bSpecialActive && i == m_iSelectedTab);
		if (m_SpecialTab) m_SpecialTab.SetSelected(m_bSpecialActive);
	}

	//------------------------------------------------------------------------------------------------
	// Search (filters the catalogue this menu already holds; never queries the backend)
	//------------------------------------------------------------------------------------------------
	// Signature of SCR_EditBoxComponent.m_OnChanged: (SCR_EditBoxComponent comp, string text)
	protected void OnSearchTextChanged(SCR_EditBoxComponent editBox, string text)
	{
		if (m_bSuppressSearch) return;
		GetGame().GetCallqueue().Remove(ApplySearch);
		GetGame().GetCallqueue().CallLater(ApplySearch, SEARCH_DELAY_MS, false);
	}

	protected void ApplySearch()
	{
		if (!m_wSearchInput || !m_mItemsByCategory || IsBrowsingFrozen()) return;

		string query = m_wSearchInput.GetValue();
		query.TrimInPlace();
		query.ToLower();
		if (query == m_sSearchQuery) return;
		m_sSearchQuery = query;

		if (query.IsEmpty())
		{
			SelectTab(Math.ClampInt(m_iLastCategoryTab, 0, m_aTabs.Count() - 1));
			return;
		}

		array<ref RL_BaseShopItem> results = {};
		foreach (int categoryId : m_aTabCategories)
		{
			string categoryLabel = GetCategoryLabel(categoryId);
			categoryLabel.ToLower();
			bool categoryMatch = categoryLabel.Contains(query);
			foreach (RL_BaseShopItem item : m_mItemsByCategory.Get(categoryId))
			{
				if (results.Count() >= SEARCH_MAX_RESULTS) break;
				string searchName;
				m_mSearchNameCache.Find(item.GetPrefab(), searchName);
				if (categoryMatch || searchName.Contains(query)) results.Insert(item);
			}
		}

		m_iSelectedTab = -1;
		m_bSpecialActive = false;
		HighlightTabs();
		// Don't move focus: the player is still typing.
		FillRail(results, string.Format("RESULTS FOR \"%1\"", m_wSearchInput.GetValue()), false);
		if (m_wRailEmpty && results.IsEmpty())
		{
			TextWidget emptyText = TextWidget.Cast(m_wRailEmpty);
			if (emptyText) emptyText.SetText("Nothing in this shop matches your search.");
		}
	}

	protected void ClearSearchText()
	{
		m_sSearchQuery = string.Empty;
		GetGame().GetCallqueue().Remove(ApplySearch);
		if (!m_wSearchInput || m_wSearchInput.GetValue().IsEmpty()) return;
		m_bSuppressSearch = true;
		m_wSearchInput.SetValue(string.Empty);
		m_bSuppressSearch = false;
	}

	protected void OnSearchHint(SCR_InputButtonComponent btn)
	{
		if (IsBrowsingFrozen() || m_bInspecting || !m_wSearchInput || !m_wSearchRoot || !AcceptAction("search")) return;
		GetGame().GetWorkspace().SetFocusedWidget(m_wSearchRoot);
		m_wSearchInput.ActivateWriteMode(true);
	}

	//------------------------------------------------------------------------------------------------
	// Card rail
	//------------------------------------------------------------------------------------------------
	protected void FillRail(array<ref RL_BaseShopItem> items, string title, bool focusFirst)
	{
		ClearRail();
		if (m_RailScroll) m_RailScroll.ResetTarget();
		if (m_wRailTitle) m_wRailTitle.SetText(title);

		int count;
		if (items) count = items.Count();
		if (m_wRailCount)
		{
			if (count == 1) m_wRailCount.SetText("1 ITEM");
			else m_wRailCount.SetText(string.Format("%1 ITEMS", count));
		}
		if (m_wRailEmpty)
		{
			m_wRailEmpty.SetVisible(count == 0);
			TextWidget emptyText = TextWidget.Cast(m_wRailEmpty);
			if (emptyText) emptyText.SetText("No items in this category.");
		}
		ResourceName cardLayout = GetCardLayout();
		if (count == 0 || !m_wRailList || cardLayout.IsEmpty())
		{
			ShowSelection(null);
			return;
		}

		ItemPreviewManagerEntity cardPreviews = GetCardPreviewManager();
		foreach (RL_BaseShopItem item : items)
		{
			Widget cardWidget = GetGame().GetWorkspace().CreateWidgets(cardLayout, m_wRailList);
			if (!cardWidget)
			{
				Print("[RL_ShopMenuBase] Failed to create card from " + cardLayout, LogLevel.ERROR);
				break;
			}
			RL_ItemShopCardComponent card = RL_ItemShopCardComponent.Cast(cardWidget.FindHandler(RL_ItemShopCardComponent));
			if (!card)
			{
				cardWidget.RemoveFromHierarchy();
				continue;
			}

			card.SetData(m_aCards.Count(), GetItemName(item), GetCardPriceText(item), item.GetPrefab(), cardPreviews);
			card.SetDonator(item.IsDonatorItem(), IsCardLocked(item));
			card.SetGunBanner(GetGunBannerText(item));
			card.GetOnActivated().Insert(OnCardActivated);
			card.GetOnFocused().Insert(OnCardFocused);
			m_aCards.Insert(card);
			m_aRailItems.Insert(item);
		}

		SelectCard(0, focusFirst);
	}

	//! Re-evaluates the FOR THE GUN banner on the cards already in the rail.
	protected void RefreshGunBanners()
	{
		foreach (int i, RL_ItemShopCardComponent card : m_aCards)
		{
			if (i < m_aRailItems.Count()) card.SetGunBanner(GetGunBannerText(m_aRailItems[i]));
		}
	}

	protected void ClearRail()
	{
		m_aCards.Clear();
		m_aRailItems.Clear();
		m_iSelectedCard = -1;
		RemoveAllChildren(m_wRailList);
	}

	protected void OnCardActivated(RL_ItemShopCardComponent card)
	{
		if (!card || IsBrowsingFrozen()) return;
		int index = card.GetIndex();
		SelectCard(index, false);
		if (index == m_iSelectedCard) OnRailItemPicked(m_aRailItems[index]);
	}

	protected void OnCardFocused(RL_ItemShopCardComponent card)
	{
		if (!card || IsBrowsingFrozen()) return;
		int index = card.GetIndex();
		// Refocusing the current card (rail fill, back from inspect/customize) isn't a pick.
		if (index == m_iSelectedCard) return;
		SelectCard(index, false);
		if (index == m_iSelectedCard) OnRailItemPicked(m_aRailItems[index]);
	}

	protected void SelectCard(int index, bool focus)
	{
		if (index < 0 || index >= m_aCards.Count() || index >= m_aRailItems.Count()) return;
		if (index != m_iSelectedCard)
		{
			m_iSelectedCard = index;
			foreach (int i, RL_ItemShopCardComponent card : m_aCards)
				card.SetSelected(i == index);

			ShowSelection(m_aRailItems[index]);
		}
		// Select before focusing so the resulting focus event reads as a refocus, not a pick.
		if (focus) FocusCard(index);
	}

	protected void FocusCard(int index)
	{
		if (m_bInspecting || index < 0 || index >= m_aCards.Count()) return;
		Widget cardRoot = m_aCards[index].GetRootWidget();
		if (cardRoot) GetGame().GetWorkspace().SetFocusedWidget(cardRoot);
	}

	//------------------------------------------------------------------------------------------------
	// Donator presentation (display only; the server enforces the level)
	//------------------------------------------------------------------------------------------------
	protected bool IsLocked(RL_BaseShopItem item)
	{
		return RL_ShopAccessUtils.IsDonatorLocked(m_character, item);
	}

	//! Notifies and returns true when the item is above the player's donator level.
	protected bool RejectIfLocked(RL_BaseShopItem item)
	{
		if (!IsLocked(item)) return false;
		RL_Utils.Notify(RL_ShopAccessUtils.GetDonatorLockMessage(item.GetDonatorLevel()), "SHOP", 6, RL_NotificationType.WARNING);
		return true;
	}

	protected void ApplyDonatorSelection(RL_BaseShopItem item)
	{
		bool donator = item && item.IsDonatorItem();
		bool locked = item && IsLocked(item);
		if (m_wDonatorStar) m_wDonatorStar.SetVisible(donator);
		if (m_wDonatorLockBox) m_wDonatorLockBox.SetVisible(locked);
		if (locked && m_wDonatorLockText) m_wDonatorLockText.SetText(RL_ShopAccessUtils.GetDonatorLockMessage(item.GetDonatorLevel()));
		SetDonatorSpotlight(donator);
	}

	protected void InitDonatorSpotlight()
	{
		m_aSparkles.Clear();
		for (int i = 0; i < SPARKLE_COUNT; i++)
		{
			Widget sparkle = m_wRoot.FindAnyWidget("Sparkle" + i);
			if (sparkle) m_aSparkles.Insert(sparkle);
		}

		m_aSpotlightWidgets.Clear();
		m_aSpotlightColors.Clear();
		m_aSpotlightGold.Clear();
		RegisterSpotlightWidget("SpotlightBeam", COLOR_GOLD_BEAM);
		RegisterSpotlightWidget("SpotlightCore", COLOR_GOLD_CORE);
		RegisterSpotlightWidget("SpotlightFloor", COLOR_GOLD_FLOOR);
		m_bDonatorSpotlight = true;
		SetDonatorSpotlight(false);
	}

	protected void RegisterSpotlightWidget(string name, int goldColor)
	{
		Widget w = m_wRoot.FindAnyWidget(name);
		if (!w) return;
		m_aSpotlightWidgets.Insert(w);
		m_aSpotlightColors.Insert(w.GetColor());
		m_aSpotlightGold.Insert(goldColor);
	}

	//! Donator items get a gold spotlight with twinkling sparkles.
	protected void SetDonatorSpotlight(bool enabled)
	{
		if (enabled == m_bDonatorSpotlight) return;
		m_bDonatorSpotlight = enabled;
		m_fSparkleTime = 0;
		if (m_wDonatorGlow) m_wDonatorGlow.SetVisible(enabled);
		if (m_wDonatorSparkles) m_wDonatorSparkles.SetVisible(enabled);
		foreach (int i, Widget w : m_aSpotlightWidgets)
		{
			if (enabled) w.SetColor(Color.FromIntSRGB(m_aSpotlightGold[i]));
			else w.SetColor(m_aSpotlightColors[i]);
		}
		if (!enabled)
		{
			foreach (Widget sparkle : m_aSparkles) sparkle.SetOpacity(0);
		}
	}

	protected void UpdateSparkles(float timeSlice)
	{
		if (!m_bDonatorSpotlight || m_aSparkles.IsEmpty()) return;
		m_fSparkleTime += timeSlice;
		foreach (int i, Widget sparkle : m_aSparkles)
		{
			// Each sparkle twinkles on its own rhythm: short bright peaks, long dark gaps.
			int rhythm = i % 4;
			float speed = 1.3 + rhythm * 0.45;
			float wave = Math.Sin(m_fSparkleTime * speed + i * 1.7);
			float opacity = Math.Max(0, wave);
			sparkle.SetOpacity(opacity * opacity * opacity);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Inspect (hide the UI; rotate with drag/right stick, zoom with wheel/triggers)
	//------------------------------------------------------------------------------------------------
	protected void OnInspectAction()
	{
		ToggleInspect();
	}

	protected void OnInspectButton(SCR_InputButtonComponent btn)
	{
		ToggleInspect();
	}

	protected void ToggleInspect()
	{
		if (!AcceptAction("inspect")) return;
		if (!m_bInspecting && !CanInspect()) return;
		SetInspecting(!m_bInspecting);
	}

	protected void SetInspecting(bool inspecting)
	{
		m_bInspecting = inspecting;
		if (m_wShowUiHint)
		{
			InputManager input = GetGame().GetInputManager();
			if (input && !input.IsUsingMouseAndKeyboard())
				m_wShowUiHint.SetText("INSPECT   -   RIGHT STICK ROTATE   -   TRIGGERS ZOOM   -   B OR RIGHT STICK CLICK TO RETURN");
			else
				m_wShowUiHint.SetText("INSPECT   -   DRAG TO ROTATE   -   WHEEL TO ZOOM   -   ESC OR V TO RETURN");
		}
		ApplyLayoutState();
		if (!inspecting) FocusAfterInspect();
	}

	protected void ApplyLayoutState()
	{
		bool visible = !m_bInspecting;
		bool frozen = IsBrowsingFrozen();
		if (m_wTopBar) m_wTopBar.SetVisible(visible);
		if (m_wDetailsPanel) m_wDetailsPanel.SetVisible(visible && !frozen);
		if (m_wPurchasePanel) m_wPurchasePanel.SetVisible(visible);
		// Browsing is frozen during multi-step flows (e.g. customizing) so the selection can't change.
		if (m_wItemRail) m_wItemRail.SetVisible(visible && !frozen);
		if (m_wSearchGroup) m_wSearchGroup.SetVisible(visible && !frozen);
		if (m_wShowUiHint) m_wShowUiHint.SetVisible(m_bInspecting);
		UpdateActionButtons();
	}

	protected void OnBackAction()
	{
		HandleBack();
	}

	protected void OnBackButton(SCR_InputButtonComponent btn)
	{
		HandleBack();
	}

	protected void HandleBack()
	{
		if (m_bTextEditing || System.GetTickCount() - m_iTextEditEndedTick < ACTION_DEBOUNCE_MS) return;
		if (m_NoCashDialog || System.GetTickCount() - m_iNoCashDialogClosedTick < ACTION_DEBOUNCE_MS) return;
		if (!AcceptAction("back")) return;
		if (m_bInspecting)
		{
			SetInspecting(false);
			return;
		}
		if (HandleBackOverride()) return;
		CloseMenu();
	}

	//------------------------------------------------------------------------------------------------
	// Pending transaction state
	//------------------------------------------------------------------------------------------------
	protected void SetPending(bool pending)
	{
		m_bTxnPending = pending;
		UpdatePendingText();
		UpdateActionButtons();

		// Menu-owned safety timer: the server may reject silently or time out.
		GetGame().GetCallqueue().Remove(OnPendingTimeout);
		if (pending) GetGame().GetCallqueue().CallLater(OnPendingTimeout, PENDING_TIMEOUT_MS, false);
	}

	protected void OnPendingTimeout()
	{
		if (m_bTxnPending) SetPending(false);
	}

	//! Status line under the purchase button: processing, or the checkout countdown.
	protected void UpdatePendingText()
	{
		if (!m_wPendingText) return;
		int cooldownMs = GetCheckoutCooldownMs();
		m_wPendingText.SetVisible(m_bTxnPending || cooldownMs > 0);

		TextWidget pendingText = TextWidget.Cast(m_wPendingText);
		if (!pendingText) return;
		if (m_bTxnPending) pendingText.SetText("Processing...");
		else if (cooldownMs > 0) pendingText.SetText(string.Format("Next checkout in %1s", (cooldownMs + 999) / 1000));
	}

	//------------------------------------------------------------------------------------------------
	// Checkout cooldown (UX mirror; the server enforces SHOP_CHECKOUT_COOLDOWN_MS itself)
	//------------------------------------------------------------------------------------------------
	protected void StartCheckoutCooldown()
	{
		m_iCheckoutCooldownEndTick = System.GetTickCount() + SCR_ChimeraCharacter.SHOP_CHECKOUT_COOLDOWN_MS;
		if (m_iCheckoutCooldownEndTick == 0) m_iCheckoutCooldownEndTick = 1;
		GetGame().GetCallqueue().Remove(UpdateCheckoutCooldown);
		GetGame().GetCallqueue().CallLater(UpdateCheckoutCooldown, 250, true);
		UpdatePendingText();
		UpdateActionButtons();
	}

	protected int GetCheckoutCooldownMs()
	{
		if (m_iCheckoutCooldownEndTick == 0) return 0;
		return Math.Max(0, m_iCheckoutCooldownEndTick - System.GetTickCount());
	}

	protected bool IsCheckoutCoolingDown()
	{
		return GetCheckoutCooldownMs() > 0;
	}

	//! Notifies and returns true while the checkout cooldown is running.
	protected bool RejectIfCheckoutCooling()
	{
		int cooldownMs = GetCheckoutCooldownMs();
		if (cooldownMs <= 0) return false;
		RL_Utils.Notify(string.Format("Please wait %1s before checking out again.", (cooldownMs + 999) / 1000), "SHOP", 3, RL_NotificationType.WARNING);
		return true;
	}

	protected void UpdateCheckoutCooldown()
	{
		if (GetCheckoutCooldownMs() <= 0)
		{
			m_iCheckoutCooldownEndTick = 0;
			GetGame().GetCallqueue().Remove(UpdateCheckoutCooldown);
			UpdateActionButtons();
		}
		UpdatePendingText();
	}

	//------------------------------------------------------------------------------------------------
	// Helpers
	//------------------------------------------------------------------------------------------------
	protected void PlayShopSound(string eventName)
	{
		if (m_character && !m_character.IsDeleted()) m_character.PlayCommonSoundLocally(eventName);
	}

	protected void SetStatus(string status)
	{
		if (!m_wStatusText) return;
		m_wStatusText.SetText(status);
		m_wStatusText.SetVisible(!status.IsEmpty());
	}

	protected void SetText(TextWidget widget, string value)
	{
		if (widget) widget.SetText(value);
	}

	protected string FormatPrice(int price)
	{
		if (price < 1) return "-";
		return RL_Utils.FormatMoney(price);
	}

	protected void RemoveAllChildren(Widget parent)
	{
		if (!parent) return;
		Widget child = parent.GetChildren();
		while (child)
		{
			Widget next = child.GetSibling();
			child.RemoveFromHierarchy();
			child = next;
		}
	}

	protected void SortItemsByName(array<ref RL_BaseShopItem> items)
	{
		if (!items) return;
		int count = items.Count();
		for (int i = 0; i < count - 1; i++)
		{
			for (int j = 0; j < count - i - 1; j++)
			{
				string nameA = GetItemName(items[j]);
				string nameB = GetItemName(items[j + 1]);
				if (nameA.Compare(nameB) > 0)
				{
					RL_BaseShopItem temp = items[j];
					items[j] = items[j + 1];
					items[j + 1] = temp;
				}
			}
		}
	}

	protected string GetCachedDisplayName(ResourceName prefab)
	{
		if (!m_mDisplayNameCache) m_mDisplayNameCache = new map<ResourceName, string>();
		string name;
		if (m_mDisplayNameCache.Find(prefab, name)) return name;
		name = RL_ShopUtils.GetEntityDisplayName(prefab);
		m_mDisplayNameCache.Set(prefab, name);
		return name;
	}
}
