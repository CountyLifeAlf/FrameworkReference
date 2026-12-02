class RL_GarageUI : ChimeraMenuBase
{
	
	protected static const ref Color STATUS_AVAILABLE_COLOR  = Color.FromIntSRGB(0xFFF5A623);  // Shop amber
	protected static const ref Color STATUS_UNAVAILABLE_COLOR = new Color(0.5, 0.5,  0.55, 1.0);  // Muted slate
	protected static const ref Color STATUS_IMPOUNDED_COLOR  = new Color(1.0,  0.45, 0.4,  1.0);  // Coral
	protected static const ref Color STATUS_CHOPPED_COLOR    = new Color(1.0,  0.18, 0.545, 1.0); // Hot pink
	
	protected static const ref Color BAR_GOOD_COLOR    = Color.FromIntSRGB(0xFFF5A623);   // Shop amber
	protected static const ref Color BAR_WARN_COLOR    = new Color(1.0, 0.45, 0.4, 1.0);   // Coral
	protected static const ref Color BAR_DANGER_COLOR  = new Color(1.0, 0.18, 0.545, 1.0); // Hot pink
	
	protected static const int STATUS_AVAILABLE = 0;
	protected static const int STATUS_IMPOUNDED = 98;
	protected static const int STATUS_CHOPPED = 99;
	
	protected static bool IsRetrievableStatus(int status)
	{
		return status == STATUS_AVAILABLE || status == STATUS_IMPOUNDED || status == STATUS_CHOPPED;
	}
	
	protected RplId m_entityRplId;
	protected SCR_ChimeraCharacter m_character;
	protected RL_VehicleSystemComponent m_spawnComponent;
	
	protected Widget m_wRoot;
	protected RL_PreviewComponent m_previewManager;
	
	protected TextWidget m_wSelectedName;
	protected TextWidget m_wSelectedStatusText;
	
	protected TextWidget m_wSelectedPlate;
	protected TextWidget m_wSelectedPlateType;
	
	protected TextWidget m_wFuelText;
	protected TextWidget m_wFuelPctText;
	protected ImageWidget m_wFuelBarFill;
	protected Widget m_wFuelBarSpacer;
	
	protected TextWidget m_wConditionText;
	protected ImageWidget m_wConditionBarFill;
	protected Widget m_wConditionBarSpacer;
	
	protected TextWidget m_wStatSeats;
	protected TextWidget m_wStatHorsepower;
	protected TextWidget m_wStatTorque;
	protected TextWidget m_wStatRedline;
	protected TextWidget m_wStatGears;
	protected TextWidget m_wStatFuelTank;
	
	protected SCR_InputButtonComponent m_retrieveButton;
	
	protected ref array<ref RL_GarageItem> m_garageData;
	protected RL_GarageItem m_selectedItem;
	
	// The menu owns the local catalogue, cards, and preview world. Retrieval keeps
	// using the existing owned-character garage request and saved vehicle record.
	protected static const ResourceName CARD_LAYOUT = "{AF8C34F167616786}UI/Layouts/Shops/VehicleShop_Card.layout";
	protected static const ResourceName TAB_LAYOUT = "{C1FD87893205281F}UI/Layouts/Shops/ItemShop_CategoryTab.layout";
	protected static const ResourceName STUDIO_WORLD = "{B4249C4A648430E4}Prefabs/UI/Shops/RL_VehicleStudioWorld.et";
	protected static const vector STUDIO_VIEW_DIRECTION = "0.72 0.42 0.55";
	protected static const float STUDIO_DISTANCE_MULTIPLIER = 0.95;
	protected static const int SEARCH_MAX_RESULTS = 60;
	protected static const int ACTION_DEBOUNCE_MS = 250;

	protected Widget m_wTopBar;
	protected Widget m_wVehiclePanel;
	protected Widget m_wGaragePanel;
	protected Widget m_wItemRail;
	protected Widget m_wCategoryTabs;
	protected Widget m_wRailList;
	protected Widget m_wSearchGroup;
	protected Widget m_wSearchRoot;
	protected TextWidget m_wStatusText;
	protected TextWidget m_wSubtitle;
	protected TextWidget m_wRailTitle;
	protected TextWidget m_wRailCount;
	protected TextWidget m_wRailEmpty;
	protected TextWidget m_wShowUiHint;
	protected TextWidget m_wSelectionNote;
	protected SCR_EditBoxComponent m_SearchInput;
	protected SCR_InputButtonComponent m_BackHint;
	protected SCR_InputButtonComponent m_InspectHint;
	protected SCR_InputButtonComponent m_SearchHint;
	protected SCR_InputButtonComponent m_TabLeftHint;
	protected SCR_InputButtonComponent m_TabRightHint;
	protected ref RL_ItemShopPreviewInput m_PreviewInput;
	protected ref RL_ItemShopRailScroll m_RailScroll;
	protected ref RL_ShopCategoryTabs m_CategoryRows = new RL_ShopCategoryTabs();
	protected ref array<RL_ItemShopTabComponent> m_aTabs = {};
	protected ref array<RL_ItemShopCardComponent> m_aCards = {};
	protected ref array<ref RL_GarageItem> m_aRailItems = {};
	protected ref map<int, ref array<ref RL_GarageItem>> m_mGroups = new map<int, ref array<ref RL_GarageItem>>();
	protected ref map<ResourceName, string> m_mNames = new map<ResourceName, string>();
	protected ref map<string, int> m_mActionTicks = new map<string, int>();
	protected int m_iSelectedTab;
	protected int m_iSelectedCard = -1;
	protected bool m_bOpen;
	protected bool m_bInspecting;
	protected bool m_bTextEditing;
	protected bool m_bSuppressSearch;
	protected int m_iTextEditEndedTick;
	protected string m_sSearchQuery;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		RL_Hud.SetFullscreenMenuOpen(true);
		
		m_character = RL_Utils.GetLocalCharacter();
		
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		Widget previewContainer = m_wRoot.FindAnyWidget("ItemPreviewContainer");
		if (previewContainer)
			m_previewManager = RL_PreviewComponent.Cast(previewContainer.FindHandler(RL_PreviewComponent));
		if (m_previewManager)
		{
			m_previewManager.Initialize(m_character);
			m_previewManager.SetStudioMode(STUDIO_WORLD, STUDIO_VIEW_DIRECTION, STUDIO_DISTANCE_MULTIPLIER);
			m_previewManager.SetCameraMovementEnabled(false);
		}
		
		m_wSelectedName       = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedName"));
		m_wSelectedStatusText = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedStatusPill"));
		m_wSelectedPlate      = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedPlate"));
		m_wSelectedPlateType  = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedPlateType"));
		
		m_wFuelText      = TextWidget.Cast(m_wRoot.FindAnyWidget("fuelText"));
		m_wFuelPctText   = TextWidget.Cast(m_wRoot.FindAnyWidget("fuelPctText"));
		m_wFuelBarFill   = ImageWidget.Cast(m_wRoot.FindAnyWidget("fuelBarFill"));
		m_wFuelBarSpacer = m_wRoot.FindAnyWidget("fuelBarSpacer");
		
		m_wConditionText      = TextWidget.Cast(m_wRoot.FindAnyWidget("conditionText"));
		m_wConditionBarFill   = ImageWidget.Cast(m_wRoot.FindAnyWidget("conditionBarFill"));
		m_wConditionBarSpacer = m_wRoot.FindAnyWidget("conditionBarSpacer");
		
		m_wStatSeats      = TextWidget.Cast(m_wRoot.FindAnyWidget("statSeats"));
		m_wStatHorsepower = TextWidget.Cast(m_wRoot.FindAnyWidget("statHorsepower"));
		m_wStatTorque     = TextWidget.Cast(m_wRoot.FindAnyWidget("statTorque"));
		m_wStatRedline    = TextWidget.Cast(m_wRoot.FindAnyWidget("statRedline"));
		m_wStatGears      = TextWidget.Cast(m_wRoot.FindAnyWidget("statGears"));
		m_wStatFuelTank   = TextWidget.Cast(m_wRoot.FindAnyWidget("statFuelTank"));

		m_retrieveButton = RL_CoolButtonComponent.FindInputButton("RetrieveButtonRoot", m_wRoot);
		if (m_retrieveButton)
			m_retrieveButton.m_OnActivated.Insert(RetrieveVehicle);

		m_garageData = {};
		InitializeBrowser();
		ResetSelectionDisplay();
	}
	
	protected void InitializeBrowser()
	{
		m_bOpen = true;
		m_wTopBar = m_wRoot.FindAnyWidget("TopBar");
		m_wVehiclePanel = m_wRoot.FindAnyWidget("VehiclePanel");
		m_wGaragePanel = m_wRoot.FindAnyWidget("GaragePanel");
		m_wItemRail = m_wRoot.FindAnyWidget("ItemRail");
		m_wCategoryTabs = m_wRoot.FindAnyWidget("CategoryTabs");
		m_wRailList = m_wRoot.FindAnyWidget("RailList");
		m_wSearchGroup = m_wRoot.FindAnyWidget("SearchGroup");
		m_wSearchRoot = m_wRoot.FindAnyWidget("SearchEditBox");
		m_wStatusText = TextWidget.Cast(m_wRoot.FindAnyWidget("StatusText"));
		m_wSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("shopSubtitle"));
		m_wRailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("RailTitle"));
		m_wRailCount = TextWidget.Cast(m_wRoot.FindAnyWidget("RailCount"));
		m_wRailEmpty = TextWidget.Cast(m_wRoot.FindAnyWidget("RailEmpty"));
		m_wShowUiHint = TextWidget.Cast(m_wRoot.FindAnyWidget("ShowUiHint"));
		m_wSelectionNote = TextWidget.Cast(m_wRoot.FindAnyWidget("SelectionNote"));
		if (m_wSearchRoot) m_SearchInput = SCR_EditBoxComponent.Cast(m_wSearchRoot.FindHandler(SCR_EditBoxComponent));
		if (m_SearchInput)
		{
			m_SearchInput.SetPlaceholderText("Search vehicles or plates...");
			m_SearchInput.m_OnChanged.Insert(OnSearchChanged);
			m_SearchInput.m_OnWriteModeEnter.Insert(OnTextEditEnter);
			m_SearchInput.m_OnWriteModeLeave.Insert(OnTextEditLeave);
		}
		m_BackHint = SCR_InputButtonComponent.GetInputButtonComponent("BackHint", m_wRoot);
		m_InspectHint = SCR_InputButtonComponent.GetInputButtonComponent("InspectHint", m_wRoot);
		m_SearchHint = SCR_InputButtonComponent.GetInputButtonComponent("SearchHint", m_wRoot);
		m_TabLeftHint = SCR_InputButtonComponent.GetInputButtonComponent("TabLeftHint", m_wRoot);
		m_TabRightHint = SCR_InputButtonComponent.GetInputButtonComponent("TabRightHint", m_wRoot);
		if (m_BackHint) m_BackHint.m_OnActivated.Insert(OnBackButton);
		if (m_InspectHint) m_InspectHint.m_OnActivated.Insert(OnInspectButton);
		if (m_SearchHint) m_SearchHint.m_OnActivated.Insert(OnSearchHint);
		if (m_TabLeftHint) m_TabLeftHint.m_OnActivated.Insert(OnPreviousTab);
		if (m_TabRightHint) m_TabRightHint.m_OnActivated.Insert(OnNextTab);
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);
		input.AddActionListener("MenuConnectManual", EActionTrigger.DOWN, OnInspectAction);
		m_PreviewInput = new RL_ItemShopPreviewInput();
		m_PreviewInput.Attach(m_wRoot.FindAnyWidget("ItemPreviewContainer"));
		m_RailScroll = new RL_ItemShopRailScroll();
		m_RailScroll.Attach(m_wItemRail);
		SetStatus("Loading garage...");
		GetGame().GetCallqueue().CallLater(OnLoadTimeout, 15000, false);
	}

	override void OnMenuClose()
	{
		m_bOpen = false;
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnBackAction);
		input.RemoveActionListener("MenuConnectManual", EActionTrigger.DOWN, OnInspectAction);
		GetGame().GetCallqueue().Remove(ApplySearch);
		GetGame().GetCallqueue().Remove(OnLoadTimeout);
		if (m_SearchInput)
		{
			m_SearchInput.m_OnChanged.Remove(OnSearchChanged);
			m_SearchInput.m_OnWriteModeEnter.Remove(OnTextEditEnter);
			m_SearchInput.m_OnWriteModeLeave.Remove(OnTextEditLeave);
		}
		if (m_retrieveButton) m_retrieveButton.m_OnActivated.Remove(RetrieveVehicle);
		if (m_BackHint) m_BackHint.m_OnActivated.Remove(OnBackButton);
		if (m_InspectHint) m_InspectHint.m_OnActivated.Remove(OnInspectButton);
		if (m_SearchHint) m_SearchHint.m_OnActivated.Remove(OnSearchHint);
		if (m_TabLeftHint) m_TabLeftHint.m_OnActivated.Remove(OnPreviousTab);
		if (m_TabRightHint) m_TabRightHint.m_OnActivated.Remove(OnNextTab);
		if (m_PreviewInput) m_PreviewInput.Detach();
		if (m_RailScroll) m_RailScroll.Detach();
		m_PreviewInput = null;
		m_RailScroll = null;
		ClearRail();
		ClearTabs();
		if (m_previewManager) m_previewManager.DestroyPreview();
		m_previewManager = null;
		m_selectedItem = null;
		if (m_garageData) m_garageData.Clear();
		m_mGroups.Clear();
		m_mNames.Clear();
		m_spawnComponent = null;
		m_character = null;
		RL_Hud.SetFullscreenMenuOpen(false);
		super.OnMenuClose();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (!m_bOpen) return;
		if (!m_character || m_character.IsDeleted() || RL_MedicalUtils.IsWaitingForCpr(m_character))
		{
			CloseMenu();
			return;
		}
		m_CategoryRows.Update(m_wCategoryTabs, m_aTabs);
		if (m_RailScroll && !m_bInspecting) m_RailScroll.Update(tDelta);
		if (!m_previewManager) return;
		// Controller camera input belongs to inspect mode; browsing keeps its focus.
		if (m_PreviewInput && !m_bTextEditing && (m_bInspecting || GetGame().GetInputManager().IsUsingMouseAndKeyboard()))
		{
			vector rotation;
			float zoom;
			if (m_PreviewInput.Consume(tDelta, m_bInspecting, rotation, zoom))
			{
				m_previewManager.Orbit(-rotation[1], -rotation[0]);
				m_previewManager.Zoom(zoom);
			}
		}
		else if (m_PreviewInput) m_PreviewInput.Reset(null);
		m_previewManager.Update(tDelta);
	}

	void OnGarageLoaded(bool success, string results)
	{
		if (!m_bOpen || RL_Utils.IsDedicatedServer()) return;
		GetGame().GetCallqueue().Remove(OnLoadTimeout);
		if (!success || results.IsEmpty())
		{
			SetStatus("Garage unavailable. Close and try again.");
			return;
		}
		RL_GarageArray data = new RL_GarageArray();
		data.ExpandFromRAW(results);
		if (!data.data)
		{
			SetStatus("Garage unavailable. Close and try again.");
			return;
		}
		m_garageData = data.data;
		BuildGarageCatalog();
		if (m_wSubtitle) m_wSubtitle.SetText(string.Format("%1 OWNED VEHICLES", m_garageData.Count()));
		if (m_aTabs.IsEmpty())
		{
			ResetSelectionDisplay();
			SetStatus("You have no vehicles in this garage.");
			return;
		}
		SetStatus(string.Empty);
		// Prefer a retrievable vehicle on first open, while keeping the dealership category order.
		for (int i = 0; i < m_aTabs.Count(); i++)
		{
			array<ref RL_GarageItem> items = m_mGroups.Get(m_aTabs[i].GetCategoryId());
			foreach (RL_GarageItem item : items)
			{
				if (!CanRetrieve(item)) continue;
				SelectTab(i, false);
				SelectCard(m_aRailItems.Find(item), true);
				return;
			}
		}
		SelectTab(0, true);
	}

	protected void OnLoadTimeout()
	{
		if (m_bOpen) SetStatus("Garage did not respond. Close and try again.");
	}

	// Status still controls retrieval independently of the vehicle category.
	protected int GetVehicleStatus(RL_GarageItem item)
	{
		//if (item.GetPrefab().Contains("M998")) return 1;
		int status = item.GetStatus();
		if (IsRetrievableStatus(status)) return status;
		return 1;
	}

	// Tab = the vehicle's make, read from its prefab (RL_VehicleClassification); OTHER sorts last.
	protected int GetGroup(RL_GarageItem item)
	{
		return RL_VehicleClassification.MakeGroup(RL_VehicleClassification.GetMake(item.GetPrefab()));
	}

	protected string GetStatusLabel(RL_GarageItem item)
	{
		string label;
		Color color;
		ResolveStatusVisuals(GetVehicleStatus(item), label, color);
		return label;
	}

	protected string GetName(RL_GarageItem item)
	{
		string name;
		if (!m_mNames.Find(item.GetPrefab(), name))
		{
			name = RL_ShopUtils.GetEntityDisplayName(item.GetPrefab());
			if (name.IsEmpty()) name = "Unknown Vehicle";
			m_mNames.Set(item.GetPrefab(), name);
		}
		return name;
	}

	protected string GroupLabel(int group)
	{
		return RL_VehicleClassification.MakeLabel(group);
	}

	protected bool CanRetrieve(RL_GarageItem item)
	{
		return item && IsRetrievableStatus(GetVehicleStatus(item)) && GetName(item) != "Unknown Vehicle";
	}

	protected void BuildGarageCatalog()
	{
		ClearRail();
		ClearTabs();
		m_mGroups.Clear();
		m_mNames.Clear();
		foreach (RL_GarageItem item : m_garageData)
		{
			if (!item) continue;
			int group = GetGroup(item);
			if (!m_mGroups.Contains(group)) m_mGroups.Set(group, new array<ref RL_GarageItem>());
			m_mGroups.Get(group).Insert(item);
			GetName(item);
		}
		array<int> groups = {};
		for (int i = 0; i < m_mGroups.Count(); i++) groups.Insert(m_mGroups.GetKey(i));
		groups.Sort();
		foreach (int groupId : groups)
		{
			array<ref RL_GarageItem> items = m_mGroups.Get(groupId);
			if (!items || items.IsEmpty() || !m_wCategoryTabs) continue;
			SortVehicles(items);
			Widget root = GetGame().GetWorkspace().CreateWidgets(TAB_LAYOUT, m_wCategoryTabs);
			if (!root) continue;
			RL_ItemShopTabComponent tab = RL_ItemShopTabComponent.Cast(root.FindHandler(RL_ItemShopTabComponent));
			if (!tab) { root.RemoveFromHierarchy(); continue; }
			tab.SetData(groupId, GroupLabel(groupId), items.Count());
			tab.GetOnActivated().Insert(OnTabActivated);
			m_aTabs.Insert(tab);
		}
		m_CategoryRows.Invalidate();
		m_CategoryRows.Update(m_wCategoryTabs, m_aTabs);
	}

	protected void SortVehicles(array<ref RL_GarageItem> items)
	{
		for (int i = 0; i < items.Count() - 1; i++)
		{
			for (int j = 0; j < items.Count() - i - 1; j++)
			{
				int compare = GetName(items[j]).Compare(GetName(items[j + 1]));
				if (compare == 0) compare = items[j].GetLicensePlate().Compare(items[j + 1].GetLicensePlate());
				if (compare <= 0) continue;
				RL_GarageItem swap = items[j];
				items[j] = items[j + 1];
				items[j + 1] = swap;
			}
		}
	}

	protected void ClearTabs()
	{
		foreach (RL_ItemShopTabComponent tab : m_aTabs)
		{
			tab.GetOnActivated().Remove(OnTabActivated);
			tab.GetRootWidget().RemoveFromHierarchy();
		}
		m_aTabs.Clear();
	}

	protected void OnTabActivated(RL_ItemShopTabComponent tab)
	{
		if (!tab || m_bInspecting || m_bTextEditing) return;
		SelectTab(m_aTabs.Find(tab), true);
	}

	protected void SelectTab(int index, bool focusFirst)
	{
		if (index < 0 || index >= m_aTabs.Count()) return;
		m_iSelectedTab = index;
		ClearSearch();
		foreach (int i, RL_ItemShopTabComponent tab : m_aTabs) tab.SetSelected(i == index);
		int group = m_aTabs[index].GetCategoryId();
		FillRail(m_mGroups.Get(group), GroupLabel(group), focusFirst);
	}

	protected void OnPreviousTab(SCR_InputButtonComponent btn)
	{
		if (m_bInspecting || m_bTextEditing || m_aTabs.IsEmpty() || !AcceptAction("tab")) return;
		SelectTab((m_iSelectedTab + m_aTabs.Count() - 1) % m_aTabs.Count(), true);
	}

	protected void OnNextTab(SCR_InputButtonComponent btn)
	{
		if (m_bInspecting || m_bTextEditing || m_aTabs.IsEmpty() || !AcceptAction("tab")) return;
		SelectTab((m_iSelectedTab + 1) % m_aTabs.Count(), true);
	}

	protected void ClearRail()
	{
		foreach (RL_ItemShopCardComponent card : m_aCards)
		{
			card.GetOnActivated().Remove(OnCardActivated);
			card.GetOnFocused().Remove(OnCardActivated);
			card.GetRootWidget().RemoveFromHierarchy();
		}
		m_aCards.Clear();
		m_aRailItems.Clear();
		m_iSelectedCard = -1;
	}

	protected void FillRail(array<ref RL_GarageItem> items, string title, bool focusFirst)
	{
		ClearRail();
		ResetSelectionDisplay();
		SetStatus(string.Empty);
		if (m_RailScroll) m_RailScroll.ResetTarget();
		if (m_wRailTitle) m_wRailTitle.SetText(title);
		if (items && m_wRailList)
		{
			foreach (RL_GarageItem item : items)
			{
				Widget root = GetGame().GetWorkspace().CreateWidgets(CARD_LAYOUT, m_wRailList);
				if (!root) continue;
				RL_ItemShopCardComponent card = RL_ItemShopCardComponent.Cast(root.FindHandler(RL_ItemShopCardComponent));
				if (!card) { root.RemoveFromHierarchy(); continue; }
				string plate = item.GetLicensePlate();
				if (plate.IsEmpty()) plate = "No plate";
				card.SetData(m_aCards.Count(), GetName(item), plate + " - " + GetStatusLabel(item), item.GetPrefab(), null);
				TextWidget cardStatus = TextWidget.Cast(root.FindAnyWidget("CardPrice"));
				if (cardStatus) cardStatus.SetExactFontSize(11);
				card.SetDonator(false, false);
				card.GetOnActivated().Insert(OnCardActivated);
				card.GetOnFocused().Insert(OnCardActivated);
				m_aCards.Insert(card);
				m_aRailItems.Insert(item);
			}
		}
		if (m_wRailEmpty) m_wRailEmpty.SetVisible(m_aCards.IsEmpty());
		if (m_wRailCount) m_wRailCount.SetText(string.Format("%1 VEHICLES", m_aCards.Count()));
		SelectCard(0, focusFirst);
	}

	protected void OnCardActivated(RL_ItemShopCardComponent card)
	{
		if (!card || m_bInspecting) return;
		SelectCard(card.GetIndex(), false);
	}

	protected void SelectCard(int index, bool focus)
	{
		if (index < 0 || index >= m_aRailItems.Count()) return;
		if (focus) GetGame().GetWorkspace().SetFocusedWidget(m_aCards[index].GetRootWidget());
		if (index == m_iSelectedCard) return;
		m_iSelectedCard = index;
		foreach (int i, RL_ItemShopCardComponent card : m_aCards) card.SetSelected(i == index);
		RL_GarageItem item = m_aRailItems[index];
		m_selectedItem = null;
		if (CanRetrieve(item)) m_selectedItem = item;
		UpdatePreviewForItem(item);
		UpdateRightPanel(item, GetName(item));
		if (m_retrieveButton) m_retrieveButton.SetEnabled(m_selectedItem != null);
		if (m_wSelectionNote)
		{
			if (m_selectedItem) m_wSelectionNote.SetText("Retrieve this vehicle from the garage. Existing retrieval fees apply.");
			else m_wSelectionNote.SetText("This vehicle is currently unavailable for retrieval.");
		}
	}

	protected void OnSearchChanged(SCR_EditBoxComponent editBox, string text)
	{
		if (m_bSuppressSearch) return;
		GetGame().GetCallqueue().Remove(ApplySearch);
		GetGame().GetCallqueue().CallLater(ApplySearch, 150, false);
	}

	protected void ApplySearch()
	{
		if (!m_bOpen || !m_SearchInput || m_bInspecting) return;
		string query = m_SearchInput.GetValue();
		query.TrimInPlace();
		query.ToLower();
		if (query == m_sSearchQuery) return;
		m_sSearchQuery = query;
		if (query.IsEmpty()) { SelectTab(m_iSelectedTab, false); return; }
		array<ref RL_GarageItem> matches = {};
		foreach (RL_ItemShopTabComponent tab : m_aTabs)
		{
			tab.SetSelected(false);
			foreach (RL_GarageItem item : m_mGroups.Get(tab.GetCategoryId()))
			{
				string text = GetName(item) + " " + item.GetLicensePlate() + " " + GroupLabel(GetGroup(item)) + " " + GetStatusLabel(item);
				text.ToLower();
				if (text.Contains(query) && matches.Count() < SEARCH_MAX_RESULTS) matches.Insert(item);
			}
		}
		FillRail(matches, "SEARCH RESULTS", false);
		if (m_wRailCount && matches.Count() == SEARCH_MAX_RESULTS) m_wRailCount.SetText("FIRST 60 MATCHES - REFINE SEARCH");
	}

	protected void ClearSearch()
	{
		GetGame().GetCallqueue().Remove(ApplySearch);
		m_sSearchQuery = string.Empty;
		if (!m_SearchInput || m_SearchInput.GetValue().IsEmpty()) return;
		m_bSuppressSearch = true;
		m_SearchInput.SetValue(string.Empty);
		m_bSuppressSearch = false;
	}

	protected void OnSearchHint(SCR_InputButtonComponent btn)
	{
		if (m_bInspecting || !m_SearchInput || !m_wSearchRoot) return;
		GetGame().GetWorkspace().SetFocusedWidget(m_wSearchRoot);
		m_SearchInput.ActivateWriteMode(true);
	}

	protected void OnTextEditEnter() { m_bTextEditing = true; }
	protected void OnTextEditLeave(string text)
	{
		m_bTextEditing = false;
		m_iTextEditEndedTick = System.GetTickCount();
	}

	protected bool AcceptAction(string key)
	{
		int now = System.GetTickCount();
		int last;
		if (m_mActionTicks.Find(key, last) && now - last < ACTION_DEBOUNCE_MS) return false;
		m_mActionTicks.Set(key, now);
		return true;
	}

	protected void OnBackButton(SCR_InputButtonComponent btn) { OnBackAction(); }
	protected void OnBackAction()
	{
		if (m_bTextEditing || System.GetTickCount() - m_iTextEditEndedTick < ACTION_DEBOUNCE_MS || !AcceptAction("back")) return;
		if (m_bInspecting) { SetInspecting(false); return; }
		CloseMenu();
	}

	protected void OnInspectButton(SCR_InputButtonComponent btn) { OnInspectAction(); }
	protected void OnInspectAction()
	{
		if (m_bTextEditing || m_iSelectedCard < 0 || !m_previewManager || !m_previewManager.GetPreviewEntity() || !AcceptAction("inspect")) return;
		SetInspecting(!m_bInspecting);
	}

	protected void SetInspecting(bool inspecting)
	{
		m_bInspecting = inspecting;
		if (m_wTopBar) m_wTopBar.SetVisible(!inspecting);
		if (m_wVehiclePanel) m_wVehiclePanel.SetVisible(!inspecting);
		if (m_wGaragePanel) m_wGaragePanel.SetVisible(!inspecting);
		if (m_wItemRail) m_wItemRail.SetVisible(!inspecting);
		if (m_wSearchGroup) m_wSearchGroup.SetVisible(!inspecting);
		if (m_retrieveButton) m_retrieveButton.SetEnabled(!inspecting && m_selectedItem != null);
		if (m_wShowUiHint)
		{
			m_wShowUiHint.SetVisible(inspecting);
			if (GetGame().GetInputManager().IsUsingMouseAndKeyboard())
				m_wShowUiHint.SetText("INSPECT   -   DRAG TO ROTATE   -   WHEEL TO ZOOM   -   ESC OR V TO RETURN");
			else
				m_wShowUiHint.SetText("INSPECT   -   RIGHT STICK ROTATE   -   TRIGGERS ZOOM   -   B OR RIGHT STICK CLICK TO RETURN");
		}
		if (m_PreviewInput) m_PreviewInput.Reset(null);
		if (!inspecting && m_iSelectedCard >= 0 && m_iSelectedCard < m_aCards.Count())
			GetGame().GetWorkspace().SetFocusedWidget(m_aCards[m_iSelectedCard].GetRootWidget());
	}

	protected void SetStatus(string text)
	{
		if (!m_wStatusText) return;
		m_wStatusText.SetText(text);
		m_wStatusText.SetVisible(!text.IsEmpty());
	}

	protected void UpdatePreviewForItem(RL_GarageItem item)
	{
		if (!m_previewManager) return;
		m_previewManager.ConfigurePreviewFromPrefab(RL_PreviewDisplayMode.ITEM_VIEW, item.GetPrefab());
		
		if (m_PreviewInput) m_PreviewInput.Reset(null);
		bool hasPreview = m_previewManager.GetPreviewEntity() != null;
		m_previewManager.SetPreviewVisible(hasPreview);
		if (hasPreview) { ApplyVehicleColors(item); SetStatus(string.Empty); }
		else SetStatus("Preview unavailable for this vehicle.");
	}
	
	protected void ApplyVehicleColors(RL_GarageItem item)
	{
		string vehicleColors = item.GetVehicleColors();
		if (!vehicleColors || vehicleColors.IsEmpty()) return;
		
		GenericEntity previewEnt = m_previewManager.GetPreviewEntity();
		if (!previewEnt) return;
		
		Vehicle vehicle = Vehicle.Cast(previewEnt);
		if (vehicle)
		{
			HelicopterControllerComponent heliCtrl = HelicopterControllerComponent.Cast(vehicle.GetVehicleController());
			if (heliCtrl)
				return;
		}
		
		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(vehicleColors)) return;
		
		array<string> slotNames = {};
		array<int> slotColors = {};
		int bodyColor = -1;
		jsonCtx.ReadValue("slotNames", slotNames);
		jsonCtx.ReadValue("slotColors", slotColors);
		jsonCtx.ReadValue("bodyColor", bodyColor);
		
		RL_VehicleModsComponent modsComp = RL_Comp<RL_VehicleModsComponent>.Find(previewEnt);
		if (modsComp)
		{
			modsComp.ProcessSlotManager();
			modsComp.ApplyColors(slotNames, slotColors, bodyColor);
		}
	}
	
	protected void UpdateRightPanel(RL_GarageItem item, string displayName)
	{
		if (m_wSelectedName)
			m_wSelectedName.SetText(displayName);
		
		string statusLabel;
		Color statusColor;
		ResolveStatusVisuals(GetVehicleStatus(item), statusLabel, statusColor);
		if (m_wSelectedStatusText)
		{
			m_wSelectedStatusText.SetText(statusLabel);
			m_wSelectedStatusText.SetColor(statusColor);
		}
		
		string plate = item.GetLicensePlate();
		if (!plate || plate.IsEmpty())
			plate = "—";
		if (m_wSelectedPlate)
			m_wSelectedPlate.SetText(plate);
		
		if (m_wSelectedPlateType)
			m_wSelectedPlateType.SetText(GetPlateTypeLabel(item.GetPlateType()));
		
		UpdateFuelDisplay(item);
		UpdateConditionDisplay(item);
		UpdateSpecsDisplay();
	}
	
	protected void ResolveStatusVisuals(int status, out string label, out Color color)
	{
		switch (status)
		{
			case STATUS_AVAILABLE:
				label = "AVAILABLE";
				color = STATUS_AVAILABLE_COLOR;
				return;
			case STATUS_IMPOUNDED:
				label = "IMPOUNDED";
				color = STATUS_IMPOUNDED_COLOR;
				return;
			case STATUS_CHOPPED:
				label = "CHOPPED";
				color = STATUS_CHOPPED_COLOR;
				return;
		}
		
		label = "UNAVAILABLE";
		color = STATUS_UNAVAILABLE_COLOR;
	}
	
	protected string GetPlateTypeLabel(RL_ELicensePlateType plateType)
	{
		switch (plateType)
		{
			case RL_ELicensePlateType.GOV:     return "Government";
			case RL_ELicensePlateType.DONATOR: return "Donator";
		}
		return "Civilian";
	}
	
	protected void UpdateFuelDisplay(RL_GarageItem item)
	{
		float rawFuel = item.GetFuel();
		float fuelPct;
		if (rawFuel < 0)
			fuelPct = 1.0;
		else
			fuelPct = Math.Clamp(rawFuel, 0.0, 1.0);
		
		float maxFuel = -1;
		
		GenericEntity previewEnt;
		if (m_previewManager)
			previewEnt = m_previewManager.GetPreviewEntity();
		
		if (previewEnt)
		{
			SCR_FuelManagerComponent fuelMgr = SCR_FuelManagerComponent.Cast(previewEnt.FindComponent(SCR_FuelManagerComponent));
			if (fuelMgr)
				maxFuel = fuelMgr.GetTotalMaxFuel();
		}
		
		string fuelText;
		if (maxFuel > 0)
		{
			int currentLiters = Math.Round(maxFuel * fuelPct);
			int totalLiters = Math.Round(maxFuel);
			fuelText = string.Format("%1 / %2 L", currentLiters, totalLiters);
		}
		else
		{
			fuelText = "—";
		}
		
		if (m_wFuelText)
			m_wFuelText.SetText(fuelText);
		
		int pctInt = Math.Round(fuelPct * 100);
		if (m_wFuelPctText)
			m_wFuelPctText.SetText(string.Format("%1%%", pctInt));
		
		ApplyBarFill(m_wFuelBarFill, m_wFuelBarSpacer, fuelPct);
	}
	
	protected void UpdateConditionDisplay(RL_GarageItem item)
	{
		float conditionPct = ComputeConditionFromHitZones(item.GetHitZones());
		
		int pctInt = Math.Round(conditionPct * 100);
		if (m_wConditionText)
			m_wConditionText.SetText(string.Format("%1%%", pctInt));
		
		ApplyBarFill(m_wConditionBarFill, m_wConditionBarSpacer, conditionPct);
	}
	
	protected void UpdateSpecsDisplay()
	{
		GenericEntity previewEnt;
		if (m_previewManager)
			previewEnt = m_previewManager.GetPreviewEntity();
		
		if (!previewEnt)
		{
			ResetSpecsDisplay();
			return;
		}
		
		int seats = 0;
		BaseCompartmentManagerComponent compMgr = BaseCompartmentManagerComponent.Cast(previewEnt.FindComponent(BaseCompartmentManagerComponent));
		if (compMgr)
		{
			array<BaseCompartmentSlot> compartments = {};
			compMgr.GetCompartments(compartments);
			seats = compartments.Count();
		}
		if (m_wStatSeats)
			m_wStatSeats.SetText(seats.ToString());
		
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(previewEnt.FindComponent(VehicleWheeledSimulation));
		if (sim)
		{
			int hp     = Math.Round(sim.EngineGetPeakPower() / 0.7457);
			int torque = Math.Round(sim.EngineGetPeakTorque());
			int rpm    = Math.Round(sim.EngineGetRPMMax());
			int gears  = sim.GearboxForwardGearsCount();
			
			if (m_wStatHorsepower) m_wStatHorsepower.SetText(string.Format("%1 hp", hp));
			if (m_wStatTorque)     m_wStatTorque.SetText(string.Format("%1 Nm", torque));
			if (m_wStatRedline)    m_wStatRedline.SetText(string.Format("%1 rpm", FormatThousands(rpm)));
			if (m_wStatGears)      m_wStatGears.SetText(string.Format("%1F", gears));
		}
		else
		{
			SetTextOrDash(m_wStatHorsepower, "");
			SetTextOrDash(m_wStatTorque, "");
			SetTextOrDash(m_wStatRedline, "");
			SetTextOrDash(m_wStatGears, "");
		}
		
		SCR_FuelManagerComponent fuel = SCR_FuelManagerComponent.Cast(previewEnt.FindComponent(SCR_FuelManagerComponent));
		if (fuel)
		{
			int liters = Math.Round(fuel.GetTotalMaxFuel());
			if (m_wStatFuelTank)
				m_wStatFuelTank.SetText(string.Format("%1 L", liters));
		}
		else
		{
			SetTextOrDash(m_wStatFuelTank, "");
		}
	}
	
	protected void ResetSpecsDisplay()
	{
		SetTextOrDash(m_wStatSeats, "");
		SetTextOrDash(m_wStatHorsepower, "");
		SetTextOrDash(m_wStatTorque, "");
		SetTextOrDash(m_wStatRedline, "");
		SetTextOrDash(m_wStatGears, "");
		SetTextOrDash(m_wStatFuelTank, "");
	}
	
	protected void SetTextOrDash(TextWidget widget, string text)
	{
		if (!widget) return;
		if (text.IsEmpty())
			widget.SetText("—");
		else
			widget.SetText(text);
	}
	
	protected string FormatThousands(int value)
	{
		bool isNegative = value < 0;
		if (isNegative)
			value = Math.AbsInt(value);
		
		string raw = value.ToString();
		string result = "";
		int len = raw.Length();
		for (int i = 0; i < len; i++)
		{
			result = raw.Get(len - i - 1) + result;
			if ((i + 1) % 3 == 0 && i + 1 < len)
				result = "," + result;
		}
		
		if (isNegative)
			return "-" + result;
		return result;
	}
	
	protected float ComputeConditionFromHitZones(string hitZonesJson)
	{
		if (!hitZonesJson || hitZonesJson.IsEmpty())
			return 1.0;
		
		JsonLoadContext ctx = new JsonLoadContext();
		if (!ctx.LoadFromString(hitZonesJson))
			return 1.0;
		
		array<float> healths = {};
		ctx.ReadValue("healths", healths);
		if (!healths || healths.IsEmpty())
			return 1.0;
		
		float total = 0;
		int count = 0;
		foreach (float h : healths)
		{
			total += Math.Clamp(h, 0.0, 1.0);
			count++;
		}
		
		if (count <= 0)
			return 1.0;
		
		return total / count;
	}
	
	protected void ApplyBarFill(ImageWidget fill, Widget spacer, float pct)
	{
		if (!fill || !spacer) return;
		
		float clamped = Math.Clamp(pct, 0.0, 1.0);
		const float MIN_WEIGHT = 0.0001;
		
		float fillWeight  = Math.Max(clamped,        MIN_WEIGHT);
		float emptyWeight = Math.Max(1.0 - clamped,  MIN_WEIGHT);
		
		LayoutSlot.SetFillWeight(fill, fillWeight);
		LayoutSlot.SetFillWeight(spacer, emptyWeight);
		
		fill.SetColor(GetBarColorForPct(clamped));
	}
	
	protected Color GetBarColorForPct(float pct)
	{
		if (pct < 0.25)
			return BAR_DANGER_COLOR;
		if (pct < 0.6)
			return BAR_WARN_COLOR;
		return BAR_GOOD_COLOR;
	}
	
	protected void ResetSelectionDisplay()
	{
		m_selectedItem = null;
		if (m_previewManager) m_previewManager.SetPreviewVisible(false);
		if (m_retrieveButton) m_retrieveButton.SetEnabled(false);
		if (m_wSelectionNote) m_wSelectionNote.SetText("Select a vehicle to view its garage details.");
		
		if (m_wSelectedName)       m_wSelectedName.SetText("Select a vehicle");
		if (m_wSelectedStatusText)
		{
			m_wSelectedStatusText.SetText("—");
			m_wSelectedStatusText.SetColor(STATUS_UNAVAILABLE_COLOR);
		}
		if (m_wSelectedPlate)      m_wSelectedPlate.SetText("—");
		if (m_wSelectedPlateType)  m_wSelectedPlateType.SetText("—");
		if (m_wFuelText)           m_wFuelText.SetText("—");
		if (m_wFuelPctText)        m_wFuelPctText.SetText("0%");
		if (m_wConditionText)      m_wConditionText.SetText("100%");
		
		ApplyBarFill(m_wFuelBarFill, m_wFuelBarSpacer, 0.0);
		ApplyBarFill(m_wConditionBarFill, m_wConditionBarSpacer, 1.0);
		
		ResetSpecsDisplay();
	}
	
	void RetrieveVehicle(SCR_InputButtonComponent btn)
	{
		if (!m_bOpen || m_bInspecting || m_bTextEditing || !m_character || m_character.IsDeleted() || m_character.IsSpamming()) return;
		if (!m_selectedItem)
		{
			RL_Utils.Notify("Select a vehicle first.", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (!CanRetrieve(m_selectedItem))
		{
			RL_Utils.Notify("This vehicle cannot be retrieved.", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (!m_spawnComponent)
		{
			RL_Utils.Notify("Something went wrong, try another garage", "GARAGE", 5, RL_NotificationType.ERROR);
			Print("The garage needs a RL_VehicleSystemComponent component", LogLevel.ERROR);
			return;
		}

		if (!m_spawnComponent.AcceptsVehicleType(m_selectedItem.GetPrefab()))
		{
			string type = RL_VehicleClassification.TypeLabel(RL_VehicleClassification.GetType(m_selectedItem.GetPrefab()));
			type.ToLower();
			RL_Utils.Notify("This garage can't bring out a " + type + ".", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!m_spawnComponent.AcceptsVehicleCategory(m_selectedItem.GetPrefab()))
		{
			string category = RL_VehicleClassification.CategoryLabel(RL_VehicleClassification.GetCategory(m_selectedItem.GetPrefab()));
			category.ToLower();
			RL_Utils.Notify("This garage can't bring out that vehicle (" + category + ").", "GARAGE", 5, RL_NotificationType.ERROR);
			return;
		}

		if (m_character.RetrieveVehicle(m_entityRplId, m_selectedItem))
			CloseMenu();
	}
	
	void SetEntities(IEntity owner, IEntity player)
	{
		m_character = SCR_ChimeraCharacter.Cast(player);
		m_entityRplId = EPF_NetworkUtils.GetRplId(owner);
		m_spawnComponent = RL_Comp<RL_VehicleSystemComponent>.Find(owner);
	}
	
	void CloseMenu()
	{
		if (!m_bOpen) return;
		m_bOpen = false;
		RL_Utils.CloseMenu(this);
	}
}
