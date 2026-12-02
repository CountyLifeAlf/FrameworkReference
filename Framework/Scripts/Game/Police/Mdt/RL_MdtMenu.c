// LVSO Mobile Data Terminal (phone app "MDT", police only). One menu with three pages, like the Code of Laws:
// the index (shift status strip + tiles), the Watch Command Board and one incident (opened from a board incident row:
// incident commander, details lines, attending officers), with the live dispatch rail beside all of them.
// Dispatches and Code of Laws open on top of the MDT, which hides until they close.
// Live data: one RpcAsk_MdtRefresh every REFRESH_SECONDS while the MDT has focus. Buttons are greyed out with the
// same rules RL_MdtService enforces on the server.
// Index tiles, in display order. A new MDT app is an entry here, a case in AddApps/OpenApp/AppMeta, and a free
// tile slot in the layout (Tools/UILayouts/gen_mdt.py, TILE_SLOTS).
enum RL_EMdtApp
{
	DISPATCH,
	WARRANTS,
	BOLO,
	STINGRAY,
	LAWS,
	QUICK_REF,
	BOARD,
	RECORDS,
	INTEL
}

class RL_MdtMenu : ChimeraMenuBase
{
	protected static const float REFRESH_SECONDS = 15;
	protected static const float ACTION_COOLDOWN = 0.6;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const float INPUT_GRACE = 0.25;
	protected static const int INCIDENT_ROWS = 10;
	protected static const int NOTE_ROWS = 12;          // RL_MdtService.MAX_NOTES
	protected static const int ATTEND_ROWS = 40;
	protected static const float DISBAND_CONFIRM_SECONDS = 4;
	protected static const int OFFICER_ROWS = 70;
	protected static const int RAIL_ROWS = 6;
	protected static const int ALERT_LEVELS = 4;
	protected static const int TILE_SLOTS = 10;
	protected static const ResourceName STINGRAY_ICON = "{6C8F5C83470141DD}UI/Textures/Phone/StingrayIcon.edds";
	protected static const ResourceName PHONE_ICONS = "{F5A85B3176986520}UI/Imagesets/PhoneIcons/phoneAppIcons.imageset";
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string AMBER = "<color rgba=\"242,153,64,255\">";
	protected static const string RED = "<color rgba=\"255,80,80,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
	protected Widget m_wIndexPage;
	protected Widget m_wBoardPage;
	protected Widget m_wIncidentPage;
	protected TextWidget m_wBreadcrumb;
	protected TextWidget m_wFooterText;

	protected ref array<SCR_ModularButtonComponent> m_aButtons = {};
	protected SCR_ModularButtonComponent m_CloseButton;
	protected ref array<SCR_ModularButtonComponent> m_aTiles = {};
	protected ref array<int> m_aTileApps = {};   // RL_EMdtApp per used tile slot
	protected SCR_ModularButtonComponent m_AlertPrev;
	protected SCR_ModularButtonComponent m_AlertNext;
	protected SCR_ModularButtonComponent m_AlertSet;
	protected SCR_ModularButtonComponent m_LvsoWcButton;
	protected SCR_ModularButtonComponent m_DocWcButton;
	protected SCR_ModularButtonComponent m_DocToggle;
	protected SCR_ModularButtonComponent m_IncAddButton;
	protected SCR_ModularButtonComponent m_RollCallButton;
	protected SCR_ModularButtonComponent m_RailOpenButton;
	protected SCR_ModularButtonComponent m_QrCardButton;
	protected SCR_ModularButtonComponent m_IncCmdButton;
	protected SCR_ModularButtonComponent m_IncCloseButton;
	protected SCR_ModularButtonComponent m_IncAttendButton;
	protected SCR_ModularButtonComponent m_IncNoteButton;
	protected ref array<SCR_ModularButtonComponent> m_aRailRows = {};
	protected ref array<SCR_ModularButtonComponent> m_aAssetMinus = {};
	protected ref array<SCR_ModularButtonComponent> m_aAssetPlus = {};
	protected ref array<SCR_ModularButtonComponent> m_aIncRows = {};

	protected SCR_EditBoxComponent m_IncTitleInput;
	protected SCR_EditBoxComponent m_IncFreqInput;
	protected SCR_EditBoxComponent m_IncNoteInput;
	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_BackButton;
	protected ScrollLayoutWidget m_wOffScroll;
	protected ScrollLayoutWidget m_wNoteScroll;

	protected ref RL_MdtBoard m_Board;
	protected RL_AlertLevelManagerComponent m_AlertManager;
	protected ref array<ref RL_MdtCall> m_aCalls = {};
	protected bool m_bDispatchOk = true;
	protected bool m_bHasDispatch;
	protected ref array<int> m_aIncidentIds = {};

	protected bool m_bOnBoard;			// board page, or the incident page above it
	protected int m_iOpenIncident;		// id of the incident on the incident page, 0 = board / index
	protected Widget m_wIncidentReturn;	// board row that opened the incident page, focused again on Back
	protected float m_fDisbandArmed;	// first DISBAND press arms it; a second press within this time sends it
	protected bool m_bFocused = true;
	protected int m_iPickLevel = -1;
	protected int m_iShownAlert = -1;
	protected float m_fRefreshTimer;
	protected float m_fActionCooldown;
	// Client mirror of RL_MdtService.ActionCooldownMs: cooldown group -> seconds left (buttons grey out with a countdown).
	protected ref map<int, float> m_mLocks = new map<int, float>();
	protected float m_fLockRender;
	protected float m_fAgeTimer;
	protected float m_fInputGrace;		// B right after leaving an incident field only leaves the field
	protected Widget m_wLastFocus;
	protected Widget m_wReturnFocus;	// tile / rail row / card that opened an app, focused again when it closes
	protected bool m_bGamepad;

	//------------------------------------------------------------------------------------------------
	static RL_MdtMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		if (!RL_MdtService.CanUseMdt(RL_Utils.GetLocalCharacter()))
		{
			RL_Utils.Notify("The MDT is for on-duty LVSO officers.", "MDT", 5, RL_NotificationType.ERROR);
			return null;
		}
		return RL_MdtMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_MdtMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wIndexPage = m_wRoot.FindAnyWidget("indexPage");
		m_wBoardPage = m_wRoot.FindAnyWidget("boardPage");
		m_wIncidentPage = m_wRoot.FindAnyWidget("incidentPage");
		m_wBreadcrumb = TextWidget.Cast(m_wRoot.FindAnyWidget("navBreadcrumb"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wOffScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("offScroll"));
		m_wNoteScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("ipNoteScroll"));

		m_CloseButton = HookButton("MdtCloseButton");
		for (int i = 0; i < TILE_SLOTS; i++)
		{
			m_aTiles.Insert(HookButton("Tile" + i));
		}
		m_AlertPrev = HookButton("AlertPrev");
		m_AlertNext = HookButton("AlertNext");
		m_AlertSet = HookButton("AlertSet");
		m_LvsoWcButton = HookButton("LvsoWcButton");
		m_DocWcButton = HookButton("DocWcButton");
		m_DocToggle = HookButton("DocToggleButton");
		m_IncAddButton = HookButton("IncAddButton");
		m_RollCallButton = HookButton("RollCallButton");
		m_RailOpenButton = HookButton("RailOpenButton");
		m_QrCardButton = HookButton("QrCardButton");
		m_IncCmdButton = HookButton("IncCmdButton");
		m_IncCloseButton = HookButton("IncCloseButton");
		m_IncAttendButton = HookButton("IncAttendButton");
		m_IncNoteButton = HookButton("IncNoteButton");
		for (int i = 0; i < RL_MdtService.ASSET_COUNT; i++)
		{
			m_aAssetMinus.Insert(HookButton("AssetMinus" + i));
			m_aAssetPlus.Insert(HookButton("AssetPlus" + i));
		}
		for (int i = 0; i < INCIDENT_ROWS; i++)
		{
			m_aIncRows.Insert(HookButton("IncRow" + i));
		}
		for (int i = 0; i < RAIL_ROWS; i++)
		{
			m_aRailRows.Insert(HookButton("RailRow" + i));
		}

		m_IncTitleInput = SCR_EditBoxComponent.GetEditBoxComponent("IncTitleEditBox", m_wRoot);
		m_IncFreqInput = SCR_EditBoxComponent.GetEditBoxComponent("IncFreqEditBox", m_wRoot);
		m_IncNoteInput = SCR_EditBoxComponent.GetEditBoxComponent("IncNoteEditBox", m_wRoot);
		if (m_IncTitleInput)
			m_IncTitleInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		if (m_IncFreqInput)
			m_IncFreqInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		if (m_IncNoteInput)
			m_IncNoteInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		m_SelectHint = SCR_InputButtonComponent.GetInputButtonComponent("MdtSelectHint", m_wRoot);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("MdtBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		SetHeader();
		SetupTiles();

		// Count on the Intelligence tile
		SCR_ChimeraCharacter intelMe = RL_Utils.GetLocalCharacter();
		if (RL_IntelRules.CanUseIntel(intelMe))
			intelMe.RequestIntelSync();

		ShowIndex();
		Render();
		Reload();
	}

	override void OnMenuClose()
	{
		foreach (SCR_ModularButtonComponent button : m_aButtons)
		{
			if (button)
				button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_IncTitleInput)
			m_IncTitleInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		if (m_IncFreqInput)
			m_IncFreqInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		if (m_IncNoteInput)
			m_IncNoteInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
	}

	// Dispatches / Code of Laws / the map open on top: hide until they close, then catch up.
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
		// Back on the tile (or rail row / card) the app was opened from, not the first tile.
		if (IsUsingGamepad() && m_wReturnFocus && m_wReturnFocus.IsVisibleInHierarchy() && m_wReturnFocus.IsEnabled())
			GetGame().GetWorkspace().SetFocusedWidget(m_wReturnFocus);
		m_wReturnFocus = null;
		Reload();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (!m_bFocused)
			return;

		if (m_fActionCooldown > 0)
			m_fActionCooldown -= tDelta;
		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;
		if (m_fDisbandArmed > 0)
		{
			m_fDisbandArmed -= tDelta;
			if (m_fDisbandArmed <= 0)
				RenderIncidentPage();
		}
		UpdateLocks(tDelta);

		m_fRefreshTimer += tDelta;
		if (m_fRefreshTimer >= REFRESH_SECONDS)
			Reload();

		// Ages ("4m ago") tick between refreshes; the alert level is replicated and can change at any time.
		m_fAgeTimer += tDelta;
		if (m_fAgeTimer >= 20)
			Render();
		else
			RenderAlert(false);

		bool gamepad = IsUsingGamepad();
		if (gamepad != m_bGamepad)
		{
			m_bGamepad = gamepad;
			UpdateFooter();
		}
		UpdateFocus();
		FollowIncidentFocus();
		UpdateScroll(tDelta);
	}

	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button)
			return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp)
		{
			comp.m_OnClicked.Insert(OnButtonClicked);
			m_aButtons.Insert(comp);
		}
		return comp;
	}

	protected void SetHeader()
	{
		ImageWidget seal = ImageWidget.Cast(m_wRoot.FindAnyWidget("seal"));
		ResourceName badge = RL_CityFeedVisuals.GetDepartmentTexture(RL_EDepartmentBadge.LVSO);
		if (seal && !badge.IsEmpty())
			seal.LoadImageTexture(0, badge);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			SetText("officerChipValue", RL_MdtService.RankAndName(RL_MdtService.OfficerRank(character), RL_MdtService.OfficerType(character), character.GetCharacterName()));
	}

	//------------------------------------------------------------------------------------------------
	// Data
	//------------------------------------------------------------------------------------------------
	protected void Reload()
	{
		m_fRefreshTimer = 0;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.RequestMdtRefresh(this);
	}

	void ApplySnapshot(string boardJson, bool hasDispatch, bool dispatchOk, string dispatch)
	{
		RL_MdtIncident before = OpenIncident();
		bool wasAttending = before && before.FindAttendee(MyId()) >= 0;

		RL_MdtBoard board = new RL_MdtBoard();
		JsonLoadContext boardContext = new JsonLoadContext();
		if (boardContext.LoadFromString(boardJson) && boardContext.ReadValue("board", board))
			m_Board = board;

		if (hasDispatch)
		{
			m_bHasDispatch = true;
			m_bDispatchOk = dispatchOk;
			m_aCalls.Clear();
			array<ref RL_MdtCall> calls = {};
			if (dispatchOk)
			{
				JsonLoadContext dispatchContext = new JsonLoadContext();
				if (dispatchContext.LoadFromString(dispatch))
					dispatchContext.ReadValue("calls", calls);
			}
			foreach (RL_MdtCall call : calls)
			{
				if (call)
					m_aCalls.Insert(call);
			}
			SortCalls();
		}

		// The open incident was disbanded: back to the board (attendees already got the server's notice).
		if (m_iOpenIncident > 0 && !OpenIncident())
		{
			if (!wasAttending)
				RL_Utils.Notify("Incident #" + m_iOpenIncident + " has been disbanded.", "MDT", 5, RL_NotificationType.WARNING);
			BackToBoard();
			return;
		}

		Render();
	}

	// New calls first, then calls someone is responding to; newest first within each (same as Dispatches).
	protected void SortCalls()
	{
		int count = m_aCalls.Count();
		for (int i = 0; i < count - 1; i++)
		{
			for (int j = 0; j < count - i - 1; j++)
			{
				RL_MdtCall a = m_aCalls[j];
				RL_MdtCall b = m_aCalls[j + 1];
				bool swap = (a.IsResponding() && b.IsActive()) || (a.IsResponding() == b.IsResponding() && a.GetId() < b.GetId());
				if (swap)
				{
					m_aCalls[j] = b;
					m_aCalls[j + 1] = a;
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Pages
	//------------------------------------------------------------------------------------------------
	protected void ShowIndex()
	{
		m_bOnBoard = false;
		m_iOpenIncident = 0;
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(true);
		if (m_wBoardPage)
			m_wBoardPage.SetVisible(false);
		if (m_wIncidentPage)
			m_wIncidentPage.SetVisible(false);
		if (m_wBreadcrumb)
			m_wBreadcrumb.SetText("MDT  /  Home");
		SetText("headerTitle", "MOBILE DATA TERMINAL");
		SetVisible("QrCardButtonSizer", false);
		RenderRail();
		if (m_SelectHint)
			m_SelectHint.GetRootWidget().SetVisible(true);
		if (m_BackButton)
			m_BackButton.SetLabel("Close");
		Focus(FirstTile());
		UpdateFooter();
	}

	protected void ShowBoard(bool resetScroll = true)
	{
		m_bOnBoard = true;
		m_iOpenIncident = 0;
		m_fDisbandArmed = 0;
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(false);
		if (m_wBoardPage)
			m_wBoardPage.SetVisible(true);
		if (m_wIncidentPage)
			m_wIncidentPage.SetVisible(false);
		if (m_wBreadcrumb)
			m_wBreadcrumb.SetText("MDT  /  Watch Command Board");
		SetText("headerTitle", "WATCH COMMAND BOARD");
		SetVisible("QrCardButtonSizer", true);
		SetText("qrCardDetail", "Updated " + RL_QuickReference.FormatDate(RL_QuickReference.GetUpdated()));
		if (m_SelectHint)
			m_SelectHint.GetRootWidget().SetVisible(false);
		if (m_BackButton)
			m_BackButton.SetLabel("Back");
		m_iPickLevel = -1;
		m_wReturnFocus = null;	// the Watch Command tile opens a page, not a menu
		if (m_wOffScroll && resetScroll)
			m_wOffScroll.SetSliderPos(0, 0);
		Render();
		FocusBoard();
		UpdateFooter();
	}

	// Full page for one incident, over the board (the rail and Quick Reference card stay as on the board).
	protected void ShowIncident(int id, Widget fromRow)
	{
		m_iOpenIncident = id;
		m_wIncidentReturn = fromRow;
		m_fDisbandArmed = 0;
		if (m_wBoardPage)
			m_wBoardPage.SetVisible(false);
		if (m_wIncidentPage)
			m_wIncidentPage.SetVisible(true);
		if (m_wBreadcrumb)
			m_wBreadcrumb.SetText("MDT  /  Watch Command Board  /  Incident #" + id);
		SetText("headerTitle", "INCIDENT #" + id);
		if (m_IncNoteInput)
			m_IncNoteInput.SetValue("");
		if (m_wNoteScroll)
			m_wNoteScroll.SetSliderPos(0, 0);
		Render();
		FocusIncident();
		UpdateFooter();
	}

	// Incident page -> board, focus back on the row that opened it.
	protected void BackToBoard()
	{
		Widget row = m_wIncidentReturn;
		m_wIncidentReturn = null;
		ShowBoard(false);
		if (IsUsingGamepad() && row && row.IsVisibleInHierarchy() && row.IsEnabled())
			GetGame().GetWorkspace().SetFocusedWidget(row);
	}

	//------------------------------------------------------------------------------------------------
	// Render
	//------------------------------------------------------------------------------------------------
	protected void Render()
	{
		m_fAgeTimer = 0;
		RenderAlert(true);
		RenderStrip();
		RenderTiles();
		RenderWatch("lvso", BoardWatch(true), true);
		RenderWatch("doc", BoardWatch(false), false);
		RenderRollCall();
		RenderCorrections();
		RenderAssets();
		RenderIncidents();
		RenderIncidentPage();
		RenderOfficers();
		RenderRail();
		RenderBolos();
		UpdateFooter();
	}

	protected RL_MdtWatch BoardWatch(bool lvso)
	{
		if (!m_Board)
			return null;
		if (lvso)
			return m_Board.m_Lvso;
		return m_Board.m_Doc;
	}

	protected void RenderAlert(bool force)
	{
		if (!m_AlertManager)
			m_AlertManager = RL_AlertLevelManagerComponent.GetInstance();
		RL_AlertLevelManagerComponent manager = m_AlertManager;
		int level = 0;
		if (manager)
			level = manager.GetAlertLevel();
		if (!force && level == m_iShownAlert)
			return;
		m_iShownAlert = level;

		string name = RL_AlertLevelManagerComponent.GetAlertLevelName(level);
		Color color = Color.FromInt(RL_AlertLevelManagerComponent.GetAlertLevelColor(level));
		SetText("alertChipValue", name, color);
		SetText("alertLevelText", name, color);
		SetColor("alertChipBorder", color);
		SetColor("alertBarBorder", color);

		string who = "";
		if (manager)
			who = "Set by " + Esc(manager.GetChangedBy()) + "  -  " + manager.GetTimeAgo() + ". Shown to every officer and on the HUD.";
		SetText("alertWhoText", who);

		bool canSet = RL_MdtService.CanSetAlertLevel(RL_Utils.GetLocalCharacter());
		Widget picker = m_wRoot.FindAnyWidget("alertPicker");
		if (picker)
			picker.SetVisible(canSet);
		if (m_iPickLevel < 0)
			m_iPickLevel = level;
		SetText("alertPickText", RL_AlertLevelManagerComponent.GetAlertLevelName(m_iPickLevel),
			Color.FromInt(RL_AlertLevelManagerComponent.GetAlertLevelColor(m_iPickLevel)));
	}

	protected void RenderStrip()
	{
		SetText("stripLvsoValue", WatchText(BoardWatch(true)));
		SetText("stripDocValue", WatchText(BoardWatch(false)));
		SetText("stripInterceptorsValue", AssetText(0));
		SetText("stripBearcatsValue", AssetText(1));
		SetText("stripAirValue", AssetText(2));
		SetText("stripIncidentsValue", CountText(IncidentCount()));
		SetText("stripOnDutyValue", CountText(OfficerCount()));
	}

	//------------------------------------------------------------------------------------------------
	// Index tiles
	//------------------------------------------------------------------------------------------------
	// Apps this officer can open, in display order (Warrants follows the same rule as its menu and RPCs).
	protected void AddApps(array<int> apps)
	{
		apps.Insert(RL_EMdtApp.DISPATCH);
		apps.Insert(RL_EMdtApp.RECORDS);
		if (RL_ChargeRules.CanCharge(RL_Utils.GetLocalCharacter()))
			apps.Insert(RL_EMdtApp.WARRANTS);
		apps.Insert(RL_EMdtApp.BOLO);
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		if (me && me.CanPingWarrantPhone())
			apps.Insert(RL_EMdtApp.STINGRAY);
		apps.Insert(RL_EMdtApp.LAWS);
		apps.Insert(RL_EMdtApp.QUICK_REF);
		apps.Insert(RL_EMdtApp.BOARD);
		// Plea deal intelligence: CID, Marshals and Command (RL_IntelRules)
		if (RL_IntelRules.CanUseIntel(me))
			apps.Insert(RL_EMdtApp.INTEL);
	}

	protected void SetupTiles()
	{
		m_aTileApps.Clear();
		array<int> apps = {};
		AddApps(apps);
		for (int i = 0; i < TILE_SLOTS; i++)
		{
			bool used = i < apps.Count();
			SetVisible("Tile" + i + "Sizer", used);
			if (!used)
				continue;
			m_aTileApps.Insert(apps[i]);
			switch (apps[i])
			{
				case RL_EMdtApp.DISPATCH:
					SetTile(i, "DISPATCHES", PHONE_ICONS, "DISPATCH");
					break;
				case RL_EMdtApp.WARRANTS:
					SetTile(i, "WARRANTS", RL_MdtService.INSIGNIA, "LVSO");
					break;
				case RL_EMdtApp.RECORDS:
					SetTile(i, "RECORDS", PHONE_ICONS, "TRACKER");
					break;
				case RL_EMdtApp.BOLO:
					SetTile(i, "BOLOS", PHONE_ICONS, "BOLOAPP");
					break;
				case RL_EMdtApp.STINGRAY:
					SetTile(i, "STINGRAY", "", "", STINGRAY_ICON);
					break;
				case RL_EMdtApp.LAWS:
					SetTile(i, "CODE OF LAWS", PHONE_ICONS, "LAWS");
					break;
				case RL_EMdtApp.QUICK_REF:
					SetTile(i, "QUICK REFERENCE", RL_MdtService.INSIGNIA, "LVSO_FTO");
					break;
				case RL_EMdtApp.BOARD:
					SetTile(i, "WATCH COMMAND", RL_MdtService.INSIGNIA, "LVSO_DPS");
					break;
				case RL_EMdtApp.INTEL:
					SetTile(i, "INTELLIGENCE", RL_MdtService.INSIGNIA, RL_MdtService.DivisionLogo(EPoliceDept.CID));
					break;
			}
		}
	}

	protected void SetTile(int slot, string title, ResourceName imageset, string image, ResourceName texture = "")
	{
		SetText("tileTitle" + slot, title);
		if (texture.IsEmpty())
		{
			SetIcon("tileIcon" + slot, imageset, image);
			return;
		}
		ImageWidget icon = ImageWidget.Cast(m_wRoot.FindAnyWidget("tileIcon" + slot));
		if (icon)
		{
			icon.LoadImageTexture(0, texture);
			icon.SetVisible(true);
		}
	}

	protected SCR_ModularButtonComponent FirstTile()
	{
		if (m_aTiles.IsEmpty())
			return null;
		return m_aTiles[0];
	}

	protected void OpenApp(RL_EMdtApp app)
	{
		switch (app)
		{
			case RL_EMdtApp.DISPATCH:
				RL_DispatchMenu.Open();
				break;
			case RL_EMdtApp.WARRANTS:
				RL_WarrantsMenu.Open();
				break;
			case RL_EMdtApp.RECORDS:
				RL_MdtRecordsMenu.Open();
				break;
			case RL_EMdtApp.BOLO:
				RL_BoloMenu.Open();
				break;
			case RL_EMdtApp.STINGRAY:
				RL_StingrayMenu.Open();
				break;
			case RL_EMdtApp.LAWS:
				RL_CodeOfLawsMenu.OpenReader();
				break;
			case RL_EMdtApp.QUICK_REF:
				RL_QuickReferenceMenu.Open();
				break;
			case RL_EMdtApp.BOARD:
				ShowBoard();
				break;
			case RL_EMdtApp.INTEL:
				RL_MdtIntelMenu.Open();
				break;
		}
	}

	protected void RenderTiles()
	{
		foreach (int slot, int app : m_aTileApps)
		{
			SetText("tileMeta" + slot, AppMeta(app));
		}
	}

	// One short line of live info under the tile title.
	protected string AppMeta(RL_EMdtApp app)
	{
		switch (app)
		{
			case RL_EMdtApp.DISPATCH:
			{
				if (!m_bHasDispatch)
					return MUTED + "Loading..." + END;
				return string.Format("%1%2%3 ACTIVE", GOLD, m_aCalls.Count(), END);
			}
			case RL_EMdtApp.WARRANTS:
				return MUTED + "Search and issue" + END;
			case RL_EMdtApp.RECORDS:
				return MUTED + "Person lookup" + END;
			case RL_EMdtApp.BOLO:
			{
				if (!m_Board || m_Board.m_iBolos < 0)
					return MUTED + "Be on the lookout" + END;
				return string.Format("%1%2%3 ACTIVE", GOLD, m_Board.m_iBolos, END);
			}
			case RL_EMdtApp.STINGRAY:
				return MUTED + "Cellphone tracking" + END;
			case RL_EMdtApp.LAWS:
				return MUTED + "Statutes and charges" + END;
			case RL_EMdtApp.QUICK_REF:
				return MUTED + "Updated " + RL_QuickReference.FormatShortDate(RL_QuickReference.GetUpdated()) + END;
			case RL_EMdtApp.BOARD:
			{
				if (!m_Board)
					return MUTED + "Loading..." + END;
				return string.Format("%1%2%3 INCIDENTS", GOLD, IncidentCount(), END);
			}
			case RL_EMdtApp.INTEL:
			{
				int known = RL_IntelRegistry.GetClientEntries().Count();
				if (known == 0)
					return MUTED + "Plea deal locations" + END;
				return string.Format("%1%2%3 REVEALED", GOLD, known, END);
			}
		}
		return "";
	}

	protected void RenderWatch(string prefix, RL_MdtWatch watch, bool lvso)
	{
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		bool held = watch && watch.IsHeld();
		bool mine = held && me && watch.m_sCharacterId == me.GetCharacterId();
		bool eligible = RL_MdtService.CanHoldDocWatch(me);
		string label = "Corrections";
		string rule = "Requires DOC (6), USMS (5) or County Command (9).";
		if (lvso)
		{
			eligible = RL_MdtService.CanHoldLvsoWatch(me);
			label = "LVSO";
			rule = "Requires Corporal or above.";
		}

		if (held)
		{
			SetText(prefix + "WcName", RL_MdtService.RankAndName(watch.m_iRank, watch.m_iType, watch.m_sName), Color.FromSRGBA(255, 255, 255, 255));
			SetText(prefix + "WcSince", "Assumed " + RL_MdtService.Ago(watch.m_iSince));
			SetIcon(prefix + "WcRank", RL_MdtService.INSIGNIA, RL_MdtService.RankIcon(watch.m_iRank, watch.m_iType));
		}
		else
		{
			SetText(prefix + "WcName", "Vacant", Color.FromSRGBA(150, 165, 185, 255));
			SetText(prefix + "WcSince", string.Format("No %1 watch commander on shift", label));
			SetIcon(prefix + "WcRank", "", "");
		}

		string button = "ASSUME WATCH COMMAND";
		string note = rule;
		if (mine)
		{
			button = "RELINQUISH";
			note = "You hold this watch. Another eligible officer can take it over.";
		}
		else if (held && eligible)
		{
			button = "TAKE OVER WATCH COMMAND";
			note = "Taking over replaces the current watch commander.";
		}
		else if (eligible)
		{
			note = "You are eligible for this watch.";
		}
		RL_EMdtAction watchAction = RL_EMdtAction.ASSUME_DOC;
		if (lvso)
			watchAction = RL_EMdtAction.ASSUME_LVSO;
		SetText(prefix + "WcButtonText", button + LockSuffix(watchAction));
		SetText(prefix + "WcNote", note);

		SCR_ModularButtonComponent comp = m_DocWcButton;
		if (lvso)
			comp = m_LvsoWcButton;
		SetButtonEnabled(comp, (mine || eligible) && LockLeft(watchAction) <= 0);
	}

	// LVSO card: LOG ROLL CALL (LVSO watch commander, or Corporal and above) and the last one logged on this server.
	protected void RenderRollCall()
	{
		string line = "";
		if (m_Board)
		{
			RL_MdtRollCall roll = m_Board.m_RollCall;
			if (!roll || roll.m_iAt <= 0)
				line = "Last roll call: none logged since restart";
			else
				line = "Last roll call: " + RL_MdtService.ClockUtc(roll.m_iAt) + " UTC (" + RL_MdtService.Ago(roll.m_iAt) + ")  -  "
					+ RL_MdtService.ShortRankAndName(roll.m_iRank, roll.m_iType, roll.m_sName);
		}
		SetText("lvsoRollCallText", line);
		SetText("rollCallButtonText", "LOG ROLL CALL" + LockSuffix(RL_EMdtAction.ROLL_CALL));
		SetButtonEnabled(m_RollCallButton, RL_MdtService.CanLogRollCall(RL_Utils.GetLocalCharacter(), m_Board) && LockLeft(RL_EMdtAction.ROLL_CALL) <= 0);
	}

	protected void RenderAssets()
	{
		bool canEdit = CanEdit();
		for (int i = 0; i < RL_MdtService.ASSET_COUNT; i++)
		{
			SetText("assetValue" + i, AssetText(i));
			SetButtonEnabled(m_aAssetMinus[i], canEdit);
			SetButtonEnabled(m_aAssetPlus[i], canEdit);
		}
		if (canEdit)
			SetText("assetsTag", "EDIT");
		else
			SetText("assetsTag", "READ ONLY");
	}

	// Board list: title, age and incident commander; frequency and attending count side by side. A row opens the incident.
	protected void RenderIncidents()
	{
		bool canEdit = CanEdit();
		string myId = MyId();
		m_aIncidentIds.Clear();
		int count = 0;
		if (m_Board)
			count = Math.Min(m_Board.m_aIncidents.Count(), INCIDENT_ROWS);

		for (int i = 0; i < INCIDENT_ROWS; i++)
		{
			bool used = i < count;
			SetVisible("IncRow" + i + "Sizer", used);
			if (!used)
				continue;

			// Newest at the top.
			RL_MdtIncident incident = m_Board.m_aIncidents[m_Board.m_aIncidents.Count() - 1 - i];
			m_aIncidentIds.Insert(incident.m_iId);
			SetText("incTitle" + i, "#" + incident.m_iId + "  " + incident.m_sTitle);
			SetText("incFreq" + i, FrequencyText(incident));

			string meta = RL_MdtService.Ago(incident.m_iCreatedAt) + "  -  ";
			if (incident.m_Commander.IsHeld())
				meta += "IC: " + RL_MdtService.ShortRankAndName(incident.m_Commander.m_iRank, incident.m_Commander.m_iType, incident.m_Commander.m_sName);
			else
				meta += "No incident commander";
			bool attending = incident.FindAttendee(myId) >= 0;
			if (attending)
				meta += "  -  You are attending";
			SetText("incMeta" + i, meta);

			int attendees = incident.m_aAttendees.Count();
			Color countColor = Color.FromSRGBA(150, 165, 185, 255);
			if (attendees > 0)
				countColor = Color.FromSRGBA(242, 194, 48, 255);
			SetText("incCount" + i, attendees.ToString(), countColor);
		}

		Widget empty = m_wRoot.FindAnyWidget("incEmpty");
		if (empty)
			empty.SetVisible(count == 0);
		Widget form = m_wRoot.FindAnyWidget("incForm");
		if (form)
			form.SetVisible(canEdit);
		SetButtonEnabled(m_IncAddButton, LockLeft(RL_EMdtAction.INCIDENT_ADD) <= 0);
		SetText("incAddText", "ADD" + LockSuffix(RL_EMdtAction.INCIDENT_ADD));
		SetText("incidentCount", string.Format("%1 OPEN", IncidentCount()));
	}

	// Incident page: summary, incident commander (assume / take over / relinquish, disband), details lines (the
	// incident commander adds them), attending officers (attend / leave). Same rules as RL_MdtService.
	protected void RenderIncidentPage()
	{
		RL_MdtIncident incident = OpenIncident();
		if (!incident)
			return;
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		string myId = MyId();

		SetText("ipTag", "#" + incident.m_iId);
		SetText("ipTitle", incident.m_sTitle);
		SetText("ipFreq", FrequencyText(incident));
		string meta = "Opened " + RL_MdtService.ClockUtc(incident.m_iCreatedAt) + " UTC (" + RL_MdtService.Ago(incident.m_iCreatedAt) + ")";
		if (!incident.m_sBy.IsEmpty())
			meta += " by " + incident.m_sBy;
		SetText("ipMeta", meta);

		// Incident commander
		RL_MdtWatch commander = incident.m_Commander;
		bool held = commander.IsHeld();
		bool mine = incident.IsCommander(myId);
		if (held)
		{
			SetText("ipCmdName", RL_MdtService.RankAndName(commander.m_iRank, commander.m_iType, commander.m_sName), Color.FromSRGBA(255, 255, 255, 255));
			SetText("ipCmdSince", "Assumed " + RL_MdtService.Ago(commander.m_iSince));
			SetIcon("ipCmdRank", RL_MdtService.INSIGNIA, RL_MdtService.RankIcon(commander.m_iRank, commander.m_iType));
		}
		else
		{
			SetText("ipCmdName", "Vacant", Color.FromSRGBA(150, 165, 185, 255));
			SetText("ipCmdSince", "No incident commander");
			SetIcon("ipCmdRank", "", "");
		}

		bool canTake = RL_MdtService.CanTakeIncident(me, m_Board, incident);
		RL_MdtIncident commanded = RL_MdtService.CommandedIncident(m_Board, myId);
		bool commandsOther = commanded && commanded != incident;
		string button = "ASSUME COMMAND";
		string note;
		if (mine)
		{
			button = "RELINQUISH COMMAND";
			note = "You command this incident: add details below and disband it when it is over.";
		}
		else if (commandsOther)
		{
			note = "You command incident #" + commanded.m_iId + ". Relinquish it first.";
		}
		else if (held && canTake)
		{
			button = "TAKE OVER COMMAND";
			note = "As watch commander you can take over this incident.";
		}
		else if (held)
		{
			note = "Only the LVSO watch commander can take over a held incident.";
		}
		else if (canTake)
		{
			note = "Assume command to add details and disband the incident.";
		}
		else
		{
			note = "Incident command needs Deputy or above.";
		}
		SetText("ipCmdButtonText", button + LockSuffix(RL_EMdtAction.INCIDENT_COMMAND));
		SetText("ipCmdNote", note);
		SetButtonEnabled(m_IncCmdButton, (mine || (canTake && !commandsOther)) && LockLeft(RL_EMdtAction.INCIDENT_COMMAND) <= 0);

		bool canDisband = RL_MdtService.CanCloseIncident(me, m_Board, incident);
		if (!canDisband)
			m_fDisbandArmed = 0;
		string disband = "DISBAND INCIDENT";
		if (m_fDisbandArmed > 0)
			disband = "CONFIRM DISBAND";
		SetText("ipCloseText", disband + LockSuffix(RL_EMdtAction.INCIDENT_CLOSE));
		SetButtonEnabled(m_IncCloseButton, canDisband && LockLeft(RL_EMdtAction.INCIDENT_CLOSE) <= 0);

		RenderIncidentNotes(incident, mine);
		RenderIncidentAttendees(incident, myId, commandsOther, commanded);
	}

	// Newest line at the top, like the board list.
	protected void RenderIncidentNotes(RL_MdtIncident incident, bool mine)
	{
		int total = incident.m_aNotes.Count();
		int count = Math.Min(total, NOTE_ROWS);
		for (int i = 0; i < NOTE_ROWS; i++)
		{
			bool used = i < count;
			SetVisible("ipNote" + i, used);
			if (!used)
				continue;
			RL_MdtNote note = incident.m_aNotes[total - 1 - i];
			SetText("ipNoteTime" + i, RL_MdtService.ClockUtc(note.m_iAt));
			SetText("ipNoteText" + i, note.m_sText);
			SetText("ipNoteBy" + i, note.m_sBy + "  -  " + RL_MdtService.Ago(note.m_iAt));
		}

		TextWidget empty = TextWidget.Cast(m_wRoot.FindAnyWidget("ipNotesEmpty"));
		if (empty)
		{
			if (mine)
				empty.SetText("No details yet. Add the first line below.");
			else
				empty.SetText("No details yet. The incident commander adds them here.");
			empty.SetVisible(count == 0);
		}
		SetVisible("ipNoteForm", mine);
		bool full = total >= RL_MdtService.MAX_NOTES;
		SetButtonEnabled(m_IncNoteButton, !full && LockLeft(RL_EMdtAction.INCIDENT_NOTE) <= 0);
		SetText("ipNoteAddText", "ADD" + LockSuffix(RL_EMdtAction.INCIDENT_NOTE));
		SetText("ipNotesCount", string.Format("%1 / %2", total, RL_MdtService.MAX_NOTES));
	}

	// Incident commander first, then in the order they joined.
	protected void RenderIncidentAttendees(RL_MdtIncident incident, string myId, bool commandsOther, RL_MdtIncident commanded)
	{
		array<RL_MdtAttendee> ordered = {};
		foreach (RL_MdtAttendee attendee : incident.m_aAttendees)
		{
			if (incident.IsCommander(attendee.m_sCharacterId))
				ordered.InsertAt(attendee, 0);
			else
				ordered.Insert(attendee);
		}

		int count = Math.Min(ordered.Count(), ATTEND_ROWS);
		for (int i = 0; i < ATTEND_ROWS; i++)
		{
			bool used = i < count;
			SetVisible("ipAtt" + i, used);
			if (!used)
				continue;
			RL_MdtAttendee officer = ordered[i];
			if (officer.m_sCallsign.IsEmpty())
				SetText("ipAttCallsign" + i, "--", Color.FromSRGBA(77, 93, 114, 255));
			else
				SetText("ipAttCallsign" + i, officer.m_sCallsign, Color.FromSRGBA(242, 153, 64, 255));
			string name = RL_MdtService.RankAndName(officer.m_iRank, officer.m_iType, officer.m_sName);
			if (officer.m_sCharacterId == myId)
				name += " (You)";
			SetText("ipAttName" + i, name);
			if (incident.IsCommander(officer.m_sCharacterId))
				SetText("ipAttTag" + i, "IC");
			else
				SetText("ipAttTag" + i, "");
			SetIcon("ipAttRank" + i, RL_MdtService.INSIGNIA, RL_MdtService.RankIcon(officer.m_iRank, officer.m_iType));
		}
		SetVisible("ipAttEmpty", count == 0);
		string countText = string.Format("%1 ATTENDING", ordered.Count());
		if (ordered.Count() > count)
			countText += string.Format("  (%1 SHOWN)", count);
		SetText("ipAttendCount", countText);

		bool attending = incident.FindAttendee(myId) >= 0;
		string label = "ATTEND INCIDENT";
		string note = "Attending moves you off any other incident.";
		if (attending)
		{
			label = "LEAVE INCIDENT";
			note = "";
			if (incident.IsCommander(myId))
				note = "Leaving also gives up incident command.";
		}
		else if (commandsOther)
		{
			note = "You command incident #" + commanded.m_iId + ". Relinquish it before attending another.";
		}
		SetText("ipAttendText", label + LockSuffix(RL_EMdtAction.INCIDENT_ATTEND));
		SetText("ipAttendNote", note);
		SetVisible("ipAttendNote", !note.IsEmpty());
		SetButtonEnabled(m_IncAttendButton, (attending || !commandsOther) && LockLeft(RL_EMdtAction.INCIDENT_ATTEND) <= 0);
	}

	// One list: a heading row (division logo, name, count) before each division's officers
	// ("[callsign]  [Rank] [Name]  [insignia]").
	protected void RenderOfficers()
	{
		int row = 0;
		int total = OfficerCount();
		if (m_Board)
		{
			int lastDept = -1;
			foreach (int index, RL_MdtOfficer officer : m_Board.m_aOfficers)
			{
				if (officer.m_iDept != lastDept)
				{
					if (row >= OFFICER_ROWS - 1)
						break;
					lastDept = officer.m_iDept;
					SetOfficerHeading(row, officer.m_iDept, DivisionCount(index));
					row++;
				}
				if (row >= OFFICER_ROWS)
					break;
				SetOfficerRow(row, officer);
				row++;
			}
		}

		for (int i = row; i < OFFICER_ROWS; i++)
		{
			Widget hidden = m_wRoot.FindAnyWidget("OffRow" + i);
			if (hidden)
				hidden.SetVisible(false);
		}

		TextWidget empty = TextWidget.Cast(m_wRoot.FindAnyWidget("offEmpty"));
		if (empty)
		{
			if (m_Board)
				empty.SetText("No officers on duty.");
			empty.SetVisible(row == 0);
		}
		string countText = string.Format("%1 ON DUTY", total);
		int training = TrainingCount();
		if (training > 0)
			countText += string.Format("  (TRAINING: %1)", training);
		SetText("officerCount", countText);
	}

	protected int DivisionCount(int firstIndex)
	{
		int dept = m_Board.m_aOfficers[firstIndex].m_iDept;
		int count = 0;
		for (int i = firstIndex; i < m_Board.m_aOfficers.Count() && m_Board.m_aOfficers[i].m_iDept == dept; i++)
		{
			count++;
		}
		return count;
	}

	protected void SetOfficerHeading(int row, int dept, int count)
	{
		ShowRow(row);
		SetIcon("offLogo" + row, RL_MdtService.INSIGNIA, RL_MdtService.DivisionLogo(dept));
		SetVisible("offLogo" + row + "Sizer", true);
		SetVisible("offCallsign" + row + "Sizer", false);
		SetText("offName" + row, RL_MdtService.DivisionName(dept), Color.FromSRGBA(242, 194, 48, 255));
		SetText("offCount" + row, count.ToString());
		SetVisible("offRank" + row + "Sizer", false);
	}

	protected void SetOfficerRow(int row, RL_MdtOfficer officer)
	{
		ShowRow(row);
		SetVisible("offLogo" + row + "Sizer", false);
		SetVisible("offCallsign" + row + "Sizer", true);
		string callsign = officer.m_sCallsign;
		if (callsign.IsEmpty())
			SetText("offCallsign" + row, "--", Color.FromSRGBA(77, 93, 114, 255));
		else
			SetText("offCallsign" + row, callsign, Color.FromSRGBA(242, 153, 64, 255));
		string name = RL_MdtService.RankAndName(officer.m_iRank, officer.m_iType, officer.m_sName);
		if (officer.m_bTraining)
			SetText("offName" + row, name + " (Training)", Color.FromSRGBA(150, 165, 185, 255));
		else
			SetText("offName" + row, name, Color.FromSRGBA(220, 227, 236, 255));
		SetText("offCount" + row, "");
		SetVisible("offRank" + row + "Sizer", true);
		SetIcon("offRank" + row, RL_MdtService.INSIGNIA, RL_MdtService.RankIcon(officer.m_iRank, officer.m_iType));
	}

	protected void ShowRow(int row)
	{
		SetVisible("OffRow" + row, true);
	}

	protected void RenderRail()
	{
		// On the board the Quick Reference card sits under the BOLOs, so the rail shows one call less.
		int rows = RAIL_ROWS;
		if (m_bOnBoard)
			rows--;
		int count = Math.Min(m_aCalls.Count(), rows);
		for (int i = 0; i < RAIL_ROWS; i++)
		{
			Widget row = m_wRoot.FindAnyWidget("RailRow" + i + "Sizer");
			bool used = i < count;
			if (row)
				row.SetVisible(used);
			if (!used)
				continue;

			RL_MdtCall call = m_aCalls[i];
			string category = Esc(call.GetCategory());
			category.ToUpper();
			Color barColor = Color.FromSRGBA(242, 194, 48, 255);
			string categoryColor = GOLD;
			if (category.Contains("PANIC"))
			{
				barColor = Color.FromSRGBA(255, 80, 80, 255);
				categoryColor = RED;
			}
			else if (call.IsResponding())
			{
				barColor = Color.FromSRGBA(242, 153, 64, 255);
			}
			SetColor("railBar" + i, barColor);

			string location = "No location";
			vector position = call.GetLocationVector();
			if (position != vector.Zero)
				location = "Grid " + SCR_MapEntity.GetGridLabel(position);

			string unit = MUTED + "Unassigned" + END;
			if (call.IsResponding())
				unit = "Responding: " + AMBER + Esc(call.GetResponderName()) + END;

			string text = categoryColor + category + END + MUTED + "   " + call.GetTimeAgo() + END;
			text += "\n" + Esc(call.GetTitle());
			text += "\n" + MUTED + location + END;
			text += "\n" + unit;
			SetText("railText" + i, text);
		}

		TextWidget empty = TextWidget.Cast(m_wRoot.FindAnyWidget("railEmpty"));
		if (empty)
		{
			if (!m_bHasDispatch)
				empty.SetText("Loading calls...");
			else if (!m_bDispatchOk)
				empty.SetText("Could not load calls.");
			else
				empty.SetText("No active calls.");
			empty.SetVisible(count == 0);
		}

		int more = m_aCalls.Count() - count;
		if (more > 0)
			SetText("railMore", string.Format("+%1 more in Dispatches", more));
		else
			SetText("railMore", "");
		SetText("railCount", string.Format("%1 ACTIVE", m_aCalls.Count()));
	}

	// Corrections OPEN (green) / CLOSED (red): header chip for everyone, toggle for the Corrections watch commander.
	protected void RenderCorrections()
	{
		bool open = m_Board && m_Board.m_bDocOpen;
		Color color = Color.FromSRGBA(230, 70, 70, 255);
		Color fill = Color.FromSRGBA(122, 31, 31, 255);
		string state = "CLOSED";
		if (open)
		{
			color = Color.FromSRGBA(70, 200, 110, 255);
			fill = Color.FromSRGBA(26, 110, 52, 255);
			state = "OPEN";
		}
		if (!m_Board)
			state = "-";
		SetText("docChipValue", state, color);
		SetColor("docChipBorder", color);
		SetText("docToggleText", state + LockSuffix(RL_EMdtAction.DOC_TOGGLE), Color.FromSRGBA(255, 255, 255, 255));
		SetColor("DocToggleButtonBg", fill);

		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		bool holder = m_Board && me && m_Board.m_Doc.m_sCharacterId == me.GetCharacterId();
		if (m_DocToggle)
			m_DocToggle.GetRootWidget().SetEnabled(holder && LockLeft(RL_EMdtAction.DOC_TOGGLE) <= 0);
	}

	protected void RenderBolos()
	{
		if (!m_Board)
		{
			SetText("boloCount", "-");
			SetText("boloDetail", MUTED + "Loading..." + END);
			return;
		}
		if (m_Board.m_iBolos < 0)
		{
			SetText("boloCount", "-");
			SetText("boloDetail", MUTED + "Could not load BOLOs." + END);
			return;
		}
		SetText("boloCount", m_Board.m_iBolos.ToString());
		if (m_Board.m_iBolosUrgent > 0)
			SetText("boloDetail", RED + m_Board.m_iBolosUrgent.ToString() + " high or critical" + END);
		else if (m_Board.m_iBolos > 0)
			SetText("boloDetail", MUTED + "None high or critical" + END);
		else
			SetText("boloDetail", MUTED + "No active BOLOs" + END);
	}

	protected void UpdateFooter()
	{
		if (!m_wFooterText)
			return;
		if (!m_bOnBoard && IsUsingGamepad())
			m_wFooterText.SetText("D-pad: choose an app     A: open     B: close");
		else if (!m_bOnBoard)
			m_wFooterText.SetText("Live data refreshes every 15 s while the MDT is open.");
		else if (m_iOpenIncident > 0 && IsUsingGamepad())
			m_wFooterText.SetText("D-pad: move     A: press     RS: scroll details     B: back to the board");
		else if (m_iOpenIncident > 0)
			m_wFooterText.SetText("Attend to join. The incident commander adds details and disbands the incident when it is over.");
		else if (IsUsingGamepad())
			m_wFooterText.SetText("D-pad: move     A: press     RS: scroll roster     B: back");
		else if (CanEdit())
			m_wFooterText.SetText("Changes apply to this server and clear on restart.");
		else
			m_wFooterText.SetText("Read only: the watch commander and Deputies and above edit the board.");
	}

	//------------------------------------------------------------------------------------------------
	// Actions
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
		if (button == m_RailOpenButton)
		{
			m_wReturnFocus = button.GetRootWidget();
			RL_DispatchMenu.Open();
			return;
		}
		if (button == m_QrCardButton)
		{
			m_wReturnFocus = button.GetRootWidget();
			RL_QuickReferenceMenu.Open();
			return;
		}
		// A rail row opens Dispatches on that call (full details, map, respond / resolve).
		int railRow = m_aRailRows.Find(button);
		if (railRow >= 0 && railRow < m_aCalls.Count())
		{
			m_wReturnFocus = button.GetRootWidget();
			RL_DispatchMenu.Open(m_aCalls[railRow].GetId());
			return;
		}
		int tile = m_aTiles.Find(button);
		if (tile >= 0 && tile < m_aTileApps.Count())
		{
			m_wReturnFocus = button.GetRootWidget();
			OpenApp(m_aTileApps[tile]);
			return;
		}
		// A board incident row opens that incident's page.
		int incidentRow = m_aIncRows.Find(button);
		if (incidentRow >= 0 && incidentRow < m_aIncidentIds.Count())
		{
			ShowIncident(m_aIncidentIds[incidentRow], button.GetRootWidget());
			return;
		}
		if (button == m_AlertPrev || button == m_AlertNext)
		{
			int step = 1;
			if (button == m_AlertPrev)
				step = ALERT_LEVELS - 1;
			if (m_iPickLevel < 0)
				m_iPickLevel = 0;
			m_iPickLevel = (m_iPickLevel + step) % ALERT_LEVELS;
			RenderAlert(true);
			return;
		}
		if (button == m_AlertSet)
		{
			SetAlertLevel();
			return;
		}

		if (m_fActionCooldown > 0)
			return;

		if (button == m_LvsoWcButton)
		{
			SendAction(WatchAction(BoardWatch(true), RL_EMdtAction.ASSUME_LVSO, RL_EMdtAction.RELINQUISH_LVSO), 0);
			return;
		}
		if (button == m_DocToggle)
		{
			SendAction(RL_EMdtAction.DOC_TOGGLE, 0);
			return;
		}
		if (button == m_DocWcButton)
		{
			SendAction(WatchAction(BoardWatch(false), RL_EMdtAction.ASSUME_DOC, RL_EMdtAction.RELINQUISH_DOC), 0);
			return;
		}
		if (button == m_IncAddButton)
		{
			AddIncident();
			return;
		}
		if (button == m_RollCallButton)
		{
			SendAction(RL_EMdtAction.ROLL_CALL, 0);
			return;
		}
		if (OnIncidentButton(button))
			return;

		int asset = m_aAssetPlus.Find(button);
		if (asset >= 0)
		{
			SendAction(RL_EMdtAction.ASSET_ADD, asset);
			return;
		}
		asset = m_aAssetMinus.Find(button);
		if (asset >= 0)
			SendAction(RL_EMdtAction.ASSET_SUB, asset);
	}

	// Incident page buttons; true when the button was one of them.
	protected bool OnIncidentButton(SCR_ModularButtonComponent button)
	{
		if (button != m_IncCmdButton && button != m_IncCloseButton && button != m_IncAttendButton && button != m_IncNoteButton)
			return false;
		RL_MdtIncident incident = OpenIncident();
		if (!incident)
			return true;
		string myId = MyId();

		if (button == m_IncCmdButton)
		{
			if (incident.IsCommander(myId))
				SendAction(RL_EMdtAction.INCIDENT_RELINQUISH, incident.m_iId);
			else
				SendAction(RL_EMdtAction.INCIDENT_COMMAND, incident.m_iId);
		}
		else if (button == m_IncAttendButton)
		{
			if (incident.FindAttendee(myId) >= 0)
				SendAction(RL_EMdtAction.INCIDENT_LEAVE, incident.m_iId);
			else
				SendAction(RL_EMdtAction.INCIDENT_ATTEND, incident.m_iId);
		}
		else if (button == m_IncNoteButton)
		{
			AddNote(incident.m_iId);
		}
		else if (m_fDisbandArmed > 0)
		{
			m_fDisbandArmed = 0;
			SendAction(RL_EMdtAction.INCIDENT_CLOSE, incident.m_iId);
		}
		else
		{
			// Disbanding drops the details and attendance: first press arms it, the second sends it.
			m_fDisbandArmed = DISBAND_CONFIRM_SECONDS;
			RenderIncidentPage();
		}
		return true;
	}

	protected RL_EMdtAction WatchAction(RL_MdtWatch watch, RL_EMdtAction assume, RL_EMdtAction relinquish)
	{
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		if (watch && me && watch.m_sCharacterId == me.GetCharacterId())
			return relinquish;
		return assume;
	}

	protected void SendAction(RL_EMdtAction action, int param, string title = "", string details = "")
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || LockLeft(action) > 0)
			return;
		m_fActionCooldown = ACTION_COOLDOWN;
		int cooldown = RL_MdtService.ActionCooldownMs(action);
		if (cooldown > 0)
		{
			m_mLocks.Set(RL_MdtService.ActionCooldownGroup(action), cooldown / 1000.0);
			Render();
		}
		character.RequestMdtAction(this, action, param, title, details);
	}

	// Seconds left before this action may be sent again (0 = free).
	protected float LockLeft(RL_EMdtAction action)
	{
		float left;
		if (m_mLocks.Find(RL_MdtService.ActionCooldownGroup(action), left))
			return left;
		return 0;
	}

	protected string LockSuffix(RL_EMdtAction action)
	{
		float left = LockLeft(action);
		if (left <= 0)
			return "";
		return "  (" + Math.Ceil(left).ToString() + ")";
	}

	// Counts the locks down and redraws once a second while any is running (and when the last one ends).
	protected void UpdateLocks(float tDelta)
	{
		if (m_mLocks.IsEmpty())
			return;
		array<int> done = {};
		for (int i = 0; i < m_mLocks.Count(); i++)
		{
			float left = m_mLocks.GetElement(i) - tDelta;
			if (left <= 0)
				done.Insert(m_mLocks.GetKey(i));
			else
				m_mLocks.Set(m_mLocks.GetKey(i), left);
		}
		foreach (int key : done)
		{
			m_mLocks.Remove(key);
		}
		m_fLockRender += tDelta;
		if (!done.IsEmpty() || m_fLockRender >= 1)
		{
			m_fLockRender = 0;
			Render();
		}
	}

	protected void AddIncident()
	{
		if (!m_IncTitleInput)
			return;
		string title = m_IncTitleInput.GetValue().Trim();
		if (title.IsEmpty())
		{
			RL_Utils.Notify("Give the incident a title.", "MDT", 5, RL_NotificationType.ERROR);
			return;
		}
		string frequency = "";
		if (m_IncFreqInput)
			frequency = m_IncFreqInput.GetValue().Trim();

		SendAction(RL_EMdtAction.INCIDENT_ADD, 0, title, frequency);
		m_IncTitleInput.SetValue("");
		if (m_IncFreqInput)
			m_IncFreqInput.SetValue("");
	}

	// Incident commander only (the form is hidden for everyone else; the server checks again).
	protected void AddNote(int incidentId)
	{
		if (!m_IncNoteInput)
			return;
		string text = m_IncNoteInput.GetValue().Trim();
		if (text.IsEmpty())
		{
			RL_Utils.Notify("Write the detail first.", "MDT", 5, RL_NotificationType.ERROR);
			return;
		}
		SendAction(RL_EMdtAction.INCIDENT_NOTE, incidentId, text);
		m_IncNoteInput.SetValue("");
	}

	// Same request as the Alert Level phone app (LT and above, 30 s cooldown, checked again on the server).
	protected void SetAlertLevel()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !RL_MdtService.CanSetAlertLevel(character))
			return;
		RL_AlertLevelManagerComponent manager = RL_AlertLevelManagerComponent.GetInstance();
		if (manager && manager.GetAlertLevel() == m_iPickLevel)
			return;
		character.RequestSetAlertLevel(m_iPickLevel);
	}

	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (IsTyping() || m_fInputGrace > 0)
			return;
		if (m_iOpenIncident > 0)
			BackToBoard();
		else if (m_bOnBoard)
			ShowIndex();
		else
			Close();
	}

	protected void OnFieldWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	//------------------------------------------------------------------------------------------------
	// Helpers
	//------------------------------------------------------------------------------------------------
	protected bool CanEdit()
	{
		return RL_MdtService.CanEditBoard(RL_Utils.GetLocalCharacter(), m_Board);
	}

	protected int IncidentCount()
	{
		if (!m_Board)
			return 0;
		return m_Board.m_aIncidents.Count();
	}

	// Available officers: training status is listed but not counted (same as the police count for majors).
	protected int OfficerCount()
	{
		if (!m_Board)
			return 0;
		return m_Board.m_aOfficers.Count() - TrainingCount();
	}

	protected int TrainingCount()
	{
		if (!m_Board)
			return 0;
		int count = 0;
		foreach (RL_MdtOfficer officer : m_Board.m_aOfficers)
		{
			if (officer.m_bTraining)
				count++;
		}
		return count;
	}

	protected string AssetText(int index)
	{
		if (!m_Board || index >= m_Board.m_aAssets.Count())
			return "-";
		return m_Board.m_aAssets[index].ToString();
	}

	protected string CountText(int value)
	{
		if (!m_Board)
			return "-";
		return value.ToString();
	}

	protected static string WatchText(RL_MdtWatch watch)
	{
		if (!watch || !watch.IsHeld())
			return "Vacant";
		return RL_MdtService.RankAndName(watch.m_iRank, watch.m_iType, watch.m_sName);
	}

	protected bool IsTyping()
	{
		return (m_IncTitleInput && m_IncTitleInput.IsInWriteMode()) || (m_IncFreqInput && m_IncFreqInput.IsInWriteMode())
			|| (m_IncNoteInput && m_IncNoteInput.IsInWriteMode());
	}

	protected string MyId()
	{
		SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
		if (!me)
			return "";
		return me.GetCharacterId();
	}

	// The incident on the incident page, null when none is open (or it was disbanded).
	protected RL_MdtIncident OpenIncident()
	{
		if (m_iOpenIncident <= 0)
			return null;
		return RL_MdtService.FindIncident(m_Board, m_iOpenIncident);
	}

	// "--" when the incident was added without one.
	protected static string FrequencyText(RL_MdtIncident incident)
	{
		if (incident.m_sFrequency.IsEmpty())
			return "--";
		return incident.m_sFrequency;
	}

	protected void SetText(string widgetName, string value, Color color = null)
	{
		TextWidget widget = TextWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (!widget)
			return;
		widget.SetText(value);
		if (color)
			widget.SetColor(color);
	}

	protected void SetColor(string widgetName, Color color)
	{
		Widget widget = m_wRoot.FindAnyWidget(widgetName);
		if (widget)
			widget.SetColor(color);
	}

	protected void SetVisible(string widgetName, bool visible)
	{
		Widget widget = m_wRoot.FindAnyWidget(widgetName);
		if (widget)
			widget.SetVisible(visible);
	}

	// Empty image hides the icon.
	protected void SetIcon(string widgetName, ResourceName imageset, string image)
	{
		ImageWidget widget = ImageWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (!widget)
			return;
		if (image.IsEmpty())
		{
			widget.SetVisible(false);
			return;
		}
		widget.LoadImageFromSet(0, imageset, image);
		widget.SetVisible(true);
	}

	protected static void SetButtonEnabled(SCR_ModularButtonComponent button, bool enabled)
	{
		if (!button)
			return;
		Widget root = button.GetRootWidget();
		root.SetEnabled(enabled);
		if (enabled)
			root.SetOpacity(1);
		else
			root.SetOpacity(0.4);
	}

	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	protected void Focus(SCR_ModularButtonComponent button)
	{
		if (button && IsUsingGamepad())
			GetGame().GetWorkspace().SetFocusedWidget(button.GetRootWidget());
	}

	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	// Gamepad: always a visible control focused (the tile that opened the board hides with the index page).
	protected void UpdateFocus()
	{
		if (!IsUsingGamepad())
			return;
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (focused && focused.IsVisibleInHierarchy())
			return;
		if (m_iOpenIncident > 0)
			FocusIncident();
		else if (m_bOnBoard)
			FocusBoard();
		else
			Focus(FirstTile());
	}

	// First board control this officer can use (greyed-out buttons cannot take focus).
	protected void FocusBoard()
	{
		array<SCR_ModularButtonComponent> order = {m_LvsoWcButton, m_RollCallButton, m_DocWcButton, m_AlertSet, m_IncAddButton};
		if (!m_aIncRows.IsEmpty())
			order.Insert(m_aIncRows[0]);
		order.Insert(m_RailOpenButton);
		order.Insert(m_QrCardButton);
		FocusFirst(order);
	}

	protected void FocusIncident()
	{
		array<SCR_ModularButtonComponent> order = {m_IncAttendButton, m_IncCmdButton, m_IncNoteButton, m_IncCloseButton, m_RailOpenButton};
		FocusFirst(order);
	}

	protected void FocusFirst(array<SCR_ModularButtonComponent> order)
	{
		if (!IsUsingGamepad())
			return;
		foreach (SCR_ModularButtonComponent button : order)
		{
			if (button && button.GetRootWidget().IsEnabled() && button.GetRootWidget().IsVisibleInHierarchy())
			{
				GetGame().GetWorkspace().SetFocusedWidget(button.GetRootWidget());
				return;
			}
		}
	}

	// Keep a focused incident row on screen.
	protected void FollowIncidentFocus()
	{
		if (!m_bOnBoard || m_iOpenIncident > 0 || !IsUsingGamepad())
			return;
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (!focused || focused == m_wLastFocus)
			return;
		m_wLastFocus = focused;
		int count = m_aIncidentIds.Count();
		int row = -1;
		foreach (int i, SCR_ModularButtonComponent button : m_aIncRows)
		{
			if (button && button.GetRootWidget() == focused)
				row = i;
		}
		ScrollLayoutWidget scroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("incScroll"));
		if (row >= 0 && scroll && count > 1)
			scroll.SetSliderPos(0, row / (count - 1.0));
	}

	// Right stick scrolls the officer list on the board (the details lines on the incident page), from wherever the
	// wheel left it.
	protected void UpdateScroll(float tDelta)
	{
		if (!m_bOnBoard)
			return;
		ScrollLayoutWidget scroll = m_wOffScroll;
		if (m_iOpenIncident > 0)
			scroll = m_wNoteScroll;
		if (!scroll)
			return;
		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;
		float x, y;
		scroll.GetSliderPos(x, y);
		scroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}
}
