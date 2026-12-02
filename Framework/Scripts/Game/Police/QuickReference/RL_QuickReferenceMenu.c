// LVSO Quick Reference Guide (MDT app). Works like the Code of Laws reader, but is a separate menu so the charge
// picker is never touched. Index page: categories table + Quick Card tabs + Recently updated. Opening a category
// (or searching) switches to the browser page: entry list on the left, details on the right.
// Content: RL_QuickReference (generated from Tools/QuickReference/QuickReference.md).
// The same reader shows the Electronic Flight Board pilot's guide ("Open Flight Board" in aircraft cockpits,
// Tools/FlightBoard/FlightBoard.md) in its own preset and layout (UI/Layouts/FlightBoard/FlightBoard.layout, the
// same widget names with the aviation look).
modded enum ChimeraMenuPreset
{
	RL_FlightBoardMenu
}

enum RL_EQrView
{
	CATEGORY,
	SEARCH
}

enum RL_EQrRow
{
	ENTRY,
	LOOKUP
}

class RL_QuickReferenceMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 40;
	protected static const int CATEGORY_ROWS = 16;
	protected static const int QUICK_TABS = 6;
	protected static const int RECENT_ROWS = 5;
	protected static const int LOOKUP_STRIDE = 1000;
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
	protected Widget m_wIndexPage;
	protected Widget m_wBrowserPage;
	protected TextWidget m_wNavTitle;
	protected TextWidget m_wBreadcrumb;
	protected TextWidget m_wDetailTitle;
	protected TextWidget m_wDetailSubtitle;
	protected RichTextWidget m_wDetailBody;
	protected TextWidget m_wQuickTitle;
	protected RichTextWidget m_wQuickBody;
	protected TextWidget m_wFooterText;
	protected ScrollLayoutWidget m_wNavScroll;
	protected ScrollLayoutWidget m_wDetailScroll;
	protected ScrollLayoutWidget m_wQuickScroll;

	protected SCR_EditBoxComponent m_SearchInput;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_PrevButton;
	protected SCR_InputButtonComponent m_NextButton;
	protected SCR_InputButtonComponent m_LinkButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	// Index page
	protected ref array<SCR_ModularButtonComponent> m_aCategoryButtons = {};
	protected ref array<SCR_ModularButtonComponent> m_aTabButtons = {};
	protected ref array<int> m_aQuickEntries = {};
	protected ref array<SCR_ModularButtonComponent> m_aRecentButtons = {};
	protected ref array<int> m_aRecentEntries = {};
	protected int m_iQuickTab;

	// Browser page
	protected ref array<Widget> m_aRowRoots = {};
	protected ref array<SCR_ModularButtonComponent> m_aRowButtons = {};
	protected ref array<TextWidget> m_aRowTexts = {};
	protected ref array<int> m_aRowKinds = {};
	protected ref array<int> m_aRowValues = {};
	protected int m_iRowCount;

	protected bool m_bOnIndex = true;
	protected RL_EQrView m_eView = RL_EQrView.CATEGORY;
	protected int m_iCategory;
	protected int m_iPreSearchCategory = -1;
	protected int m_iPreSearchFocus;
	protected bool m_bFocused = true;
	protected Widget m_wLastFocused;
	protected int m_iFocusedRow = -1;
	protected float m_fInputGrace;
	protected int m_iLastHintKey = -1;
	protected RL_EQrGuide m_eGuide = RL_EQrGuide.LVSO;

	//------------------------------------------------------------------------------------------------
	static RL_QuickReferenceMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		RL_QuickReference.Use(RL_EQrGuide.LVSO);
		return RL_QuickReferenceMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_QuickReferenceMenu));
	}

	//! Electronic Flight Board pilot's guide, opened from the cockpit (RL_FlightBoardAction). Read-only, local UI.
	static RL_QuickReferenceMenu OpenFlightBoard()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		RL_QuickReference.Use(RL_EQrGuide.FLIGHT_BOARD);
		RL_QuickReferenceMenu menu = RL_QuickReferenceMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_FlightBoardMenu));
		if (!menu)
			RL_QuickReference.Use(RL_EQrGuide.LVSO);
		return menu;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_eGuide = RL_QuickReference.GetGuide();
		m_wRoot = GetRootWidget();
		m_wIndexPage = m_wRoot.FindAnyWidget("indexPage");
		m_wBrowserPage = m_wRoot.FindAnyWidget("browserPage");
		m_wNavTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("qrNavPanelTitle"));
		m_wBreadcrumb = TextWidget.Cast(m_wRoot.FindAnyWidget("navBreadcrumb"));
		m_wDetailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailTitle"));
		m_wDetailSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailSubtitle"));
		m_wDetailBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("detailBody"));
		m_wQuickTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("quickTitle"));
		m_wQuickBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("quickBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wNavScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("navScroll"));
		m_wDetailScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("detailScroll"));
		m_wQuickScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("quickScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("QrRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("QrRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("qrRowText" + i)));
			m_aRowKinds.Insert(0);
			m_aRowValues.Insert(0);
		}
		for (int i = 0; i < CATEGORY_ROWS; i++)
		{
			m_aCategoryButtons.Insert(HookButton("CategoryRow" + i));
		}
		for (int i = 0; i < QUICK_TABS; i++)
		{
			m_aTabButtons.Insert(HookButton("QuickTab" + i));
		}
		for (int i = 0; i < RECENT_ROWS; i++)
		{
			m_aRecentButtons.Insert(HookButton("RecentRow" + i));
		}
		m_CloseButton = HookButton("QrCloseButton");

		m_SearchInput = SCR_EditBoxComponent.GetEditBoxComponent("QrSearchEditBox", m_wRoot);
		if (m_SearchInput)
		{
			m_SearchInput.m_OnChanged.Insert(OnSearchChanged);
			m_SearchInput.m_OnWriteModeLeave.Insert(OnSearchWriteModeLeft);
		}

		m_BackButton = RL_CoolButtonComponent.FindInputButton("QrBackButtonRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);
		m_SelectHint = SCR_InputButtonComponent.GetInputButtonComponent("QrSelectHint", m_wRoot);
		m_PrevButton = SCR_InputButtonComponent.GetInputButtonComponent("QrPrevButton", m_wRoot);
		if (m_PrevButton)
			m_PrevButton.m_OnActivated.Insert(OnPrev);
		m_NextButton = SCR_InputButtonComponent.GetInputButtonComponent("QrNextButton", m_wRoot);
		if (m_NextButton)
			m_NextButton.m_OnActivated.Insert(OnNext);
		m_LinkButton = SCR_InputButtonComponent.GetInputButtonComponent("QrLinkButton", m_wRoot);
		if (m_LinkButton)
			m_LinkButton.m_OnActivated.Insert(OnLink);

		SetHeader();
		FillCategoryTable();
		FillQuickTabs();
		FillRecent();
		ShowIndexPage(0);
	}

	override void OnMenuClose()
	{
		array<SCR_ModularButtonComponent> all = {};
		all.InsertAll(m_aRowButtons);
		all.InsertAll(m_aCategoryButtons);
		all.InsertAll(m_aTabButtons);
		all.InsertAll(m_aRecentButtons);
		all.Insert(m_CloseButton);
		foreach (SCR_ModularButtonComponent comp : all)
		{
			if (comp)
				comp.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_SearchInput)
		{
			m_SearchInput.m_OnChanged.Remove(OnSearchChanged);
			m_SearchInput.m_OnWriteModeLeave.Remove(OnSearchWriteModeLeft);
		}
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_PrevButton)
			m_PrevButton.m_OnActivated.Remove(OnPrev);
		if (m_NextButton)
			m_NextButton.m_OnActivated.Remove(OnNext);
		if (m_LinkButton)
			m_LinkButton.m_OnActivated.Remove(OnLink);
		// The MDT tile reads the LVSO guide's date
		RL_QuickReference.Use(RL_EQrGuide.LVSO);
	}

	// Code of Laws opens on top: hide until it closes (same as the MDT).
	override void OnMenuFocusLost()
	{
		super.OnMenuFocusLost();
		m_bFocused = false;
		if (m_wRoot)
			m_wRoot.SetVisible(false);
	}

	override void OnMenuFocusGained()
	{
		super.OnMenuFocusGained();
		if (m_bFocused)
			return;
		m_bFocused = true;
		if (m_wRoot)
			m_wRoot.SetVisible(true);
		m_wLastFocused = null;
		m_iLastHintKey = -1;
		// Back on the row that opened the Code of Laws; UpdateFocus would pick the first row and swap the detail.
		if (IsUsingGamepad() && !m_bOnIndex && m_iFocusedRow >= 0 && m_iFocusedRow < m_iRowCount && m_aRowButtons[m_iFocusedRow])
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[m_iFocusedRow].GetRootWidget());
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (!m_bFocused)
			return;

		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;

		UpdateFocus();
		UpdateScroll(tDelta);
		UpdateFooter();
	}

	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button)
			return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp)
			comp.m_OnClicked.Insert(OnButtonClicked);
		return comp;
	}

	//------------------------------------------------------------------------------------------------
	// Index page
	//------------------------------------------------------------------------------------------------
	protected void SetHeader()
	{
		if (m_eGuide == RL_EQrGuide.FLIGHT_BOARD)
		{
			// The emblem is the layout's own texture
			string fbUpdated = RL_QuickReference.FormatDate(RL_QuickReference.GetUpdated());
			fbUpdated.ToUpper();
			SetText("headerTitle", "ELECTRONIC FLIGHT BOARD");
			SetText("headerSubtitle", "PILOT'S GUIDE  -  AIRPLANES, JETS AND HELICOPTERS  -  UPDATED " + fbUpdated);
			SetText("headerMotto", "AVIATE    NAVIGATE    COMMUNICATE");
			SetText("headerTagline", "USCG  -  LAKESIDE VALLEY AIRSPACE");
			SetText("guideUpdated", "Guide updated " + RL_QuickReference.FormatDate(RL_QuickReference.GetUpdated()));
			return;
		}

		ImageWidget seal = ImageWidget.Cast(m_wRoot.FindAnyWidget("seal"));
		ResourceName badge = RL_CityFeedVisuals.GetDepartmentTexture(RL_EDepartmentBadge.LVSO);
		if (seal && !badge.IsEmpty())
			seal.LoadImageTexture(0, badge);

		string updated = RL_QuickReference.FormatDate(RL_QuickReference.GetUpdated());
		updated.ToUpper();
		SetText("headerSubtitle", "LVSO GLOBAL OPERATING PROCEDURES  -  UPDATED " + updated);
		SetText("guideUpdated", "Guide updated " + RL_QuickReference.FormatDate(RL_QuickReference.GetUpdated()));
	}

	protected void FillCategoryTable()
	{
		array<ref RL_QrCategory> categories = RL_QuickReference.GetCategories();
		for (int i = 0; i < CATEGORY_ROWS; i++)
		{
			bool used = i < categories.Count();
			SetVisible("CategoryRow" + i + "Sizer", used);
			if (!used)
				continue;
			RL_QrCategory category = categories[i];
			SetText("catRowNo" + i, (i + 1).ToString());
			SetText("catRowTitle" + i, RL_QuickReference.Plain(category.GetTitle()));
			SetText("catRowBlurb" + i, RL_QuickReference.Plain(category.GetBlurb()));
			SetText("catRowCount" + i, RL_QuickReference.GetEntriesIn(i).Count().ToString());
		}
	}

	protected void FillQuickTabs()
	{
		m_aQuickEntries = RL_QuickReference.GetQuickCards();
		for (int i = 0; i < QUICK_TABS; i++)
		{
			bool used = i < m_aQuickEntries.Count();
			SetVisible("QuickTab" + i + "Sizer", used);
			if (used)
				SetText("quickTabText" + i, RL_QuickReference.GetEntry(m_aQuickEntries[i]).GetQuick());
		}
		SelectQuickTab(0);
	}

	protected void SelectQuickTab(int tab)
	{
		int tabs = Math.Min(QUICK_TABS, m_aQuickEntries.Count());
		if (tabs == 0)
			return;

		m_iQuickTab = Math.ClampInt(tab, 0, tabs - 1);
		for (int i = 0; i < QUICK_TABS; i++)
		{
			ImageWidget bg = ImageWidget.Cast(m_wRoot.FindAnyWidget("QuickTab" + i + "Bg"));
			TextWidget label = TextWidget.Cast(m_wRoot.FindAnyWidget("quickTabText" + i));
			bool selected = i == m_iQuickTab;
			if (bg)
			{
				if (selected && m_eGuide == RL_EQrGuide.FLIGHT_BOARD)
					bg.SetColor(Color.FromSRGBA(229, 165, 75, 255));
				else if (selected)
					bg.SetColor(Color.FromSRGBA(242, 194, 48, 255));
				else
					bg.SetColor(Color.FromSRGBA(5, 14, 25, 255));
			}
			if (label)
			{
				if (selected)
					label.SetColor(Color.FromSRGBA(8, 15, 26, 255));
				else
					label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
			}
		}

		RL_QrEntry entry = RL_QuickReference.GetEntry(m_aQuickEntries[m_iQuickTab]);
		if (m_wQuickTitle)
			m_wQuickTitle.SetText(RL_QuickReference.Plain(entry.GetTitle()));
		if (m_wQuickBody)
			m_wQuickBody.SetText(RL_QuickReference.RenderBody(entry));
		if (m_wQuickScroll)
			m_wQuickScroll.SetSliderPos(0, 0);
	}

	protected void FillRecent()
	{
		m_aRecentEntries = RL_QuickReference.GetRecent(RECENT_ROWS);
		for (int i = 0; i < RECENT_ROWS; i++)
		{
			bool used = i < m_aRecentEntries.Count();
			SetVisible("RecentRow" + i + "Sizer", used);
			if (!used)
				continue;
			int index = m_aRecentEntries[i];
			RL_QrEntry entry = RL_QuickReference.GetEntry(index);
			RL_QrCategory category = RL_QuickReference.GetCategory(RL_QuickReference.GetEntryCategory(index));
			string categoryTitle;
			if (category)
				categoryTitle = RL_QuickReference.Plain(category.GetTitle()) + "  >  ";
			SetText("recentRowText" + i, string.Format("%1     %2%3", RL_QuickReference.FormatShortDate(entry.GetUpdated()),
				categoryTitle, RL_QuickReference.Plain(entry.GetTitle())));
		}
	}

	protected void ShowIndexPage(int focusRow)
	{
		m_bOnIndex = true;
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(true);
		if (m_wBrowserPage)
			m_wBrowserPage.SetVisible(false);
		SetBreadcrumb(GuideName());

		m_wLastFocused = null;
		m_iFocusedRow = -1;
		int count = Math.Min(CATEGORY_ROWS, RL_QuickReference.GetCategories().Count());
		if (count > 0)
		{
			focusRow = Math.ClampInt(focusRow, 0, count - 1);
			if (m_aCategoryButtons[focusRow])
				GetGame().GetWorkspace().SetFocusedWidget(m_aCategoryButtons[focusRow].GetRootWidget());
		}
		UpdateFooter();
	}

	//------------------------------------------------------------------------------------------------
	// Browser page
	//------------------------------------------------------------------------------------------------
	protected void ShowBrowser(RL_EQrView view, int category, int focus)
	{
		m_bOnIndex = false;
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(false);
		if (m_wBrowserPage)
			m_wBrowserPage.SetVisible(true);

		m_eView = view;
		m_iCategory = category;
		m_iRowCount = 0;

		if (view == RL_EQrView.SEARCH)
			BuildSearch();
		else
			BuildCategory(category);

		for (int i = 0; i < ROW_POOL; i++)
		{
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(i < m_iRowCount);
		}

		if (m_wNavScroll)
			m_wNavScroll.SetSliderPos(0, 0);

		m_wLastFocused = null;
		m_iFocusedRow = -1;
		if (focus >= 0 && m_iRowCount > 0)
		{
			int row = Math.ClampInt(focus, 0, m_iRowCount - 1);
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[row].GetRootWidget());
			ShowDetail(row);
		}
		else if (m_iRowCount > 0)
		{
			ShowDetail(0);
		}
		else
		{
			SetDetail("No results", "", MUTED + NoResultsHint() + END);
		}
		UpdateFooter();
	}

	protected void AddRow(RL_EQrRow kind, int value, string label)
	{
		if (m_iRowCount >= ROW_POOL)
			return;
		m_aRowKinds[m_iRowCount] = kind;
		m_aRowValues[m_iRowCount] = value;
		if (m_aRowTexts[m_iRowCount])
			m_aRowTexts[m_iRowCount].SetText(label);
		m_iRowCount++;
	}

	protected void SetBreadcrumb(string breadcrumb)
	{
		if (m_wBreadcrumb)
			m_wBreadcrumb.SetText(breadcrumb);
	}

	protected string GuideName()
	{
		if (m_eGuide == RL_EQrGuide.FLIGHT_BOARD)
			return "Flight Board";
		return "Quick Reference";
	}

	protected string NoResultsHint()
	{
		if (m_eGuide == RL_EQrGuide.FLIGHT_BOARD)
			return "Nothing matches. Try a control like flaps, a key like F8, or a word like landing.";
		return "Nothing matches. Try another word, a 10-code or a rank.";
	}

	protected string CategoryTitle(int category)
	{
		RL_QrCategory info = RL_QuickReference.GetCategory(category);
		if (!info)
			return "";
		return RL_QuickReference.Plain(info.GetTitle());
	}

	protected void BuildCategory(int category)
	{
		string title = CategoryTitle(category);
		string upper = title;
		upper.ToUpper();
		if (m_wNavTitle)
			m_wNavTitle.SetText(upper);
		SetBreadcrumb(GuideName() + "  >  " + title);

		foreach (int index : RL_QuickReference.GetEntriesIn(category))
		{
			AddRow(RL_EQrRow.ENTRY, index, RL_QuickReference.Plain(RL_QuickReference.GetEntry(index).GetTitle()));
		}
	}

	protected void BuildSearch()
	{
		string query = "";
		if (m_SearchInput)
			query = m_SearchInput.GetValue().Trim();
		if (m_wNavTitle)
			m_wNavTitle.SetText("SEARCH");
		SetBreadcrumb(GuideName() + "  >  Search \"" + query + "\"");

		foreach (RL_QrHit hit : RL_QuickReference.Search(query, ROW_POOL))
		{
			RL_QrEntry entry = RL_QuickReference.GetEntry(hit.m_iEntry);
			if (hit.m_iLookup >= 0)
			{
				string text = RL_QuickReference.Plain(entry.GetLookupTexts()[hit.m_iLookup]);
				AddRow(RL_EQrRow.LOOKUP, hit.m_iEntry * LOOKUP_STRIDE + hit.m_iLookup, text);
				continue;
			}
			string label = CategoryTitle(RL_QuickReference.GetEntryCategory(hit.m_iEntry)) + "  >  " + RL_QuickReference.Plain(entry.GetTitle());
			AddRow(RL_EQrRow.ENTRY, hit.m_iEntry, label);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Detail panel
	//------------------------------------------------------------------------------------------------
	protected void ShowDetail(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;

		m_iFocusedRow = row;
		int value = m_aRowValues[row];
		if (m_aRowKinds[row] == RL_EQrRow.LOOKUP)
		{
			int entryIndex = value / LOOKUP_STRIDE;
			RL_QrEntry entry = RL_QuickReference.GetEntry(entryIndex);
			if (!entry)
				return;
			string lookup = RL_QuickReference.Plain(entry.GetLookupTexts()[value % LOOKUP_STRIDE]);
			SetDetail(lookup, "From " + RL_QuickReference.Plain(entry.GetTitle()) + "  -  " + Subtitle(entry), RL_QuickReference.RenderBody(entry));
		}
		else
		{
			RL_QrEntry entry = RL_QuickReference.GetEntry(value);
			if (!entry)
				return;
			SetDetail(RL_QuickReference.Plain(entry.GetTitle()), Subtitle(entry), RL_QuickReference.RenderBody(entry));
		}
		UpdateFooter();
	}

	protected string Subtitle(RL_QrEntry entry)
	{
		string subtitle = RL_QuickReference.Plain(entry.GetCite());
		if (!subtitle.IsEmpty())
			subtitle += "  -  ";
		return subtitle + "Updated " + RL_QuickReference.FormatDate(entry.GetUpdated());
	}

	protected void SetDetail(string title, string subtitle, string body)
	{
		if (m_wDetailTitle)
			m_wDetailTitle.SetText(title);
		if (m_wDetailSubtitle)
			m_wDetailSubtitle.SetText(subtitle);
		if (m_wDetailBody)
			m_wDetailBody.SetText(body);
		if (m_wDetailScroll)
			m_wDetailScroll.SetSliderPos(0, 0);
	}

	// Entry shown in the detail panel, or null.
	protected RL_QrEntry FocusedEntry()
	{
		if (m_bOnIndex || m_iFocusedRow < 0 || m_iFocusedRow >= m_iRowCount)
			return null;
		int value = m_aRowValues[m_iFocusedRow];
		if (m_aRowKinds[m_iFocusedRow] == RL_EQrRow.LOOKUP)
			value = value / LOOKUP_STRIDE;
		return RL_QuickReference.GetEntry(value);
	}

	protected void SetText(string widgetName, string value)
	{
		TextWidget widget = TextWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (widget)
			widget.SetText(value);
	}

	protected void SetVisible(string widgetName, bool visible)
	{
		Widget widget = m_wRoot.FindAnyWidget(widgetName);
		if (widget)
			widget.SetVisible(visible);
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button)
			return;

		if (button == m_CloseButton)
		{
			Close();
			return;
		}

		int categoryRow = m_aCategoryButtons.Find(button);
		if (categoryRow >= 0)
		{
			ShowBrowser(RL_EQrView.CATEGORY, categoryRow, 0);
			return;
		}

		int tab = m_aTabButtons.Find(button);
		if (tab >= 0)
		{
			SelectQuickTab(tab);
			return;
		}

		int recent = m_aRecentButtons.Find(button);
		if (recent >= 0 && recent < m_aRecentEntries.Count())
		{
			OpenEntry(m_aRecentEntries[recent]);
			return;
		}

		int row = m_aRowButtons.Find(button);
		if (row >= 0 && row < m_iRowCount)
			ShowDetail(row);
	}

	// Opens an entry's category with that entry selected.
	protected void OpenEntry(int index)
	{
		int category = RL_QuickReference.GetEntryCategory(index);
		if (category < 0)
			return;
		int focus = RL_QuickReference.GetEntriesIn(category).Find(index);
		ShowBrowser(RL_EQrView.CATEGORY, category, Math.Max(focus, 0));
	}

	protected void OnLink(SCR_InputButtonComponent btn)
	{
		if (IsSearchBusy())
			return;
		RL_QrEntry entry = FocusedEntry();
		if (entry && entry.GetLink() == RL_QuickReference.LINK_LAWS)
			RL_CodeOfLawsMenu.OpenReader();
	}

	// B: search -> previous view, category -> index, index -> close.
	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (IsSearchBusy())
			return;

		if (!m_bOnIndex && m_eView == RL_EQrView.SEARCH)
		{
			ClearSearch();
			return;
		}

		if (m_bOnIndex)
		{
			Close();
			return;
		}

		ShowIndexPage(m_iCategory);
	}

	protected void OnPrev(SCR_InputButtonComponent btn)
	{
		Step(-1);
	}

	protected void OnNext(SCR_InputButtonComponent btn)
	{
		Step(1);
	}

	// LB/RB: Quick Card tabs on the index, categories while one is open.
	protected void Step(int direction)
	{
		if (IsSearchBusy())
			return;

		if (m_bOnIndex)
		{
			int tabs = Math.Min(QUICK_TABS, m_aQuickEntries.Count());
			if (tabs > 0)
				SelectQuickTab((m_iQuickTab + direction + tabs) % tabs);
			return;
		}

		if (m_eView != RL_EQrView.CATEGORY)
			return;

		int count = Math.Min(CATEGORY_ROWS, RL_QuickReference.GetCategories().Count());
		if (count > 0)
			ShowBrowser(RL_EQrView.CATEGORY, (m_iCategory + direction + count) % count, 0);
	}

	protected void OnSearchChanged(SCR_EditBoxComponent editBox, string text)
	{
		string query = text.Trim();
		if (query.IsEmpty())
		{
			if (!m_bOnIndex && m_eView == RL_EQrView.SEARCH)
				RestoreFromSearch();
			return;
		}

		if (m_bOnIndex)
		{
			m_iPreSearchCategory = -1;
		}
		else if (m_eView != RL_EQrView.SEARCH)
		{
			m_iPreSearchCategory = m_iCategory;
			m_iPreSearchFocus = Math.Max(m_iFocusedRow, 0);
		}
		ShowBrowser(RL_EQrView.SEARCH, 0, -1); // keep focus in the search box while typing
	}

	protected void ClearSearch()
	{
		if (m_SearchInput)
			m_SearchInput.SetValue("");
		RestoreFromSearch();
	}

	protected void RestoreFromSearch()
	{
		if (m_iPreSearchCategory < 0)
			ShowIndexPage(0);
		else
			ShowBrowser(RL_EQrView.CATEGORY, m_iPreSearchCategory, m_iPreSearchFocus);
		m_iPreSearchCategory = -1;
	}

	protected void OnSearchWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	protected bool IsSearchBusy()
	{
		return m_fInputGrace > 0 || (m_SearchInput && m_SearchInput.IsInWriteMode());
	}

	//------------------------------------------------------------------------------------------------
	// Per-frame
	//------------------------------------------------------------------------------------------------
	protected void UpdateFocus()
	{
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (!focused && IsUsingGamepad())
		{
			if (m_bOnIndex && m_aCategoryButtons[0])
				GetGame().GetWorkspace().SetFocusedWidget(m_aCategoryButtons[0].GetRootWidget());
			else if (!m_bOnIndex && m_iRowCount > 0)
				GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[0].GetRootWidget());
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}

		if (focused == m_wLastFocused)
			return;
		m_wLastFocused = focused;

		if (m_bOnIndex)
		{
			// D-pad onto a tab shows it straight away.
			foreach (int tab, SCR_ModularButtonComponent tabButton : m_aTabButtons)
			{
				if (tabButton && tabButton.GetRootWidget() == focused && tab != m_iQuickTab && IsUsingGamepad())
					SelectQuickTab(tab);
			}
			return;
		}

		for (int i = 0; i < m_iRowCount; i++)
		{
			if (m_aRowButtons[i] && m_aRowButtons[i].GetRootWidget() == focused)
			{
				if (i != m_iFocusedRow)
					ShowDetail(i);

				// Keep the D-pad selection on screen; with a mouse the list stays where the user scrolled it.
				if (IsUsingGamepad() && m_wNavScroll && m_iRowCount > 1)
					m_wNavScroll.SetSliderPos(0, i / (m_iRowCount - 1.0));
				return;
			}
		}
	}

	// Right stick scrolls whichever text panel is showing.
	protected void UpdateScroll(float tDelta)
	{
		ScrollLayoutWidget scroll = m_wDetailScroll;
		if (m_bOnIndex)
			scroll = m_wQuickScroll;
		if (!scroll)
			return;

		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;

		// From the slider's real position: the index card and the detail panel share the stick.
		float x, y;
		scroll.GetSliderPos(x, y);
		scroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}

	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	// Footer glyph buttons and hint text follow the page, the focused entry and the input device.
	protected void UpdateFooter()
	{
		RL_QrEntry entry = FocusedEntry();
		bool link = entry != null && entry.GetLink() == RL_QuickReference.LINK_LAWS;
		bool categoryView = !m_bOnIndex && m_eView == RL_EQrView.CATEGORY;
		bool gamepad = IsUsingGamepad();

		int key = 0;
		if (m_bOnIndex) key += 1;
		if (link) key += 2;
		if (categoryView) key += 4;
		if (gamepad) key += 8;
		if (key == m_iLastHintKey)
			return;
		m_iLastHintKey = key;

		if (m_LinkButton)
			m_LinkButton.GetRootWidget().SetVisible(link);
		if (m_SelectHint)
			m_SelectHint.GetRootWidget().SetVisible(m_bOnIndex);

		bool stepping = m_bOnIndex || categoryView;
		if (m_PrevButton)
		{
			m_PrevButton.GetRootWidget().SetVisible(stepping);
			if (m_bOnIndex)
				m_PrevButton.SetLabel("Prev card");
			else
				m_PrevButton.SetLabel("Prev category");
		}
		if (m_NextButton)
		{
			m_NextButton.GetRootWidget().SetVisible(stepping);
			if (m_bOnIndex)
				m_NextButton.SetLabel("Next card");
			else
				m_NextButton.SetLabel("Next category");
		}

		if (!m_wFooterText)
			return;
		if (gamepad && m_bOnIndex)
			m_wFooterText.SetText("D-pad: categories, cards and updates     RS: scroll card");
		else if (gamepad)
			m_wFooterText.SetText("D-pad: browse     RS: scroll details");
		else if (m_bOnIndex)
			m_wFooterText.SetText("Click a category to open it. Esc closes.");
		else
			m_wFooterText.SetText("Click a row to read it. Esc goes back.");
	}
}
