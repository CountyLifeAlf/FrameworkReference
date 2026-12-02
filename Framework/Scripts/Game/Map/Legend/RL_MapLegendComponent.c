//! One place in a category's place list (third level)
class RL_MapLegendPlaceView
{
	RL_MapMarker m_Marker;
	Widget m_wRoot;
	Widget m_wFocus;
}

//! One category row inside an opened group card. Its arrow (or D-pad right) opens the list of its places by name.
class RL_MapLegendRowView
{
	int m_iCategory;
	Widget m_wRoot;
	Widget m_wButton;
	Widget m_wExpand;
	ImageWidget m_wChevron;
	Widget m_wPlaces;
	bool m_bPlacesOpen;
	ref array<ref RL_MapLegendPlaceView> m_aPlaces = {};
	Widget m_wFocus;
	ImageWidget m_wIcon;
	TextWidget m_wName;
	Widget m_wEye;
	TextWidget m_wBadge;
	ImageWidget m_wCheck;
}

//! One group card (Services, Money, ...). Rows are created the first time the card is opened.
class RL_MapLegendGroupView
{
	int m_iGroup;
	ref array<int> m_aCategories = {};
	Widget m_wRoot;
	Widget m_wHeader;
	Widget m_wHeaderFocus;
	Widget m_wCheckButton;
	ImageWidget m_wCheck;
	ImageWidget m_wChevron;
	TextWidget m_wCount;
	Widget m_wRows;
	ref array<ImageWidget> m_aStrip = {};
	ref array<ref RL_MapLegendRowView> m_aRows = {};
	bool m_bOpen;
}

//! A place the controller can stop on, top to bottom
class RL_MapLegendNavEntry
{
	int m_iKind;
	int m_iGroupView = -1;
	int m_iRow = -1;
	int m_iResult = -1;
	int m_iPlace = -1;
	Widget m_wRoot;
	Widget m_wFocus;
}

//! The map legend on the fullscreen map (UI/Layouts/Map/Legend/MapLegend.layout): search, filters by category saved in
//! RL_MapLegendSettings, reset. Groups start collapsed. The mouse uses the widgets directly. A controller focuses the
//! panel with D-pad right (RL_MapLegendFocus); while it has focus RL_MapUIComponent activates RL_MapLegendContext every
//! frame, which keeps the map's own stick, D-pad and B (close map) bindings quiet. Client-only: nothing here is sent
//! to the server.
class RL_MapLegendComponent : ScriptedWidgetComponent
{
	protected static const int KIND_SEARCH = 0;
	protected static const int KIND_GROUP = 1;
	protected static const int KIND_ROW = 2;
	protected static const int KIND_RESULT = 3;
	protected static const int KIND_RESET = 4;
	protected static const int KIND_PLACE = 5;
	protected static const int MAX_RESULTS = 30;
	protected static const int MAX_QUERY_LENGTH = 32;
	protected static const float PANEL_LEFT = 24;
	protected static const float PANEL_TOP = 24;
	//! Kept free under the panel: status rings, money bar and the map scale sit there
	protected static const float PANEL_BOTTOM_RESERVE = 104;

	protected RL_MapUIComponent m_MapUi;

	protected Widget m_wRoot;
	protected Widget m_wPanel;
	protected Widget m_wTab;
	protected Widget m_wContent;
	protected Widget m_wSearchButton;
	protected Widget m_wSearchFocus;
	protected EditBoxWidget m_wSearchEdit;
	protected RichTextWidget m_wSummary;
	protected TextWidget m_wSaved;
	protected Widget m_wBarFill;
	protected Widget m_wBarRest;
	protected SizeLayoutWidget m_wListSizer;
	protected ScrollLayoutWidget m_wScroll;
	protected Widget m_wListContent;
	protected Widget m_wGroupList;
	protected Widget m_wResultList;
	protected Widget m_wResetButton;
	protected Widget m_wResetFocus;
	protected Widget m_wResetHoldHint;
	protected Widget m_wHideButton;
	protected Widget m_wCenterButton;
	protected Widget m_wHints;
	protected SCR_InputButtonComponent m_HintSelect;
	protected SCR_InputButtonComponent m_HintAlt;
	protected SCR_InputButtonComponent m_HintSearch;
	protected SCR_InputButtonComponent m_HintBack;
	protected SCR_InputButtonComponent m_HintFocus;
	protected SCR_InputButtonComponent m_HintPlaces;

	protected ref array<ref RL_MapLegendGroupView> m_aGroups = {};
	protected ref array<ref RL_MapLegendNavEntry> m_aNav = {};
	protected ref array<RL_MapMarker> m_aResults = {};
	protected ref array<Widget> m_aResultWidgets = {};
	protected ref array<Widget> m_aResultFocus = {};

	protected int m_iFocus = -1;
	protected bool m_bPadFocus;
	protected bool m_bListening;
	protected bool m_bGamepad;
	protected bool m_bSearchWriting;
	protected string m_sLastText;
	protected string m_sQuery;
	protected int m_iHeightFrames;

	//------------------------------------------------------------------------------------------------
	// Resources
	//------------------------------------------------------------------------------------------------
	static ResourceName LegendLayout()
	{
		return "{17A4695124771336}UI/Layouts/Map/Legend/MapLegend.layout";
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName GroupLayout()
	{
		return "{70623113E271C5F8}UI/Layouts/Map/Legend/MapLegendGroup.layout";
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName RowLayout()
	{
		return "{D9969F6BD2B01E49}UI/Layouts/Map/Legend/MapLegendRow.layout";
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName PlaceLayout()
	{
		return "{8181D0632567DFEE}UI/Layouts/Map/Legend/MapLegendPlace.layout";
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName ResultLayout()
	{
		return "{10C70E0F77079105}UI/Layouts/Map/Legend/MapLegendResult.layout";
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName MarkerImageset()
	{
		return "{0A09C46D79C6D698}UI/Imagesets/MapMarkers/mapMarkerIcons.imageset";
	}

	//------------------------------------------------------------------------------------------------
	//! 0 off, 1 on, 2 some on
	protected static ResourceName CheckTexture(int state)
	{
		if (state == 1)
			return "{8E39E00A4269C2B3}UI/Textures/MapLegend/legend_check_on.edds";
		if (state == 2)
			return "{870CB2A700ABC9D4}UI/Textures/MapLegend/legend_check_part.edds";
		return "{C83B0150CE5493A9}UI/Textures/MapLegend/legend_check_off.edds";
	}

	//------------------------------------------------------------------------------------------------
	// Setup and teardown
	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		m_wRoot = w;
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		Teardown();
		super.HandlerDeattached(w);
	}

	//------------------------------------------------------------------------------------------------
	//! Called by RL_MapUIComponent right after it created the layout on map open
	void Init(RL_MapUIComponent mapUi)
	{
		m_MapUi = mapUi;
		BindWidgets();
		BuildGroups();

		GetGame().OnInputDeviceIsGamepadInvoker().Insert(OnInputDeviceIsGamepad);
		m_bGamepad = !GetGame().GetInputManager().IsUsingMouseAndKeyboard();

		ApplyPanelHidden();
		RefreshAll();
	}

	//------------------------------------------------------------------------------------------------
	//! Idempotent: map close, widget deletion
	void Teardown()
	{
		ReleasePad();
		GetGame().OnInputDeviceIsGamepadInvoker().Remove(OnInputDeviceIsGamepad);
		if (m_MapUi)
			m_MapUi.PeekLegendMarker(null);
		m_MapUi = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void BindWidgets()
	{
		m_wPanel = m_wRoot.FindAnyWidget("Panel");
		m_wTab = m_wRoot.FindAnyWidget("Tab");
		m_wContent = m_wRoot.FindAnyWidget("Content");
		m_wSearchButton = m_wRoot.FindAnyWidget("SearchButton");
		m_wSearchFocus = m_wRoot.FindAnyWidget("SearchFocus");
		m_wSearchEdit = EditBoxWidget.Cast(m_wRoot.FindAnyWidget("SearchEdit"));
		m_wSummary = RichTextWidget.Cast(m_wRoot.FindAnyWidget("SummaryText"));
		m_wSaved = TextWidget.Cast(m_wRoot.FindAnyWidget("SavedText"));
		m_wBarFill = m_wRoot.FindAnyWidget("BarFill");
		m_wBarRest = m_wRoot.FindAnyWidget("BarRest");
		m_wListSizer = SizeLayoutWidget.Cast(m_wRoot.FindAnyWidget("ListSizer"));
		m_wScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("ListScroll"));
		m_wListContent = m_wRoot.FindAnyWidget("ListContent");
		m_wGroupList = m_wRoot.FindAnyWidget("GroupList");
		m_wResultList = m_wRoot.FindAnyWidget("ResultList");
		m_wResetButton = m_wRoot.FindAnyWidget("ResetButton");
		m_wResetFocus = m_wRoot.FindAnyWidget("ResetFocus");
		m_wResetHoldHint = m_wRoot.FindAnyWidget("ResetHoldHint");
		m_wHideButton = m_wRoot.FindAnyWidget("HideButton");
		m_wCenterButton = m_wRoot.FindAnyWidget("CenterButton");
		m_wHints = m_wRoot.FindAnyWidget("Hints");

		m_HintSelect = FindInputButton("HintSelect");
		m_HintAlt = FindInputButton("HintAlt");
		m_HintSearch = FindInputButton("HintSearch");
		m_HintBack = FindInputButton("HintBack");
		m_HintFocus = FindInputButton("HintFocus");
		m_HintPlaces = FindInputButton("HintPlaces");

		// Face buttons in their controller colours; vanilla draws every prompt the same. D-pad prompts stay neutral.
		TintFaceButton(m_HintSelect, 0);
		TintFaceButton(m_HintBack, 1);
		TintFaceButton(m_HintAlt, 2);
		TintFaceButton(m_HintSearch, 3);
		TintFaceButton(FindInputButton("ResetHoldHint"), 0);

		HookItem(m_wSearchButton);
		HookItem(m_wResetButton);
		HookItem(m_wHideButton);
		HookItem(m_wCenterButton);

		// Same icon the vanilla tool strip button used (RL_MapPlayerIndicator)
		ImageWidget centerIcon = ImageWidget.Cast(m_wRoot.FindAnyWidget("CenterIcon"));
		if (centerIcon)
			centerIcon.LoadImageFromSet(0, "{E75FB4134580A496}UI/Textures/Cursor/cursors.imageset", "zoom");
		HookItem(m_wTab);

		if (m_wSearchEdit)
			m_wSearchEdit.SetFlags(WidgetFlags.NO_LOCALIZATION);

		// Hint buttons only show prompts; the D-pad must not land on them
		Widget hint = m_wHints;
		if (hint)
		{
			Widget child = hint.GetChildren();
			while (child)
			{
				child.SetFlags(WidgetFlags.NOFOCUS);
				child = child.GetSibling();
			}
		}

		SetBrandText();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_InputButtonComponent FindInputButton(string name)
	{
		Widget w = m_wRoot.FindAnyWidget(name);
		if (!w)
			return null;
		return SCR_InputButtonComponent.Cast(w.FindHandler(SCR_InputButtonComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! faceButton: 0 bottom (A / cross), 1 right (B / circle), 2 left (X / square), 3 top (Y / triangle)
	protected void TintFaceButton(SCR_InputButtonComponent hint, int faceButton)
	{
		if (!hint)
			return;
		Color color = FaceButtonColor(faceButton);
		hint.m_ActionDefault = color;
		hint.m_ActionHovered = color;
		// The prompt applies its colour a frame after it is created; refresh in case it already did
		ScriptInvokerVoid refresh = hint.GetOnUpdateEnableColor();
		if (refresh)
			refresh.Invoke();
	}

	//------------------------------------------------------------------------------------------------
	protected static Color FaceButtonColor(int faceButton)
	{
		EPlatform platform = System.GetPlatform();
		if (platform == EPlatform.PS4 || platform == EPlatform.PS5 || platform == EPlatform.PS5_PRO)
		{
			switch (faceButton)
			{
				case 0: return Color.FromSRGBA(124, 178, 232, 255);	// cross, blue
				case 1: return Color.FromSRGBA(232, 86, 91, 255);	// circle, red
				case 2: return Color.FromSRGBA(229, 138, 196, 255);	// square, pink
				case 3: return Color.FromSRGBA(57, 192, 165, 255);	// triangle, green
			}
		}

		switch (faceButton)
		{
			case 0: return Color.FromSRGBA(96, 185, 72, 255);	// A, green
			case 1: return Color.FromSRGBA(232, 68, 64, 255);	// B, red
			case 2: return Color.FromSRGBA(56, 136, 242, 255);	// X, blue
			case 3: return Color.FromSRGBA(245, 196, 44, 255);	// Y, yellow
		}
		return Color.FromSRGBA(255, 255, 255, 255);
	}

	//------------------------------------------------------------------------------------------------
	protected void HookItem(Widget w)
	{
		if (!w)
			return;
		RL_MapLegendItemComponent item = RL_MapLegendItemComponent.Cast(w.FindHandler(RL_MapLegendItemComponent));
		if (item)
			item.SetLegend(this);
	}

	//------------------------------------------------------------------------------------------------
	//! "N A R C O S   L I F E" with each letter on the Primary Flow gradient (blue, purple, amber)
	protected void SetBrandText()
	{
		RichTextWidget brand = RichTextWidget.Cast(m_wRoot.FindAnyWidget("Brand"));
		if (!brand)
			return;

		string word = "NARCOSLIFE";
		string text;
		int count = word.Length();
		for (int i = 0; i < count; i++)
		{
			float t = i / (count - 1.0);
			int r, g, b;
			if (t < 0.5)
			{
				float k = t / 0.5;
				r = Math.Round(0 + 168 * k);
				g = Math.Round(102 - 17 * k);
				b = Math.Round(255 - 8 * k);
			}
			else
			{
				float k2 = (t - 0.5) / 0.5;
				r = Math.Round(168 + 87 * k2);
				g = Math.Round(85 + 91 * k2);
				b = Math.Round(247 - 247 * k2);
			}
			if (i == 6)
				text += "   ";
			else if (i > 0)
				text += " ";
			text += "<color rgba='" + r + "," + g + "," + b + ",255'>" + word.Get(i) + "</color>";
		}
		brand.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildGroups()
	{
		if (!m_wGroupList || !m_MapUi)
			return;

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		int shownGroups;
		for (int g = 0; g < catalog.GroupCount(); g++)
		{
			RL_MapLegendGroup group = catalog.GetGroup(g);
			RL_MapLegendGroupView view = new RL_MapLegendGroupView();
			view.m_iGroup = g;
			foreach (int category : group.m_aCategories)
			{
				if (m_MapUi.GetLegendPlaceCount(category) > 0)
					view.m_aCategories.Insert(category);
			}
			if (view.m_aCategories.IsEmpty())
				continue;

			view.m_wRoot = GetGame().GetWorkspace().CreateWidgets(GroupLayout(), m_wGroupList);
			if (!view.m_wRoot)
			{
				Print("[RL_MapLegend] Could not create " + GroupLayout(), LogLevel.ERROR);
				continue;
			}

			view.m_wHeader = view.m_wRoot.FindAnyWidget("GroupHeader");
			view.m_wHeaderFocus = view.m_wRoot.FindAnyWidget("HeaderFocus");
			view.m_wCheckButton = view.m_wRoot.FindAnyWidget("GroupCheckButton");
			view.m_wCheck = ImageWidget.Cast(view.m_wRoot.FindAnyWidget("GroupCheck"));
			view.m_wChevron = ImageWidget.Cast(view.m_wRoot.FindAnyWidget("Chevron"));
			view.m_wCount = TextWidget.Cast(view.m_wRoot.FindAnyWidget("GroupCount"));
			view.m_wRows = view.m_wRoot.FindAnyWidget("Rows");
			HookItem(view.m_wHeader);
			HookItem(view.m_wCheckButton);

			TextWidget name = TextWidget.Cast(view.m_wRoot.FindAnyWidget("GroupName"));
			if (name)
			{
				string label = group.m_sLabel;
				label.ToUpper();
				name.SetText(label);
			}

			// Diamond colour cycles blue, purple, amber like the theme's bullets
			Widget diamond = view.m_wRoot.FindAnyWidget("Diamond");
			if (diamond)
			{
				int cycle = shownGroups % 3;
				if (cycle == 0)
					diamond.SetColor(Color.FromSRGBA(0, 102, 255, 255));
				else if (cycle == 1)
					diamond.SetColor(Color.FromSRGBA(168, 85, 247, 255));
				else
					diamond.SetColor(Color.FromSRGBA(255, 215, 0, 255));
			}
			shownGroups++;

			for (int s = 0; s < 8; s++)
			{
				ImageWidget strip = ImageWidget.Cast(view.m_wRoot.FindAnyWidget("Strip" + s));
				if (!strip)
					continue;
				view.m_aStrip.Insert(strip);
				if (s < view.m_aCategories.Count())
				{
					RL_MapLegendCategory category = catalog.GetCategory(view.m_aCategories[s]);
					if (strip.LoadImageFromSet(0, MarkerImageset(), category.m_sIcon))
						strip.SetVisible(true);
					else
						Print("[RL_MapLegend] Missing icon " + category.m_sIcon, LogLevel.WARNING);
				}
			}

			m_aGroups.Insert(view);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildRows(RL_MapLegendGroupView view)
	{
		if (!view.m_wRows || !view.m_aRows.IsEmpty())
			return;

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		foreach (int categoryIndex : view.m_aCategories)
		{
			RL_MapLegendCategory category = catalog.GetCategory(categoryIndex);
			Widget root = GetGame().GetWorkspace().CreateWidgets(RowLayout(), view.m_wRows);
			if (!root)
			{
				Print("[RL_MapLegend] Could not create " + RowLayout(), LogLevel.ERROR);
				return;
			}

			RL_MapLegendRowView row = new RL_MapLegendRowView();
			row.m_iCategory = categoryIndex;
			row.m_wRoot = root;
			row.m_wButton = root.FindAnyWidget("RowButton");
			row.m_wExpand = root.FindAnyWidget("RowExpand");
			row.m_wChevron = ImageWidget.Cast(root.FindAnyWidget("RowChevron"));
			row.m_wPlaces = root.FindAnyWidget("Places");
			row.m_wFocus = root.FindAnyWidget("RowFocus");
			row.m_wIcon = ImageWidget.Cast(root.FindAnyWidget("RowIcon"));
			row.m_wName = TextWidget.Cast(root.FindAnyWidget("RowName"));
			row.m_wEye = root.FindAnyWidget("RowEye");
			row.m_wBadge = TextWidget.Cast(root.FindAnyWidget("BadgeText"));
			row.m_wCheck = ImageWidget.Cast(root.FindAnyWidget("RowCheck"));
			HookItem(row.m_wButton);
			HookItem(row.m_wExpand);

			if (row.m_wIcon)
				row.m_wIcon.LoadImageFromSet(0, MarkerImageset(), category.m_sIcon);
			if (row.m_wName)
				row.m_wName.SetText(category.m_sLabel);
			if (row.m_wBadge)
				row.m_wBadge.SetText(m_MapUi.GetLegendPlaceCount(categoryIndex).ToString());

			view.m_aRows.Insert(row);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Rendering
	//------------------------------------------------------------------------------------------------
	protected void RefreshAll()
	{
		RefreshGroups();
		RefreshSummary();
		RebuildNav();
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshGroups()
	{
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
		Color idle = Color.FromSRGBA(232, 236, 241, 255);
		Color faint = Color.FromSRGBA(91, 97, 108, 255);

		foreach (RL_MapLegendGroupView view : m_aGroups)
		{
			int shown;
			foreach (int i, int categoryIndex : view.m_aCategories)
			{
				bool hidden = settings.IsHidden(catalog.GetCategory(categoryIndex).m_sId);
				if (!hidden)
					shown++;
				if (i < view.m_aStrip.Count())
				{
					ImageWidget strip = view.m_aStrip[i];
					if (hidden)
						strip.SetOpacity(0.25);
					else
						strip.SetOpacity(1);
				}
			}

			int state;
			if (shown == view.m_aCategories.Count())
				state = 1;
			else if (shown > 0)
				state = 2;
			if (view.m_wCheck)
				view.m_wCheck.LoadImageTexture(0, CheckTexture(state));
			if (view.m_wCheck && state == 0)
				view.m_wCheck.SetColor(Color.FromSRGBA(255, 255, 255, 56));
			else if (view.m_wCheck)
				view.m_wCheck.SetColor(Color.FromSRGBA(255, 255, 255, 255));
			if (view.m_wCount)
				view.m_wCount.SetText(shown.ToString() + "/" + view.m_aCategories.Count());
			if (view.m_wChevron)
			{
				if (view.m_bOpen)
					view.m_wChevron.SetRotation(90);
				else
					view.m_wChevron.SetRotation(0);
			}
			if (view.m_wRows)
				view.m_wRows.SetVisible(view.m_bOpen);

			foreach (RL_MapLegendRowView row : view.m_aRows)
			{
				bool rowHidden = settings.IsHidden(catalog.GetCategory(row.m_iCategory).m_sId);
				if (row.m_wCheck)
				{
					if (rowHidden)
					{
						row.m_wCheck.LoadImageTexture(0, CheckTexture(0));
						row.m_wCheck.SetColor(Color.FromSRGBA(255, 255, 255, 56));
					}
					else
					{
						row.m_wCheck.LoadImageTexture(0, CheckTexture(1));
						row.m_wCheck.SetColor(Color.FromSRGBA(255, 255, 255, 255));
					}
				}
				if (row.m_wEye)
					row.m_wEye.SetVisible(rowHidden);
				if (row.m_wChevron)
				{
					if (row.m_bPlacesOpen)
						row.m_wChevron.SetRotation(90);
					else
						row.m_wChevron.SetRotation(0);
				}
				if (row.m_wName)
				{
					if (rowHidden)
						row.m_wName.SetColor(faint);
					else
						row.m_wName.SetColor(idle);
				}
				if (row.m_wIcon)
				{
					if (rowHidden)
						row.m_wIcon.SetOpacity(0.3);
					else
						row.m_wIcon.SetOpacity(1);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshSummary()
	{
		if (!m_MapUi)
			return;

		int total = m_MapUi.GetLegendTotalPlaces();
		int shown = m_MapUi.GetLegendShownPlaces();
		if (m_wSummary)
		{
			if (IsSearching())
				m_wSummary.SetText("<color rgba='244,208,111,255'>" + m_aResults.Count() + "</color> PLACES  -  NEAREST FIRST");
			else
				m_wSummary.SetText("SHOWING <color rgba='244,208,111,255'>" + shown + "</color> OF " + total + " PLACES");
		}

		if (m_wBarFill && m_wBarRest)
		{
			LayoutSlot.SetFillWeight(m_wBarFill, Math.Max(shown, 0.001));
			LayoutSlot.SetFillWeight(m_wBarRest, Math.Max(total - shown, 0.001));
		}

		if (m_wSaved)
		{
			if (RL_MapLegendSettings.Get().LastSaveFailed())
			{
				m_wSaved.SetText("NOT SAVED");
				m_wSaved.SetColor(Color.FromSRGBA(229, 83, 75, 255));
			}
			else
			{
				m_wSaved.SetText("SAVED");
				m_wSaved.SetColor(Color.FromSRGBA(156, 163, 175, 255));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Top-to-bottom stops for the controller; keeps the focused widget when it still exists
	protected void RebuildNav()
	{
		Widget keep;
		if (m_iFocus >= 0 && m_iFocus < m_aNav.Count())
			keep = m_aNav[m_iFocus].m_wRoot;

		m_aNav.Clear();
		AddNav(KIND_SEARCH, -1, -1, -1, m_wSearchButton, m_wSearchFocus);
		if (IsSearching())
		{
			foreach (int r, Widget result : m_aResultWidgets)
			{
				AddNav(KIND_RESULT, -1, -1, r, result, m_aResultFocus[r]);
			}
		}
		else
		{
			foreach (int g, RL_MapLegendGroupView view : m_aGroups)
			{
				AddNav(KIND_GROUP, g, -1, -1, view.m_wHeader, view.m_wHeaderFocus);
				if (!view.m_bOpen)
					continue;
				foreach (int row, RL_MapLegendRowView rowView : view.m_aRows)
				{
					AddNav(KIND_ROW, g, row, -1, rowView.m_wButton, rowView.m_wFocus);
					if (!rowView.m_bPlacesOpen)
						continue;
					foreach (int place, RL_MapLegendPlaceView placeView : rowView.m_aPlaces)
					{
						AddNav(KIND_PLACE, g, row, -1, placeView.m_wRoot, placeView.m_wFocus);
						m_aNav[m_aNav.Count() - 1].m_iPlace = place;
					}
				}
			}
		}
		AddNav(KIND_RESET, -1, -1, -1, m_wResetButton, m_wResetFocus);

		m_iFocus = -1;
		if (keep)
			m_iFocus = FindNav(keep);
		if (m_iFocus < 0 && m_bPadFocus)
			m_iFocus = FirstContentStop();

		RefreshFocus();
		m_iHeightFrames = 2;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddNav(int kind, int groupView, int row, int result, Widget root, Widget focus)
	{
		if (!root)
			return;
		RL_MapLegendNavEntry entry = new RL_MapLegendNavEntry();
		entry.m_iKind = kind;
		entry.m_iGroupView = groupView;
		entry.m_iRow = row;
		entry.m_iResult = result;
		entry.m_wRoot = root;
		entry.m_wFocus = focus;
		m_aNav.Insert(entry);
	}

	//------------------------------------------------------------------------------------------------
	protected int FindNav(Widget root)
	{
		foreach (int i, RL_MapLegendNavEntry entry : m_aNav)
		{
			if (entry.m_wRoot == root)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! First group header (or result): where the controller lands when it enters the panel
	protected int FirstContentStop()
	{
		if (m_aNav.Count() > 1)
			return 1;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshFocus()
	{
		foreach (int i, RL_MapLegendNavEntry entry : m_aNav)
		{
			if (!entry.m_wFocus)
				continue;
			bool on = i == m_iFocus;
			if (entry.m_iKind == KIND_SEARCH && m_bSearchWriting)
				on = true;
			entry.m_wFocus.SetVisible(on);
		}
		RefreshHints();
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshHints()
	{
		// The prompts sit above the list, so showing or hiding them changes how tall the list may grow
		bool showHints = m_bGamepad && !IsPanelHidden();
		if (m_wHints && m_wHints.IsVisible() != showHints)
		{
			m_wHints.SetVisible(showHints);
			m_iHeightFrames = 2;
		}

		bool pad = m_bPadFocus;
		SetHintVisible(m_HintFocus, !pad);
		SetHintVisible(m_HintBack, pad);

		RL_MapLegendNavEntry entry = GetFocusedEntry();
		int kind = -1;
		if (entry)
			kind = entry.m_iKind;

		// On a category row the D-pad right "Places" prompt takes the search prompt's spot
		bool placesHint = kind == KIND_ROW && !m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow].m_bPlacesOpen;
		SetHintVisible(m_HintPlaces, pad && placesHint);
		SetHintVisible(m_HintSearch, pad && !placesHint);

		string select;
		string alt;
		if (kind == KIND_SEARCH)
			select = "Search";
		else if (kind == KIND_GROUP)
		{
			if (m_aGroups[entry.m_iGroupView].m_bOpen)
				select = "Close";
			else
				select = "Open";
			alt = "All on/off";
		}
		else if (kind == KIND_ROW)
		{
			select = "Show/hide";
			alt = "Only";
		}
		else if (kind == KIND_RESULT || kind == KIND_PLACE)
			select = "Go to";

		SetHintVisible(m_HintSelect, pad && !select.IsEmpty());
		if (m_HintSelect && !select.IsEmpty())
			m_HintSelect.SetLabel(select);
		SetHintVisible(m_HintAlt, pad && !alt.IsEmpty());
		if (m_HintAlt && !alt.IsEmpty())
			m_HintAlt.SetLabel(alt);
		if (m_HintBack)
		{
			if (IsSearching())
				m_HintBack.SetLabel("Clear");
			else
				m_HintBack.SetLabel("Map");
		}
		if (m_wResetHoldHint)
			m_wResetHoldHint.SetVisible(pad && kind == KIND_RESET);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetHintVisible(SCR_InputButtonComponent hint, bool visible)
	{
		if (hint && hint.GetRootWidget())
			hint.GetRootWidget().SetVisible(visible);
	}

	//------------------------------------------------------------------------------------------------
	protected RL_MapLegendNavEntry GetFocusedEntry()
	{
		if (m_iFocus < 0 || m_iFocus >= m_aNav.Count())
			return null;
		return m_aNav[m_iFocus];
	}

	//------------------------------------------------------------------------------------------------
	protected void SetFocusIndex(int index, bool scroll)
	{
		if (index < 0 || index >= m_aNav.Count())
			return;
		m_iFocus = index;
		RefreshFocus();
		if (scroll)
			ScrollIntoView(m_aNav[index].m_wRoot);
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps a list item visible inside the scroll, moving it as little as possible (same as Market-Bait)
	protected void ScrollIntoView(Widget child)
	{
		if (!m_wScroll || !child || !m_wListContent)
			return;

		// Only list items scroll; search and reset sit outside the list
		Widget parent = child.GetParent();
		while (parent && parent != m_wListContent)
		{
			parent = parent.GetParent();
		}
		if (!parent)
			return;

		float viewX, viewY, viewW, viewH;
		m_wScroll.GetScreenPos(viewX, viewY);
		m_wScroll.GetScreenSize(viewW, viewH);
		float childX, childY, childW, childH;
		child.GetScreenPos(childX, childY);
		child.GetScreenSize(childW, childH);
		float sliderX, sliderY;
		m_wScroll.GetSliderPosPixels(sliderX, sliderY);

		if (childY < viewY)
			sliderY -= viewY - childY;
		else if (childY + childH > viewY + viewH)
			sliderY += childY + childH - viewY - viewH;
		else
			return;
		m_wScroll.SetSliderPosPixels(0, sliderY);
	}

	//------------------------------------------------------------------------------------------------
	//! The list grows with its content up to the screen height, then scrolls. Uses last frame's measured sizes.
	protected void UpdateListHeight()
	{
		if (!m_wListSizer || !m_wListContent || !m_wContent)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float w, listH, panelH;
		m_wListContent.GetScreenSize(w, listH);
		m_wContent.GetScreenSize(w, panelH);
		listH = workspace.DPIUnscale(listH);
		panelH = workspace.DPIUnscale(panelH);

		float sizerW, sizerH;
		m_wListSizer.GetScreenSize(sizerW, sizerH);
		sizerH = workspace.DPIUnscale(sizerH);

		float fixedH = panelH - sizerH;
		if (fixedH < 200)
			fixedH = 360;

		float screenH = workspace.DPIUnscale(workspace.GetHeight());
		float maxList = screenH - PANEL_TOP - PANEL_BOTTOM_RESERVE - fixedH;
		float height = Math.Clamp(listH, 64, Math.Max(maxList, 64));
		m_wListSizer.SetHeightOverride(height);
	}

	//------------------------------------------------------------------------------------------------
	//! Called every frame by RL_MapUIComponent while the map is open
	void Update(float timeSlice)
	{
		if (m_iHeightFrames > 0)
		{
			m_iHeightFrames--;
			UpdateListHeight();
		}

		if (!m_wSearchEdit)
			return;

		bool writing = m_wSearchEdit.IsInWriteMode();
		if (writing || m_bSearchWriting)
		{
			string text = m_wSearchEdit.GetText();
			if (text != m_sLastText)
				OnSearchTextChanged(text);
		}

		if (writing != m_bSearchWriting)
		{
			m_bSearchWriting = writing;
			// Hand the D-pad back to the list once typing ends
			if (!writing && m_bPadFocus)
				GetGame().GetWorkspace().SetFocusedWidget(null);
			RefreshFocus();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Panel visibility
	//------------------------------------------------------------------------------------------------
	bool IsPanelHidden()
	{
		return RL_MapLegendSettings.Get().IsPanelHidden();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPanelHidden(bool hidden)
	{
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
		settings.SetPanelHidden(hidden);
		settings.Save();
		if (hidden)
			ReleasePad();
		ApplyPanelHidden();
		RefreshFocus();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyPanelHidden()
	{
		bool hidden = IsPanelHidden();
		if (m_wPanel)
		{
			m_wPanel.SetVisible(!hidden);
			FrameSlot.SetPos(m_wPanel, PANEL_LEFT, PANEL_TOP);
		}
		if (m_wTab)
		{
			m_wTab.SetVisible(hidden);
			FrameSlot.SetPos(m_wTab, PANEL_LEFT, PANEL_TOP);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Controller focus
	//------------------------------------------------------------------------------------------------
	bool IsPadFocused()
	{
		return m_bPadFocus;
	}

	//------------------------------------------------------------------------------------------------
	//! D-pad right on the map
	void FocusWithPad()
	{
		if (IsPanelHidden())
			SetPanelHidden(false);

		m_bPadFocus = true;
		GetGame().GetWorkspace().SetFocusedWidget(null);
		AddPadListeners();
		if (m_iFocus < 0)
			m_iFocus = FirstContentStop();
		SetFocusIndex(m_iFocus, true);
	}

	//------------------------------------------------------------------------------------------------
	void ReleasePad()
	{
		RemovePadListeners();
		if (!m_bPadFocus)
			return;
		m_bPadFocus = false;
		if (m_wSearchEdit && m_wSearchEdit.IsInWriteMode())
			GetGame().GetWorkspace().SetFocusedWidget(null);
		RefreshFocus();
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPadListeners()
	{
		if (m_bListening)
			return;
		m_bListening = true;
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("MenuUp", EActionTrigger.DOWN, OnPadUp);
		input.AddActionListener("MenuDown", EActionTrigger.DOWN, OnPadDown);
		input.AddActionListener("MenuLeft", EActionTrigger.DOWN, OnPadLeft);
		input.AddActionListener("MenuRight", EActionTrigger.DOWN, OnPadRight);
		input.AddActionListener("MenuSelect", EActionTrigger.DOWN, OnPadSelect);
		input.AddActionListener("MenuSelectHold", EActionTrigger.DOWN, OnPadSelectHold);
		input.AddActionListener("MenuRefresh", EActionTrigger.DOWN, OnPadAlt);
		input.AddActionListener("RL_MapLegendSearch", EActionTrigger.DOWN, OnPadSearch);
		input.AddActionListener("RL_MapLegendBack", EActionTrigger.DOWN, OnPadBack);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemovePadListeners()
	{
		if (!m_bListening)
			return;
		m_bListening = false;
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("MenuUp", EActionTrigger.DOWN, OnPadUp);
		input.RemoveActionListener("MenuDown", EActionTrigger.DOWN, OnPadDown);
		input.RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnPadLeft);
		input.RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnPadRight);
		input.RemoveActionListener("MenuSelect", EActionTrigger.DOWN, OnPadSelect);
		input.RemoveActionListener("MenuSelectHold", EActionTrigger.DOWN, OnPadSelectHold);
		input.RemoveActionListener("MenuRefresh", EActionTrigger.DOWN, OnPadAlt);
		input.RemoveActionListener("RL_MapLegendSearch", EActionTrigger.DOWN, OnPadSearch);
		input.RemoveActionListener("RL_MapLegendBack", EActionTrigger.DOWN, OnPadBack);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnInputDeviceIsGamepad(bool isGamepad)
	{
		m_bGamepad = isGamepad;
		if (!isGamepad)
			ReleasePad();
		RefreshHints();
	}

	//------------------------------------------------------------------------------------------------
	//! Input while typing belongs to the edit box
	protected bool PadInputBlocked()
	{
		return !m_bPadFocus || (m_wSearchEdit && m_wSearchEdit.IsInWriteMode());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadUp(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked() || m_aNav.IsEmpty())
			return;
		int index = m_iFocus - 1;
		if (index < 0)
			index = 0;
		SetFocusIndex(index, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadDown(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked() || m_aNav.IsEmpty())
			return;
		int index = m_iFocus + 1;
		if (index >= m_aNav.Count())
			index = m_aNav.Count() - 1;
		SetFocusIndex(index, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadRight(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		RL_MapLegendNavEntry entry = GetFocusedEntry();
		if (!entry)
			return;
		if (entry.m_iKind == KIND_GROUP && !m_aGroups[entry.m_iGroupView].m_bOpen)
			ToggleGroup(entry.m_iGroupView);
		else if (entry.m_iKind == KIND_ROW && !m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow].m_bPlacesOpen)
			TogglePlaces(entry.m_iGroupView, entry.m_iRow);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadLeft(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		RL_MapLegendNavEntry entry = GetFocusedEntry();
		if (!entry)
			return;
		if (entry.m_iKind == KIND_GROUP && m_aGroups[entry.m_iGroupView].m_bOpen)
			ToggleGroup(entry.m_iGroupView);
		else if (entry.m_iKind == KIND_ROW)
		{
			RL_MapLegendGroupView view = m_aGroups[entry.m_iGroupView];
			if (view.m_aRows[entry.m_iRow].m_bPlacesOpen)
			{
				TogglePlaces(entry.m_iGroupView, entry.m_iRow);
				return;
			}
			m_iFocus = FindNav(view.m_wHeader);
			ToggleGroup(entry.m_iGroupView);
		}
		else if (entry.m_iKind == KIND_PLACE)
		{
			RL_MapLegendRowView row = m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow];
			m_iFocus = FindNav(row.m_wButton);
			TogglePlaces(entry.m_iGroupView, entry.m_iRow);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadSelect(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		Activate(GetFocusedEntry(), true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadSelectHold(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		RL_MapLegendNavEntry entry = GetFocusedEntry();
		if (entry && entry.m_iKind == KIND_RESET)
			ResetAll();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadAlt(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		RL_MapLegendNavEntry entry = GetFocusedEntry();
		if (!entry)
			return;
		if (entry.m_iKind == KIND_GROUP)
			ToggleGroupAll(entry.m_iGroupView);
		else if (entry.m_iKind == KIND_ROW)
			OnlyCategory(m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow].m_iCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadSearch(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		BeginSearchTyping();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPadBack(float value = 0, EActionTrigger reason = 0)
	{
		if (PadInputBlocked())
			return;
		if (IsSearching())
			ClearSearch();
		else
			ReleasePad();
	}

	//------------------------------------------------------------------------------------------------
	// Mouse
	//------------------------------------------------------------------------------------------------
	void OnItemClicked(Widget w)
	{
		if (!w)
			return;

		if (w == m_wHideButton)
		{
			SetPanelHidden(true);
			return;
		}
		if (w == m_wCenterButton)
		{
			if (m_MapUi)
				m_MapUi.CenterOnPlayer();
			return;
		}
		if (w == m_wTab)
		{
			SetPanelHidden(false);
			return;
		}

		// A group's checkbox and a row's place arrow are their own buttons
		foreach (int g, RL_MapLegendGroupView view : m_aGroups)
		{
			if (w == view.m_wCheckButton)
			{
				ToggleGroupAll(g);
				return;
			}
			foreach (int r, RL_MapLegendRowView row : view.m_aRows)
			{
				if (w == row.m_wExpand)
				{
					m_iFocus = FindNav(row.m_wButton);
					TogglePlaces(g, r);
					return;
				}
			}
		}

		int index = FindNav(w);
		if (index < 0)
			return;
		m_iFocus = index;
		Activate(m_aNav[index], false);
	}

	//------------------------------------------------------------------------------------------------
	void OnItemHovered(Widget w)
	{
		if (!w)
			return;
		foreach (RL_MapLegendGroupView view : m_aGroups)
		{
			if (w == view.m_wCheckButton)
				w = view.m_wHeader;
			foreach (RL_MapLegendRowView row : view.m_aRows)
			{
				if (w == row.m_wExpand)
					w = row.m_wButton;
			}
		}
		int index = FindNav(w);
		if (index >= 0)
			SetFocusIndex(index, false);
	}

	//------------------------------------------------------------------------------------------------
	// Actions
	//------------------------------------------------------------------------------------------------
	protected void Activate(RL_MapLegendNavEntry entry, bool fromPad)
	{
		if (!entry)
			return;

		switch (entry.m_iKind)
		{
			case KIND_SEARCH:
				BeginSearchTyping();
				break;
			case KIND_GROUP:
				ToggleGroup(entry.m_iGroupView);
				break;
			case KIND_ROW:
				ToggleCategory(m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow].m_iCategory);
				break;
			case KIND_RESULT:
				GoToResult(entry.m_iResult);
				break;
			case KIND_PLACE:
				GoToPlace(entry);
				break;
			case KIND_RESET:
				// A controller holds A (MenuSelectHold) so a stray press can't wipe the filters
				if (!fromPad)
					ResetAll();
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ToggleGroup(int groupView)
	{
		if (groupView < 0 || groupView >= m_aGroups.Count())
			return;
		RL_MapLegendGroupView view = m_aGroups[groupView];
		view.m_bOpen = !view.m_bOpen;
		if (view.m_bOpen)
			BuildRows(view);
		RefreshGroups();
		RebuildNav();
	}

	//------------------------------------------------------------------------------------------------
	//! Opens or closes a category's list of places by name
	protected void TogglePlaces(int groupView, int rowIndex)
	{
		if (groupView < 0 || groupView >= m_aGroups.Count())
			return;
		RL_MapLegendGroupView view = m_aGroups[groupView];
		if (rowIndex < 0 || rowIndex >= view.m_aRows.Count())
			return;

		RL_MapLegendRowView row = view.m_aRows[rowIndex];
		row.m_bPlacesOpen = !row.m_bPlacesOpen;
		if (row.m_bPlacesOpen)
			BuildPlaces(row);
		if (row.m_wPlaces)
			row.m_wPlaces.SetVisible(row.m_bPlacesOpen);
		RefreshGroups();
		RebuildNav();
	}

	//------------------------------------------------------------------------------------------------
	//! Nearest first, built the first time the list opens
	protected void BuildPlaces(RL_MapLegendRowView row)
	{
		if (!row.m_wPlaces || !row.m_aPlaces.IsEmpty() || !m_MapUi)
			return;

		RL_MapLegendCategory category = RL_MapLegendCatalog.Get().GetCategory(row.m_iCategory);
		SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
		array<RL_MapMarker> markers = {};
		m_MapUi.GetLegendPlacesOf(row.m_iCategory, markers);

		foreach (RL_MapMarker marker : markers)
		{
			Widget root = GetGame().GetWorkspace().CreateWidgets(PlaceLayout(), row.m_wPlaces);
			if (!root)
			{
				Print("[RL_MapLegend] Could not create " + PlaceLayout(), LogLevel.ERROR);
				return;
			}
			HookItem(root);

			RL_MapLegendPlaceView place = new RL_MapLegendPlaceView();
			place.m_Marker = marker;
			place.m_wRoot = root;
			place.m_wFocus = root.FindAnyWidget("PlaceFocus");
			row.m_aPlaces.Insert(place);

			ImageWidget icon = ImageWidget.Cast(root.FindAnyWidget("PlaceIcon"));
			if (icon)
				icon.LoadImageFromSet(0, MarkerImageset(), marker.GetMarkerIconName());

			TextWidget name = TextWidget.Cast(root.FindAnyWidget("PlaceName"));
			if (name)
			{
				string text = marker.GetText();
				if (text.IsEmpty() && category)
					text = category.m_sLabel;
				name.SetFlags(WidgetFlags.NO_LOCALIZATION);
				name.SetText(text);
			}

			TextWidget distance = TextWidget.Cast(root.FindAnyWidget("PlaceDist"));
			if (distance && localPlayer)
				distance.SetText(FormatDistance(vector.DistanceXZ(localPlayer.GetOrigin(), marker.GetOwnerOrigin())));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GoToPlace(RL_MapLegendNavEntry entry)
	{
		if (!m_MapUi || !entry || entry.m_iPlace < 0)
			return;
		RL_MapLegendRowView row = m_aGroups[entry.m_iGroupView].m_aRows[entry.m_iRow];
		if (entry.m_iPlace >= row.m_aPlaces.Count())
			return;
		RL_MapMarker marker = row.m_aPlaces[entry.m_iPlace].m_Marker;
		if (!marker)
			return;
		// Shows it even when its category is switched off
		m_MapUi.PeekLegendMarker(marker);
		m_MapUi.FocusOnMarkerLocation(marker.GetOwnerOrigin());
	}

	//------------------------------------------------------------------------------------------------
	protected void ToggleCategory(int categoryIndex)
	{
		RL_MapLegendCategory category = RL_MapLegendCatalog.Get().GetCategory(categoryIndex);
		if (!category)
			return;
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
		settings.SetHidden(category.m_sId, !settings.IsHidden(category.m_sId));
		SaveAndApply();
	}

	//------------------------------------------------------------------------------------------------
	//! Everything in the group off when any of it is on, otherwise all on
	protected void ToggleGroupAll(int groupView)
	{
		if (groupView < 0 || groupView >= m_aGroups.Count())
			return;
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
		RL_MapLegendGroupView view = m_aGroups[groupView];

		bool anyShown;
		foreach (int categoryIndex : view.m_aCategories)
		{
			if (!settings.IsHidden(catalog.GetCategory(categoryIndex).m_sId))
				anyShown = true;
		}
		foreach (int categoryIndex : view.m_aCategories)
		{
			settings.SetHidden(catalog.GetCategory(categoryIndex).m_sId, anyShown);
		}
		SaveAndApply();
	}

	//------------------------------------------------------------------------------------------------
	//! Show only this category; pressing it again when it already is the only one shows everything
	protected void OnlyCategory(int onlyIndex)
	{
		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();

		bool alreadyOnly = !settings.IsHidden(catalog.GetCategory(onlyIndex).m_sId);
		foreach (RL_MapLegendGroupView view : m_aGroups)
		{
			foreach (int categoryIndex : view.m_aCategories)
			{
				if (categoryIndex != onlyIndex && !settings.IsHidden(catalog.GetCategory(categoryIndex).m_sId))
					alreadyOnly = false;
			}
		}

		if (alreadyOnly)
		{
			settings.ShowAll();
		}
		else
		{
			foreach (RL_MapLegendGroupView view : m_aGroups)
			{
				foreach (int categoryIndex : view.m_aCategories)
				{
					settings.SetHidden(catalog.GetCategory(categoryIndex).m_sId, categoryIndex != onlyIndex);
				}
			}
		}
		SaveAndApply();
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetAll()
	{
		RL_MapLegendSettings.Get().ShowAll();
		SaveAndApply();
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveAndApply()
	{
		RL_MapLegendSettings.Get().Save();
		if (m_MapUi)
			m_MapUi.ApplyLegendFilters();
		RefreshGroups();
		RefreshSummary();
		if (IsSearching())
		{
			RunSearch();
			RebuildNav();
		}
		else
		{
			RefreshFocus();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Search
	//------------------------------------------------------------------------------------------------
	protected bool IsSearching()
	{
		return !m_sQuery.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginSearchTyping()
	{
		if (!m_wSearchEdit)
			return;
		m_iFocus = FindNav(m_wSearchButton);
		GetGame().GetWorkspace().SetFocusedWidget(m_wSearchEdit);
		m_wSearchEdit.ActivateWriteMode();
		m_bSearchWriting = true;
		RefreshFocus();
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearSearch()
	{
		if (m_wSearchEdit)
			m_wSearchEdit.SetText("");
		OnSearchTextChanged("");
		if (m_MapUi)
			m_MapUi.PeekLegendMarker(null);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSearchTextChanged(string text)
	{
		// Place names are short; a long paste only slows the search down
		if (text.Length() > MAX_QUERY_LENGTH && m_wSearchEdit)
		{
			text = text.Substring(0, MAX_QUERY_LENGTH);
			m_wSearchEdit.SetText(text);
		}
		m_sLastText = text;
		string query = text;
		query.TrimInPlace();
		query.ToLower();
		if (query == m_sQuery)
			return;

		bool wasSearching = IsSearching();
		m_sQuery = query;
		RunSearch();

		if (m_wGroupList)
			m_wGroupList.SetVisible(!IsSearching());
		if (m_wResultList)
			m_wResultList.SetVisible(IsSearching());
		if (wasSearching && !IsSearching() && m_MapUi)
			m_MapUi.PeekLegendMarker(null);

		RefreshSummary();
		RebuildNav();

		// Like the old search box: the map follows the nearest match while typing
		if (!m_aResults.IsEmpty() && m_aResults[0] && m_MapUi)
			m_MapUi.FocusOnMarkerLocation(m_aResults[0].GetOwnerOrigin());
	}

	//------------------------------------------------------------------------------------------------
	protected void RunSearch()
	{
		foreach (Widget old : m_aResultWidgets)
		{
			if (old)
				old.RemoveFromHierarchy();
		}
		m_aResultWidgets.Clear();
		m_aResultFocus.Clear();
		m_aResults.Clear();

		if (!IsSearching() || !m_MapUi || !m_wResultList)
			return;

		m_MapUi.FindLegendMatches(m_sQuery, MAX_RESULTS, m_aResults);

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
		SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();

		foreach (RL_MapMarker marker : m_aResults)
		{
			Widget root = GetGame().GetWorkspace().CreateWidgets(ResultLayout(), m_wResultList);
			if (!root)
			{
				Print("[RL_MapLegend] Could not create " + ResultLayout(), LogLevel.ERROR);
				break;
			}
			HookItem(root);
			m_aResultWidgets.Insert(root);
			m_aResultFocus.Insert(root.FindAnyWidget("ResultFocus"));

			int categoryIndex = catalog.CategoryOf(marker);
			RL_MapLegendCategory category = catalog.GetCategory(categoryIndex);

			string title = marker.GetText();
			if (title.IsEmpty() && category)
				title = category.m_sLabel;
			string sub = "LIVE";
			if (category)
			{
				sub = category.m_sLabel;
				sub.ToUpper();
				if (settings.IsHidden(category.m_sId))
					sub += "  -  HIDDEN";
			}

			ImageWidget icon = ImageWidget.Cast(root.FindAnyWidget("ResultIcon"));
			if (icon)
				icon.LoadImageFromSet(0, MarkerImageset(), marker.GetMarkerIconName());
			RichTextWidget titleWidget = RichTextWidget.Cast(root.FindAnyWidget("ResultTitle"));
			if (titleWidget)
			{
				titleWidget.SetFlags(WidgetFlags.NO_LOCALIZATION);
				titleWidget.SetText(Highlight(title));
			}
			RichTextWidget subWidget = RichTextWidget.Cast(root.FindAnyWidget("ResultSub"));
			if (subWidget)
				subWidget.SetText(sub);
			TextWidget distance = TextWidget.Cast(root.FindAnyWidget("ResultDist"));
			if (distance && localPlayer)
				distance.SetText(FormatDistance(vector.DistanceXZ(localPlayer.GetOrigin(), marker.GetOwnerOrigin())));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Gold on the part of the title that matches the search
	protected string Highlight(string title)
	{
		string lower = title;
		lower.ToLower();
		int at = lower.IndexOf(m_sQuery);
		if (at < 0)
			return title;
		int length = m_sQuery.Length();
		return title.Substring(0, at) + "<color rgba='244,208,111,255'>" + title.Substring(at, length) + "</color>"
			+ title.Substring(at + length, title.Length() - at - length);
	}

	//------------------------------------------------------------------------------------------------
	protected static string FormatDistance(float meters)
	{
		if (meters < 1000)
			return (Math.Round(meters / 10) * 10).ToString() + " m";
		float km = Math.Round(meters / 100) / 10;
		return km.ToString(-1, 1) + " km";
	}

	//------------------------------------------------------------------------------------------------
	protected void GoToResult(int index)
	{
		if (index < 0 || index >= m_aResults.Count() || !m_MapUi)
			return;
		RL_MapMarker marker = m_aResults[index];
		if (!marker)
			return;
		m_MapUi.PeekLegendMarker(marker);
		m_MapUi.FocusOnMarkerLocation(marker.GetOwnerOrigin());
	}
}
