modded enum ChimeraMenuPreset
{
	RL_DmvServicesMenu
}

//! DMV Services, opened from the DMV clerk's "Plates and Tickets" action (RL_OpenDmvServicesAction).
//! Layout: UI/Layouts/PlateManagement/PlateManagement.layout (Tools/UILayouts/gen_dmv_services.py).
//! A small government website in the title office style, with three tabs:
//!   Home            - counts, two tiles that open the other tabs, how plates and tickets work
//!   License plates  - your vehicles, the selected vehicle's record, and the plate office: a random or custom plate, or
//!                     unregister. LVSO, LVFR and Government employees choose a civilian or a government plate, with the
//!                     rule that standard government vehicles carry government plates (civilian is for CID and Command).
//!   Tickets & fines - your unpaid tickets, paid from the bank
//! Controller: LB / RB (Q / E) switch tabs, the D-pad moves between explicitly linked controls, A presses the focused one,
//! X (R) refreshes, B (Esc) steps back: notice, then Home, then close. Everything is checked again on the server
//! (RL_LicensePlateCharacter, RL_TicketPaymentCharacter); the menu's own checks only explain.
class RL_DmvServicesMenu : ChimeraMenuBase
{
	protected static const int VEHICLE_ROWS = 60;	// gen_dmv_services.py VEHICLE_ROWS
	protected static const int TICKET_ROWS = 40;	// gen_dmv_services.py TICKET_ROWS
	protected static const int TAB_COUNT = 3;
	protected static const int TAB_HOME = 0;
	protected static const int TAB_PLATES = 1;
	protected static const int TAB_TICKETS = 2;
	protected static const float INPUT_GRACE = 0.35;
	protected static const float WAIT_TIMEOUT = 12.0;
	protected static const float REFRESH_INTERVAL = 2.5;	// the server answers one list load per 2 s
	protected static const float SCROLL_SPEED = 1.5;

	protected static const int NOTICE_NONE = 0;
	protected static const int NOTICE_INFO = 1;
	protected static const int NOTICE_CONFIRM = 2;
	protected static const int NOTICE_WAITING = 3;

	protected static const int ACTION_NONE = 0;
	protected static const int ACTION_RANDOM = 1;
	protected static const int ACTION_CUSTOM = 2;
	protected static const int ACTION_UNREGISTER = 3;
	protected static const int ACTION_PAY = 4;

	protected static const int STATUS_IN_GARAGE = 0;
	protected static const int STATUS_IMPOUNDED = 98;
	protected static const int STATUS_CHOPPED = 99;

	protected static RL_DmvServicesMenu s_Open;

	protected Widget m_wRoot;
	protected int m_iTab;

	// Header, tabs, footer
	protected TextWidget m_wCitizenName;
	protected TextWidget m_wBreadcrumb;
	protected TextWidget m_wFooterText;
	protected ref array<SCR_ModularButtonComponent> m_aTabButtons = {};
	protected ref array<TextWidget> m_aTabTexts = {};
	protected ref array<ImageWidget> m_aTabLines = {};
	protected ref array<ImageWidget> m_aTabBgs = {};
	protected ref array<Widget> m_aPages = {};
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_TabPrev;
	protected SCR_InputButtonComponent m_TabNext;
	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_RefreshButton;
	protected SCR_InputButtonComponent m_BackButton;

	// Home
	protected TextWidget m_wHomeWelcome;
	protected Widget m_wHomeWarrant;
	protected RichTextWidget m_wHomeWarrantText;
	protected TextWidget m_wHomeVehicles;
	protected TextWidget m_wHomeUnplated;
	protected TextWidget m_wHomeTickets;
	protected TextWidget m_wHomeOwed;
	protected RichTextWidget m_wHomePlatesMeta;
	protected RichTextWidget m_wHomeTicketsMeta;
	protected RichTextWidget m_wHomeInfo;
	protected SCR_ModularButtonComponent m_HomePlatesTile;
	protected SCR_ModularButtonComponent m_HomeTicketsTile;

	// License plates
	protected ref array<Widget> m_aVehicleSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aVehicleButtons = {};
	protected ref array<TextWidget> m_aVehicleTexts = {};
	protected ref array<TextWidget> m_aVehiclePlates = {};
	protected ref array<ImageWidget> m_aVehicleBgs = {};
	protected ScrollLayoutWidget m_wVehicleScroll;
	protected TextWidget m_wVehicleStatus;
	protected TextWidget m_wRecordName;
	protected TextWidget m_wRecordSub;
	protected TextWidget m_wRecordPlate;
	protected TextWidget m_wRecordPlateType;
	protected RichTextWidget m_wRecordStatus;
	protected RichTextWidget m_wRecordNotes;
	protected TextWidget m_wOfficeStatus;
	protected Widget m_wRegisterGroup;
	protected Widget m_wTypeGroup;
	protected Widget m_wUnregisterGroup;
	protected RichTextWidget m_wTypeWarning;
	protected RichTextWidget m_wCustomFee;
	protected RichTextWidget m_wUnregisterHint;
	protected SCR_ModularButtonComponent m_TypeCivButton;
	protected SCR_ModularButtonComponent m_TypeGovButton;
	protected TextWidget m_wTypeCivText;
	protected TextWidget m_wTypeGovText;
	protected ImageWidget m_wTypeCivBg;
	protected ImageWidget m_wTypeGovBg;
	protected SCR_ModularButtonComponent m_RandomButton;
	protected SCR_ModularButtonComponent m_CustomButton;
	protected SCR_ModularButtonComponent m_UnregisterButton;
	protected TextWidget m_wRandomText;
	protected TextWidget m_wCustomText;
	protected Widget m_wPlateEditRoot;
	protected SCR_EditBoxComponent m_PlateEdit;

	// Tickets
	protected ref array<Widget> m_aTicketSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aTicketButtons = {};
	protected ref array<TextWidget> m_aTicketTexts = {};
	protected ref array<TextWidget> m_aTicketAmounts = {};
	protected ref array<ImageWidget> m_aTicketBgs = {};
	protected ScrollLayoutWidget m_wTicketScroll;
	protected RichTextWidget m_wTicketsStatus;
	protected Widget m_wTicketsWarrant;
	protected RichTextWidget m_wTicketsWarrantText;
	protected TextWidget m_wTicketCharge;
	protected TextWidget m_wTicketSub;
	protected TextWidget m_wTicketAmount;
	protected TextWidget m_wTicketNotes;
	protected RichTextWidget m_wTicketExtra;
	protected RichTextWidget m_wTicketHint;
	protected SCR_ModularButtonComponent m_PayButton;
	protected TextWidget m_wPayText;

	// Notice
	protected Widget m_wNotice;
	protected TextWidget m_wNoticeTitle;
	protected RichTextWidget m_wNoticeBody;
	protected TextWidget m_wNoticeWarning;
	protected Widget m_wNoticeCancelSizer;
	protected SCR_InputButtonComponent m_NoticeAck;
	protected SCR_InputButtonComponent m_NoticeCancel;
	protected int m_iNotice;
	protected int m_iPendingAction;
	protected float m_fGrace;
	protected float m_fWait;

	// What the server sent and what is selected (by garage and ticket ID, so a refresh keeps the selection)
	protected ref array<ref RL_GarageItem> m_aVehicles = {};
	protected ref array<string> m_aVehicleNames = {};
	protected int m_iGarageTotal;
	protected bool m_bGarageLoaded;
	protected bool m_bGarageFailed;
	protected int m_iSelectedVehicle = -1;
	protected int m_iSelectedVehicleId;
	protected int m_iChosenType = -1;	// LVSO / LVFR / Government: -1 until they pick a plate type for this vehicle
	protected ref array<ref RL_TicketItem> m_aTickets = {};
	protected bool m_bTicketsLoaded;
	protected bool m_bTicketsFailed;
	protected int m_iSelectedTicket = -1;
	protected int m_iSelectedTicketId;

	// The request a confirmation is for, and the one waiting for the server
	protected int m_iRequestVehicleId;
	protected string m_sRequestPlate;
	protected int m_iRequestType;
	protected int m_iRequestTicketId;
	protected float m_fSinceRefresh = 100;
	protected bool m_bLoadRetried;	// a list load the server's 2 s limit dropped (menu reopened quickly) is asked once more
	protected Widget m_wLastFocus;

	//------------------------------------------------------------------------------------------------
	// Server results (RL_LicensePlateCharacter, RL_TicketPaymentCharacter). With the menu closed, the result becomes a
	// notification so it isn't lost.
	//------------------------------------------------------------------------------------------------
	static void OnGarage(bool success, string data)
	{
		if (s_Open) s_Open.SetGarage(success, data);
	}

	static void OnTickets(bool success, string data)
	{
		if (s_Open) s_Open.SetTickets(success, data);
	}

	static void OnPlateRegistered(bool success, string data)
	{
		bool registered;
		string plateText;
		string reason;
		ReadPlateResult(data, registered, plateText, reason);
		if (s_Open)
		{
			s_Open.OnRegisterResult(registered, plateText, reason);
			return;
		}
		if (registered)
			RL_Utils.Notify("Plate " + plateText + " registered. It goes on the vehicle now if it's out, or when it next comes out of a garage.", "DMV", 6, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify(reason, "DMV", 6, RL_NotificationType.ERROR);
	}

	static void OnPlateUnregistered(bool success, string data)
	{
		bool unregistered;
		string plateText;
		string reason;
		ReadPlateResult(data, unregistered, plateText, reason);
		if (reason.IsEmpty()) reason = "The DMV couldn't unregister the plate. Try again.";
		if (s_Open)
		{
			s_Open.OnUnregisterResult(unregistered, reason);
			return;
		}
		if (unregistered)
			RL_Utils.Notify("Plate unregistered.", "DMV", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify(reason, "DMV", 6, RL_NotificationType.ERROR);
	}

	static void OnTicketPaid(bool paid, int ticketId, int amount, string message)
	{
		if (s_Open)
		{
			s_Open.OnTicketResult(paid, ticketId, amount, message);
			return;
		}
		if (paid)
			RL_Utils.Notify(message, "TICKETS", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify(message, "TICKETS", 6, RL_NotificationType.ERROR);
	}

	protected static void ReadPlateResult(string data, out bool ok, out string plateText, out string reason)
	{
		ok = false;
		plateText = string.Empty;
		reason = string.Empty;
		if (data.IsEmpty()) return;
		JsonLoadContext json = new JsonLoadContext();
		if (!json.LoadFromString(data)) return;
		json.ReadValue("success", ok);
		json.ReadValue("plateText", plateText);
		json.ReadValue("reason", reason);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		s_Open = this;
		m_wRoot = GetRootWidget();

		m_wCitizenName = TextWidget.Cast(m_wRoot.FindAnyWidget("citizenName"));
		m_wBreadcrumb = TextWidget.Cast(m_wRoot.FindAnyWidget("navBreadcrumb"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		for (int i = 0; i < TAB_COUNT; i++)
		{
			m_aTabButtons.Insert(HookButton("Tab" + i));
			m_aTabTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("tabText" + i)));
			m_aTabLines.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("tabLine" + i)));
			m_aTabBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("Tab" + i + "Bg")));
		}
		m_aPages.Insert(m_wRoot.FindAnyWidget("homePage"));
		m_aPages.Insert(m_wRoot.FindAnyWidget("platesPage"));
		m_aPages.Insert(m_wRoot.FindAnyWidget("ticketsPage"));
		m_CloseButton = HookButton("DmvCloseButton");

		m_TabPrev = FindHintButton("TabPrevHint");
		if (m_TabPrev) m_TabPrev.m_OnActivated.Insert(OnTabPrev);
		m_TabNext = FindHintButton("TabNextHint");
		if (m_TabNext) m_TabNext.m_OnActivated.Insert(OnTabNext);
		m_SelectHint = FindHintButton("SelectHint");
		m_RefreshButton = RL_CoolButtonComponent.FindInputButton("RefreshRoot", m_wRoot);
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Insert(OnRefresh);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("DmvBackRoot", m_wRoot);
		if (m_BackButton) m_BackButton.m_OnActivated.Insert(OnBack);

		FindHomeWidgets();
		FindPlateWidgets();
		FindTicketWidgets();
		FindNoticeWidgets();

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			SetText(m_wCitizenName, "SIGNED IN  " + Upper(character.GetCharacterName()));
			SetText(m_wHomeWelcome, "WELCOME, " + Upper(character.GetCharacterName()));
		}

		m_iTab = TAB_HOME;
		Render();
		RequestData();
		FocusDefault();
	}

	override void OnMenuClose()
	{
		array<SCR_ModularButtonComponent> buttons = {m_CloseButton, m_HomePlatesTile, m_HomeTicketsTile, m_TypeCivButton, m_TypeGovButton,
			m_RandomButton, m_CustomButton, m_UnregisterButton, m_PayButton};
		buttons.InsertAll(m_aTabButtons);
		buttons.InsertAll(m_aVehicleButtons);
		buttons.InsertAll(m_aTicketButtons);
		foreach (SCR_ModularButtonComponent button : buttons)
		{
			if (button) button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_TabPrev) m_TabPrev.m_OnActivated.Remove(OnTabPrev);
		if (m_TabNext) m_TabNext.m_OnActivated.Remove(OnTabNext);
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Remove(OnRefresh);
		if (m_BackButton) m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_NoticeAck) m_NoticeAck.m_OnActivated.Remove(OnNoticeAck);
		if (m_NoticeCancel) m_NoticeCancel.m_OnActivated.Remove(OnBack);
		if (m_PlateEdit)
		{
			m_PlateEdit.m_OnTextChange.Remove(OnPlateTextChanged);
			m_PlateEdit.m_OnWriteModeLeave.Remove(OnPlateWriteModeLeave);
		}
		if (s_Open == this) s_Open = null;
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fGrace > 0) m_fGrace -= tDelta;
		m_fSinceRefresh += tDelta;

		if (m_iNotice == NOTICE_WAITING)
		{
			m_fWait += tDelta;
			if (m_fWait >= WAIT_TIMEOUT)
				ShowNotice(NOTICE_INFO, "NO RESPONSE", Muted() + "The DMV didn't answer. Press Refresh to see whether it went through." + End(), string.Empty);
			return;
		}
		if (m_iNotice != NOTICE_NONE) return;

		if (!m_bLoadRetried && (!m_bGarageLoaded || !m_bTicketsLoaded) && m_fSinceRefresh >= REFRESH_INTERVAL)
		{
			m_bLoadRetried = true;
			RequestData();
		}

		UpdateScroll(tDelta);
		FollowFocus();
		UpdateFocus();
	}

	//------------------------------------------------------------------------------------------------
	// Widgets
	//------------------------------------------------------------------------------------------------
	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button) return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp) comp.m_OnClicked.Insert(OnButtonClicked);
		return comp;
	}

	//! A key hint in the nav bar or footer: never takes focus, so the D-pad stays on the page
	protected SCR_InputButtonComponent FindHintButton(string name)
	{
		Widget widget = m_wRoot.FindAnyWidget(name);
		if (!widget) return null;
		widget.SetFlags(WidgetFlags.NOFOCUS);
		return SCR_InputButtonComponent.Cast(widget.FindHandler(SCR_InputButtonComponent));
	}

	protected void FindHomeWidgets()
	{
		m_wHomeWelcome = TextWidget.Cast(m_wRoot.FindAnyWidget("homeWelcome"));
		m_wHomeWarrant = m_wRoot.FindAnyWidget("homeWarrantSizer");
		m_wHomeWarrantText = RichTextWidget.Cast(m_wRoot.FindAnyWidget("homeWarrantText"));
		m_wHomeVehicles = TextWidget.Cast(m_wRoot.FindAnyWidget("homeVehiclesValue"));
		m_wHomeUnplated = TextWidget.Cast(m_wRoot.FindAnyWidget("homeUnplatedValue"));
		m_wHomeTickets = TextWidget.Cast(m_wRoot.FindAnyWidget("homeTicketsValue"));
		m_wHomeOwed = TextWidget.Cast(m_wRoot.FindAnyWidget("homeOwedValue"));
		m_wHomePlatesMeta = RichTextWidget.Cast(m_wRoot.FindAnyWidget("HomePlatesTileMeta"));
		m_wHomeTicketsMeta = RichTextWidget.Cast(m_wRoot.FindAnyWidget("HomeTicketsTileMeta"));
		m_wHomeInfo = RichTextWidget.Cast(m_wRoot.FindAnyWidget("homeInfoBody"));
		m_HomePlatesTile = HookButton("HomePlatesTile");
		m_HomeTicketsTile = HookButton("HomeTicketsTile");
	}

	protected void FindPlateWidgets()
	{
		for (int i = 0; i < VEHICLE_ROWS; i++)
		{
			m_aVehicleSizers.Insert(m_wRoot.FindAnyWidget("VehicleRow" + i + "Sizer"));
			m_aVehicleButtons.Insert(HookButton("VehicleRow" + i));
			m_aVehicleTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleRowText" + i)));
			m_aVehiclePlates.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleRowPlate" + i)));
			m_aVehicleBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("VehicleRow" + i + "Bg")));
		}
		m_wVehicleScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("vehScroll"));
		m_wVehicleStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("vehStatus"));
		m_wRecordName = TextWidget.Cast(m_wRoot.FindAnyWidget("recordName"));
		m_wRecordSub = TextWidget.Cast(m_wRoot.FindAnyWidget("recordSub"));
		m_wRecordPlate = TextWidget.Cast(m_wRoot.FindAnyWidget("recordPlate"));
		m_wRecordPlateType = TextWidget.Cast(m_wRoot.FindAnyWidget("recordPlateType"));
		m_wRecordStatus = RichTextWidget.Cast(m_wRoot.FindAnyWidget("recordStatus"));
		m_wRecordNotes = RichTextWidget.Cast(m_wRoot.FindAnyWidget("recordNotes"));
		m_wOfficeStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("officeStatus"));
		m_wRegisterGroup = m_wRoot.FindAnyWidget("registerGroup");
		m_wTypeGroup = m_wRoot.FindAnyWidget("typeGroup");
		m_wUnregisterGroup = m_wRoot.FindAnyWidget("unregisterGroup");
		m_wTypeWarning = RichTextWidget.Cast(m_wRoot.FindAnyWidget("typeWarningText"));
		m_wCustomFee = RichTextWidget.Cast(m_wRoot.FindAnyWidget("customFee"));
		m_wUnregisterHint = RichTextWidget.Cast(m_wRoot.FindAnyWidget("unregisterHint"));
		m_TypeCivButton = HookButton("TypeCivButton");
		m_TypeGovButton = HookButton("TypeGovButton");
		m_wTypeCivText = TextWidget.Cast(m_wRoot.FindAnyWidget("typeCivText"));
		m_wTypeGovText = TextWidget.Cast(m_wRoot.FindAnyWidget("typeGovText"));
		m_wTypeCivBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("TypeCivButtonBg"));
		m_wTypeGovBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("TypeGovButtonBg"));
		m_RandomButton = HookButton("RandomButton");
		m_CustomButton = HookButton("CustomButton");
		m_UnregisterButton = HookButton("UnregisterButton");
		m_wRandomText = TextWidget.Cast(m_wRoot.FindAnyWidget("RandomButtonText"));
		m_wCustomText = TextWidget.Cast(m_wRoot.FindAnyWidget("CustomButtonText"));

		m_wPlateEditRoot = m_wRoot.FindAnyWidget("PlateEditBox");
		if (m_wPlateEditRoot)
			m_PlateEdit = SCR_EditBoxComponent.Cast(m_wPlateEditRoot.FindHandler(SCR_EditBoxComponent));
		if (m_PlateEdit)
		{
			m_PlateEdit.SetPlaceholderText("ABC1234");
			m_PlateEdit.m_OnTextChange.Insert(OnPlateTextChanged);
			m_PlateEdit.m_OnWriteModeLeave.Insert(OnPlateWriteModeLeave);
		}
	}

	protected void FindTicketWidgets()
	{
		for (int i = 0; i < TICKET_ROWS; i++)
		{
			m_aTicketSizers.Insert(m_wRoot.FindAnyWidget("TicketRow" + i + "Sizer"));
			m_aTicketButtons.Insert(HookButton("TicketRow" + i));
			m_aTicketTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("ticketRowText" + i)));
			m_aTicketAmounts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("ticketRowAmount" + i)));
			m_aTicketBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("TicketRow" + i + "Bg")));
		}
		m_wTicketScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("ticketScroll"));
		m_wTicketsStatus = RichTextWidget.Cast(m_wRoot.FindAnyWidget("ticketsStatus"));
		m_wTicketsWarrant = m_wRoot.FindAnyWidget("ticketsWarrantSizer");
		m_wTicketsWarrantText = RichTextWidget.Cast(m_wRoot.FindAnyWidget("ticketsWarrantText"));
		m_wTicketCharge = TextWidget.Cast(m_wRoot.FindAnyWidget("ticketCharge"));
		m_wTicketSub = TextWidget.Cast(m_wRoot.FindAnyWidget("ticketSub"));
		m_wTicketAmount = TextWidget.Cast(m_wRoot.FindAnyWidget("ticketAmount"));
		m_wTicketNotes = TextWidget.Cast(m_wRoot.FindAnyWidget("ticketNotes"));
		m_wTicketExtra = RichTextWidget.Cast(m_wRoot.FindAnyWidget("ticketExtra"));
		m_wTicketHint = RichTextWidget.Cast(m_wRoot.FindAnyWidget("ticketHint"));
		m_PayButton = HookButton("PayButton");
		m_wPayText = TextWidget.Cast(m_wRoot.FindAnyWidget("PayButtonText"));
	}

	protected void FindNoticeWidgets()
	{
		m_wNotice = m_wRoot.FindAnyWidget("noticeOverlay");
		m_wNoticeTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeTitle"));
		m_wNoticeBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("noticeBody"));
		m_wNoticeWarning = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeWarning"));
		m_wNoticeCancelSizer = m_wRoot.FindAnyWidget("noticeCancelSizer");
		m_NoticeAck = RL_CoolButtonComponent.FindInputButton("NoticeAckRoot", m_wRoot);
		if (m_NoticeAck) m_NoticeAck.m_OnActivated.Insert(OnNoticeAck);
		m_NoticeCancel = RL_CoolButtonComponent.FindInputButton("NoticeCancelRoot", m_wRoot);
		if (m_NoticeCancel) m_NoticeCancel.m_OnActivated.Insert(OnBack);
	}

	//------------------------------------------------------------------------------------------------
	// Data
	//------------------------------------------------------------------------------------------------
	protected void RequestData()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character) return;
		m_fSinceRefresh = 0;
		character.LoadPlateManagement();
		character.RequestDmvTickets();
	}

	protected void SetGarage(bool success, string data)
	{
		m_bGarageLoaded = true;
		m_bGarageFailed = !success;
		m_aVehicles.Clear();
		m_aVehicleNames.Clear();
		m_iGarageTotal = 0;

		if (success && !data.IsEmpty())
		{
			RL_GarageArray parsed = new RL_GarageArray();
			parsed.ExpandFromRAW(data);
			if (parsed.data)
			{
				m_iGarageTotal = parsed.data.Count();
				foreach (RL_GarageItem item : parsed.data)
				{
					if (!item || m_aVehicles.Count() >= VEHICLE_ROWS) continue;
					string name = RL_ShopUtils.GetEntityDisplayName(item.GetPrefab());
					if (name.IsEmpty()) name = "Unknown vehicle";
					m_aVehicles.Insert(item);
					m_aVehicleNames.Insert(name);
				}
			}
		}

		// Keep the selected vehicle across a refresh; otherwise the first one.
		int previous = m_iSelectedVehicleId;
		m_iSelectedVehicle = -1;
		foreach (int index, RL_GarageItem vehicle : m_aVehicles)
		{
			if (vehicle.GetVehicleId() == previous) m_iSelectedVehicle = index;
		}
		if (m_iSelectedVehicle < 0 && !m_aVehicles.IsEmpty()) m_iSelectedVehicle = 0;
		SelectVehicle(m_iSelectedVehicle);
	}

	protected void SetTickets(bool success, string data)
	{
		m_bTicketsLoaded = true;
		m_bTicketsFailed = !success;
		m_aTickets.Clear();

		if (success && !data.IsEmpty())
		{
			RL_TicketArray parsed = new RL_TicketArray();
			parsed.ExpandFromRAW(data);
			if (parsed.data)
			{
				foreach (RL_TicketItem ticket : parsed.data)
				{
					if (ticket && m_aTickets.Count() < TICKET_ROWS) m_aTickets.Insert(ticket);
				}
			}
		}

		int previous = m_iSelectedTicketId;
		m_iSelectedTicket = -1;
		foreach (int index, RL_TicketItem ticket : m_aTickets)
		{
			if (ticket.id == previous) m_iSelectedTicket = index;
		}
		if (m_iSelectedTicket < 0 && !m_aTickets.IsEmpty()) m_iSelectedTicket = 0;
		SelectTicket(m_iSelectedTicket);
	}

	protected RL_GarageItem SelectedVehicle()
	{
		if (m_iSelectedVehicle < 0 || m_iSelectedVehicle >= m_aVehicles.Count()) return null;
		return m_aVehicles[m_iSelectedVehicle];
	}

	protected string SelectedVehicleName()
	{
		if (m_iSelectedVehicle < 0 || m_iSelectedVehicle >= m_aVehicleNames.Count()) return string.Empty;
		return m_aVehicleNames[m_iSelectedVehicle];
	}

	protected RL_GarageItem FindVehicle(int garageId)
	{
		foreach (RL_GarageItem vehicle : m_aVehicles)
		{
			if (vehicle.GetVehicleId() == garageId) return vehicle;
		}
		return null;
	}

	protected RL_TicketItem SelectedTicket()
	{
		if (m_iSelectedTicket < 0 || m_iSelectedTicket >= m_aTickets.Count()) return null;
		return m_aTickets[m_iSelectedTicket];
	}

	protected void SelectVehicle(int index)
	{
		int garageId = 0;
		if (index >= 0 && index < m_aVehicles.Count()) garageId = m_aVehicles[index].GetVehicleId();
		else index = -1;

		// Another vehicle: the plate type is chosen again and the typed plate is cleared.
		if (garageId != m_iSelectedVehicleId)
		{
			m_iChosenType = -1;
			if (m_PlateEdit) m_PlateEdit.SetValue(string.Empty);
		}
		m_iSelectedVehicle = index;
		m_iSelectedVehicleId = garageId;
		Render();
	}

	protected void SelectTicket(int index)
	{
		if (index < 0 || index >= m_aTickets.Count()) index = -1;
		m_iSelectedTicket = index;
		m_iSelectedTicketId = 0;
		if (index >= 0) m_iSelectedTicketId = m_aTickets[index].id;
		Render();
	}

	//------------------------------------------------------------------------------------------------
	// Rules the menu explains (the server checks them again)
	//------------------------------------------------------------------------------------------------
	//! LVSO (Police), LVFR (EMS) and Government may choose a government plate
	protected static bool IsGovEmployee()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		return character && character.CanUseGovernmentPlates();
	}

	//! The plate type the next registration uses, or -1 while a government employee hasn't chosen
	protected int ChosenType()
	{
		if (!IsGovEmployee()) return RL_ELicensePlateType.CIV;
		return m_iChosenType;
	}

	//! Empty when the selected vehicle's plate can be changed now, otherwise why not. A vehicle that is out gets its new
	//! plate straight away (the backend refuses one that is out on another server).
	protected string ChangeProblem(RL_GarageItem vehicle)
	{
		if (!vehicle) return "Select a vehicle.";
		int status = vehicle.GetStatus();
		if (status == STATUS_IMPOUNDED) return "This vehicle is impounded. Get it out of the impound before you change its plate.";
		if (status == STATUS_CHOPPED) return "This vehicle was chopped.";
		return string.Empty;
	}

	//! A controller on PC has no on-screen keyboard, so the custom plate box can't be typed in.
	protected static bool IsPcPad()
	{
		if (!IsUsingGamepad()) return false;
		EPlatform platform = System.GetPlatform();
		return platform == EPlatform.WINDOWS || platform == EPlatform.LINUX;
	}

	protected static string StatusName(int status)
	{
		if (status == STATUS_IN_GARAGE) return "In a garage";
		if (status == STATUS_IMPOUNDED) return "Impounded";
		if (status == STATUS_CHOPPED) return "Chopped";
		return "Out of the garage";
	}

	protected static string TypeName(int plateType)
	{
		switch (plateType)
		{
			case RL_ELicensePlateType.GOV: return "GOVERNMENT";
			case RL_ELicensePlateType.DONATOR: return "DONATOR";
		}
		return "CIVILIAN";
	}

	//! The plate text the custom box holds, upper case, or "" when it isn't a valid plate
	protected string TypedPlate()
	{
		if (!m_PlateEdit) return string.Empty;
		string text = m_PlateEdit.GetValue();
		text.ToUpper();
		if (!RL_LicensePlateUtils.IsValidPlateText(text)) return string.Empty;
		return text;
	}

	protected static string PolicyWarning()
	{
		return "All standard government vehicles must use a government plate. A civilian plate on a government vehicle is only for CID and Command.";
	}

	//! Blake 2026-11-08: the title office refuses them (RL_VehicleSaleRules.HasGovernmentPlate, vehicle_sales.rs).
	protected static string NoSaleWarning()
	{
		return "Vehicles with a government plate can't be sold to other players.";
	}

	//------------------------------------------------------------------------------------------------
	// Rendering
	//------------------------------------------------------------------------------------------------
	protected void Render()
	{
		RenderTabs();
		RenderHome();
		RenderPlates();
		RenderTickets();
		LinkNavigation();
	}

	protected void RenderTabs()
	{
		for (int i = 0; i < TAB_COUNT; i++)
		{
			bool selected = i == m_iTab;
			if (m_aPages[i]) m_aPages[i].SetVisible(selected);
			if (m_aTabTexts[i])
			{
				if (selected) m_aTabTexts[i].SetColor(Color.FromSRGBA(242, 194, 48, 255));
				else m_aTabTexts[i].SetColor(Color.FromSRGBA(220, 227, 236, 255));
			}
			if (m_aTabLines[i])
			{
				if (selected) m_aTabLines[i].SetOpacity(1);
				else m_aTabLines[i].SetOpacity(0);
			}
			if (m_aTabBgs[i])
			{
				if (selected) m_aTabBgs[i].SetColor(Color.FromSRGBA(28, 51, 82, 255));
				else m_aTabBgs[i].SetColor(Color.FromSRGBA(5, 12, 22, 255));
			}
		}

		if (m_iTab == TAB_PLATES)
		{
			SetText(m_wBreadcrumb, "DMV  /  License plates");
			SetText(m_wFooterText, "Select a vehicle, then choose its plate.   LB / RB (Q / E) switch tabs.");
		}
		else if (m_iTab == TAB_TICKETS)
		{
			SetText(m_wBreadcrumb, "DMV  /  Tickets and fines");
			SetText(m_wFooterText, "Select a ticket, then pay it.   LB / RB (Q / E) switch tabs.");
		}
		else
		{
			SetText(m_wBreadcrumb, "DMV  /  Home");
			SetText(m_wFooterText, "Choose a service.   LB / RB (Q / E) switch tabs.");
		}

		if (m_BackButton)
		{
			if (m_iTab == TAB_HOME) m_BackButton.SetLabel("Close");
			else m_BackButton.SetLabel("Back");
		}
	}

	protected void RenderHome()
	{
		int unplated = 0;
		foreach (RL_GarageItem vehicle : m_aVehicles)
		{
			if (vehicle.GetLicensePlate().IsEmpty()) unplated++;
		}
		int owed = TotalOwed();

		if (m_bGarageLoaded && !m_bGarageFailed)
		{
			SetText(m_wHomeVehicles, m_iGarageTotal.ToString());
			SetText(m_wHomeUnplated, unplated.ToString());
			SetRich(m_wHomePlatesMeta, Count(m_iGarageTotal, "vehicle", "vehicles") + "   -   " + unplated + " without a plate");
		}
		else
		{
			SetText(m_wHomeVehicles, "-");
			SetText(m_wHomeUnplated, "-");
			if (m_bGarageFailed) SetRich(m_wHomePlatesMeta, Red() + "Couldn't load your vehicles" + End());
			else SetRich(m_wHomePlatesMeta, Muted() + "Loading..." + End());
		}

		if (m_bTicketsLoaded && !m_bTicketsFailed)
		{
			SetText(m_wHomeTickets, m_aTickets.Count().ToString());
			SetText(m_wHomeOwed, RL_Utils.FormatMoney(owed));
			if (m_aTickets.IsEmpty()) SetRich(m_wHomeTicketsMeta, Green() + "No unpaid tickets" + End());
			else SetRich(m_wHomeTicketsMeta, Count(m_aTickets.Count(), "unpaid ticket", "unpaid tickets") + "   -   " + RL_Utils.FormatMoney(owed) + " owed");
		}
		else
		{
			SetText(m_wHomeTickets, "-");
			SetText(m_wHomeOwed, "-");
			if (m_bTicketsFailed) SetRich(m_wHomeTicketsMeta, Red() + "Couldn't load your tickets" + End());
			else SetRich(m_wHomeTicketsMeta, Muted() + "Loading..." + End());
		}

		bool warrant = HasWarrant();
		if (m_wHomeWarrant) m_wHomeWarrant.SetVisible(warrant);
		if (warrant) SetRich(m_wHomeWarrantText, "ACTIVE WARRANT  -  You have an active warrant. Paying your tickets doesn't clear it.");

		string info = Gold() + "License plates" + End() + "\n";
		info += "- A random plate costs " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.RANDOM_PLATE_FEE) + ". A custom plate is 1 to 7 letters or digits; shorter plates cost more (" + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetCustomPlateFee(7)) + " for 7 characters, " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetCustomPlateFee(1)) + " for 1). Every plate fee includes a " + SCR_ChimeraCharacter.PLATE_TAX_PERCENT + "% government tax.\n";
		info += "- To change a plate, unregister the old one first. Unregistering is free.\n";
		info += "- A new plate goes on the vehicle straight away if it's out, or when it next comes out of a garage. Impounded or chopped vehicles can't change plates.\n";
		info += "- LVSO, LVFR and Government employees choose a civilian or a government plate. " + PolicyWarning() + " " + NoSaleWarning() + "\n\n";
		info += Gold() + "Tickets and fines" + End() + "\n";
		info += "- Unpaid tickets are paid from your bank account, one at a time.";
		SetRich(m_wHomeInfo, info);
	}

	protected void RenderPlates()
	{
		for (int i = 0; i < VEHICLE_ROWS; i++)
		{
			bool used = i < m_aVehicles.Count();
			if (m_aVehicleSizers[i]) m_aVehicleSizers[i].SetVisible(used);
			if (!used) continue;

			RL_GarageItem vehicle = m_aVehicles[i];
			string line = m_aVehicleNames[i];
			if (vehicle.GetStatus() != STATUS_IN_GARAGE) line += "   (" + StatusName(vehicle.GetStatus()) + ")";
			string plate = vehicle.GetLicensePlate();
			if (plate.IsEmpty()) plate = "NO PLATE";
			SetRow(m_aVehicleTexts[i], m_aVehicleBgs[i], line, i == m_iSelectedVehicle);
			SetText(m_aVehiclePlates[i], Esc(plate));
		}

		if (!m_bGarageLoaded)
			SetText(m_wVehicleStatus, "Loading your vehicles...");
		else if (m_bGarageFailed)
			SetText(m_wVehicleStatus, "The DMV couldn't load your vehicles. Press Refresh to try again.");
		else if (m_aVehicles.IsEmpty())
			SetText(m_wVehicleStatus, "You don't own any vehicles.");
		else if (m_iGarageTotal > m_aVehicles.Count())
			SetText(m_wVehicleStatus, "Showing the first " + m_aVehicles.Count() + " of your " + m_iGarageTotal + " vehicles.");
		else
			SetText(m_wVehicleStatus, Count(m_aVehicles.Count(), "vehicle", "vehicles") + ". Select one to see its plate.");

		RenderRecord();
		RenderOffice();
	}

	protected void RenderRecord()
	{
		RL_GarageItem vehicle = SelectedVehicle();
		if (!vehicle)
		{
			SetText(m_wRecordName, "NO VEHICLE SELECTED");
			SetText(m_wRecordSub, "");
			SetText(m_wRecordPlate, "");
			SetText(m_wRecordPlateType, "");
			SetRich(m_wRecordStatus, Muted() + "Select one of your vehicles." + End());
			SetRich(m_wRecordNotes, "");
			return;
		}

		SetText(m_wRecordName, Upper(SelectedVehicleName()));
		SetText(m_wRecordSub, "Title no. " + vehicle.GetVehicleId() + "     " + StatusName(vehicle.GetStatus()));

		string plate = vehicle.GetLicensePlate();
		if (plate.IsEmpty())
		{
			SetText(m_wRecordPlate, "NONE");
			SetText(m_wRecordPlateType, "NO REGISTERED PLATE");
			SetRich(m_wRecordStatus, Amber() + "NO PLATE REGISTERED" + End() + "\n" + Muted() + "Register a random or custom plate in the plate office." + End());
		}
		else
		{
			SetText(m_wRecordPlate, Esc(plate));
			SetText(m_wRecordPlateType, TypeName(vehicle.GetPlateType()) + " PLATE");
			SetRich(m_wRecordStatus, Green() + "REGISTERED" + End() + "   to this vehicle and to you.");
		}

		string notes = "A new plate goes on when this vehicle next comes out of a garage.";
		if (vehicle.GetStatus() != STATUS_IN_GARAGE) notes = "This vehicle is out: a new plate goes on it straight away, and unregistering takes its plate off.";
		string problem = ChangeProblem(vehicle);
		if (!problem.IsEmpty()) notes = problem;
		SetRich(m_wRecordNotes, Muted() + notes + End());
	}

	protected void RenderOffice()
	{
		RL_GarageItem vehicle = SelectedVehicle();
		string problem = ChangeProblem(vehicle);
		bool canChange = vehicle && problem.IsEmpty();
		bool hasPlate = vehicle && !vehicle.GetLicensePlate().IsEmpty();
		bool gov = IsGovEmployee();
		int plateType = ChosenType();

		if (m_wRegisterGroup) m_wRegisterGroup.SetVisible(vehicle && !hasPlate);
		if (m_wUnregisterGroup) m_wUnregisterGroup.SetVisible(hasPlate);
		if (m_wTypeGroup) m_wTypeGroup.SetVisible(gov);

		string status = problem;
		if (status.IsEmpty() && !hasPlate && plateType < 0) status = "Choose the plate type first.";
		SetText(m_wOfficeStatus, status);
		if (m_wOfficeStatus) m_wOfficeStatus.SetVisible(!status.IsEmpty());

		// Plate type (LVSO, LVFR, Government)
		SetChoice(m_wTypeCivText, m_wTypeCivBg, m_iChosenType == RL_ELicensePlateType.CIV);
		SetChoice(m_wTypeGovText, m_wTypeGovBg, m_iChosenType == RL_ELicensePlateType.GOV);
		SetButtonEnabled(m_TypeCivButton, canChange && !hasPlate);
		SetButtonEnabled(m_TypeGovButton, canChange && !hasPlate);
		SetRich(m_wTypeWarning, PolicyWarning() + " " + NoSaleWarning());

		bool typeReady = plateType >= 0;
		SetText(m_wRandomText, "GET A RANDOM PLATE  -  " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.RANDOM_PLATE_FEE));
		SetButtonEnabled(m_RandomButton, canChange && !hasPlate && typeReady);

		string typed = TypedPlate();
		string raw;
		if (m_PlateEdit) raw = m_PlateEdit.GetValue();
		if (!typed.IsEmpty())
		{
			int fee = SCR_ChimeraCharacter.GetCustomPlateFee(typed.Length());
			SetRich(m_wCustomFee, Count(typed.Length(), "character", "characters") + ":  " + Gold() + RL_Utils.FormatMoney(fee) + End() + Muted() + "   includes " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetPlateTax(fee)) + " government tax" + End());
			SetText(m_wCustomText, "REGISTER  " + typed + "  -  " + RL_Utils.FormatMoney(fee));
		}
		else
		{
			if (raw.IsEmpty() && IsPcPad())
				SetRich(m_wCustomFee, Muted() + "A custom plate needs a keyboard on PC. With a controller, get a random plate." + End());
			else if (raw.IsEmpty())
				SetRich(m_wCustomFee, Muted() + "Shorter plates cost more: " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetCustomPlateFee(7)) + " for 7 characters up to " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetCustomPlateFee(1)) + " for 1." + End());
			else
				SetRich(m_wCustomFee, Red() + "Letters and digits only, up to 7." + End());
			SetText(m_wCustomText, "REGISTER CUSTOM PLATE");
		}
		SetButtonEnabled(m_CustomButton, canChange && !hasPlate && typeReady && !typed.IsEmpty());
		if (m_wPlateEditRoot) m_wPlateEditRoot.SetEnabled(canChange && !hasPlate);

		if (hasPlate)
			SetRich(m_wUnregisterHint, "This vehicle has plate " + Gold() + Esc(vehicle.GetLicensePlate()) + End() + ". To change it, unregister it first, then register a new one. Unregistering is free.");
		SetButtonEnabled(m_UnregisterButton, canChange && hasPlate);
	}

	protected void RenderTickets()
	{
		for (int i = 0; i < TICKET_ROWS; i++)
		{
			bool used = i < m_aTickets.Count();
			if (m_aTicketSizers[i]) m_aTicketSizers[i].SetVisible(used);
			if (!used) continue;

			RL_TicketItem ticket = m_aTickets[i];
			SetRow(m_aTicketTexts[i], m_aTicketBgs[i], ticket.charge, i == m_iSelectedTicket);
			SetText(m_aTicketAmounts[i], RL_Utils.FormatMoney(ticket.ticketAmount));
		}

		if (!m_bTicketsLoaded)
			SetRich(m_wTicketsStatus, Muted() + "Loading your tickets..." + End());
		else if (m_bTicketsFailed)
			SetRich(m_wTicketsStatus, Red() + "The court records couldn't be loaded. Press Refresh to try again." + End());
		else if (m_aTickets.IsEmpty())
			SetRich(m_wTicketsStatus, Green() + "You have no unpaid tickets." + End());
		else
			SetRich(m_wTicketsStatus, Count(m_aTickets.Count(), "unpaid ticket", "unpaid tickets") + "   -   " + Gold() + RL_Utils.FormatMoney(TotalOwed()) + End() + " owed");

		bool warrant = HasWarrant();
		if (m_wTicketsWarrant) m_wTicketsWarrant.SetVisible(warrant);
		if (warrant) SetRich(m_wTicketsWarrantText, "ACTIVE WARRANT  -  Paying your tickets doesn't clear a warrant.");

		RL_TicketItem ticket = SelectedTicket();
		if (!ticket)
		{
			SetText(m_wTicketCharge, "NO TICKET SELECTED");
			SetText(m_wTicketSub, "");
			SetText(m_wTicketAmount, "");
			SetText(m_wTicketNotes, "");
			SetRich(m_wTicketExtra, "");
			SetText(m_wPayText, "PAY FROM BANK");
			SetButtonEnabled(m_PayButton, false);
			if (m_bTicketsLoaded && m_aTickets.IsEmpty())
				SetRich(m_wTicketHint, Muted() + "Nothing to pay." + End());
			else
				SetRich(m_wTicketHint, Muted() + "Select a ticket to pay it." + End());
			return;
		}

		SetText(m_wTicketCharge, Upper(Esc(ticket.charge)));
		SetText(m_wTicketSub, "Ticket no. " + ticket.id + "     Issued " + ticket.dateAdded);
		SetText(m_wTicketAmount, RL_Utils.FormatMoney(ticket.ticketAmount));
		if (ticket.notes.IsEmpty()) SetText(m_wTicketNotes, "None");
		else SetText(m_wTicketNotes, Esc(ticket.notes));
		SetRich(m_wTicketExtra, "");
		SetText(m_wPayText, "PAY FROM BANK  -  " + RL_Utils.FormatMoney(ticket.ticketAmount));
		SetButtonEnabled(m_PayButton, true);
		SetRich(m_wTicketHint, Muted() + "Paid from your bank account straight away." + End());
	}

	protected int TotalOwed()
	{
		int total = 0;
		foreach (RL_TicketItem ticket : m_aTickets)
		{
			total += ticket.ticketAmount;
		}
		return total;
	}

	protected static bool HasWarrant()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		return character && !character.IsDeleted() && character.GetHasWarrant();
	}

	protected void SetRow(TextWidget label, ImageWidget background, string line, bool selected)
	{
		if (label)
		{
			label.SetText(Esc(line));
			if (selected) label.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			else label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
		}
		if (background)
		{
			if (selected) background.SetColor(Color.FromSRGBA(28, 51, 82, 255));
			else background.SetColor(Color.FromSRGBA(5, 14, 25, 255));
		}
	}

	protected void SetChoice(TextWidget label, ImageWidget background, bool chosen)
	{
		if (label)
		{
			if (chosen) label.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			else label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
		}
		if (background)
		{
			if (chosen) background.SetColor(Color.FromSRGBA(28, 51, 82, 255));
			else background.SetColor(Color.FromSRGBA(5, 14, 25, 255));
		}
	}

	protected static void SetButtonEnabled(SCR_ModularButtonComponent button, bool enabled)
	{
		if (!button) return;
		Widget root = button.GetRootWidget();
		root.SetEnabled(enabled);
		if (enabled) root.SetOpacity(1);
		else root.SetOpacity(0.4);
	}

	//------------------------------------------------------------------------------------------------
	// Controller: explicit D-pad links, the default focus per tab, scrolling
	//------------------------------------------------------------------------------------------------
	protected void LinkNavigation()
	{
		// Home: the two tiles
		Widget platesTile = Root(m_HomePlatesTile);
		Widget ticketsTile = Root(m_HomeTicketsTile);
		LinkAll(platesTile, null, null, null, ticketsTile);
		LinkAll(ticketsTile, null, null, platesTile, null);

		// License plates: vehicle rows | office controls
		array<Widget> rows = {};
		for (int i = 0; i < m_aVehicles.Count() && i < VEHICLE_ROWS; i++)
		{
			rows.Insert(Root(m_aVehicleButtons[i]));
		}
		Widget rowTarget = SelectedVehicleRow();
		array<Widget> office = OfficeColumn();
		Widget officeFirst;
		if (!office.IsEmpty()) officeFirst = office[0];
		LinkColumn(rows, null, officeFirst);
		LinkColumn(office, rowTarget, null);

		// The plate box's root hands focus to its inner edit widget, which then holds it: give it the same links, or
		// the D-pad falls back to automatic navigation from there (RL_VehicleSaleDialog.FinishFields does the same).
		int boxIndex = office.Find(m_wPlateEditRoot);
		Widget innerBox;
		if (m_PlateEdit) innerBox = m_PlateEdit.GetEditBoxWidget();
		if (innerBox && boxIndex >= 0)
		{
			Widget aboveBox, belowBox;
			if (boxIndex > 0) aboveBox = office[boxIndex - 1];
			if (boxIndex + 1 < office.Count()) belowBox = office[boxIndex + 1];
			LinkAll(innerBox, aboveBox, belowBox, rowTarget, null);
		}

		// The two plate type buttons sit side by side: Civilian leads the column, Government is to its right.
		Widget civ = Root(m_TypeCivButton);
		Widget gov = Root(m_TypeGovButton);
		int civIndex = office.Find(civ);
		if (civIndex >= 0 && Usable(gov))
		{
			Widget below;
			if (civIndex + 1 < office.Count()) below = office[civIndex + 1];
			Link(civ, WidgetNavigationDirection.RIGHT, gov);
			LinkAll(gov, null, below, civ, null);
		}

		// Tickets: ticket rows | Pay
		array<Widget> ticketRows = {};
		for (int i = 0; i < m_aTickets.Count() && i < TICKET_ROWS; i++)
		{
			ticketRows.Insert(Root(m_aTicketButtons[i]));
		}
		Widget pay = Root(m_PayButton);
		if (!Usable(pay)) pay = null;
		LinkColumn(ticketRows, null, pay);
		LinkAll(pay, null, null, SelectedTicketRow(), null);
	}

	//! The office controls a player can use now, top to bottom (Government sits beside Civilian, linked separately)
	protected array<Widget> OfficeColumn()
	{
		array<Widget> column = {};
		array<Widget> order = {Root(m_TypeCivButton), Root(m_RandomButton), m_wPlateEditRoot, Root(m_CustomButton), Root(m_UnregisterButton)};
		foreach (Widget widget : order)
		{
			// A controller on PC can't type, so the plate box would be a dead end there.
			if (widget == m_wPlateEditRoot && IsPcPad()) continue;
			if (Usable(widget)) column.Insert(widget);
		}
		return column;
	}

	protected static bool Usable(Widget widget)
	{
		return widget && widget.IsEnabled() && widget.IsVisibleInHierarchy();
	}

	protected static Widget Root(SCR_ModularButtonComponent button)
	{
		if (!button) return null;
		return button.GetRootWidget();
	}

	protected Widget SelectedVehicleRow()
	{
		if (m_iSelectedVehicle >= 0 && m_iSelectedVehicle < m_aVehicles.Count()) return Root(m_aVehicleButtons[m_iSelectedVehicle]);
		if (!m_aVehicles.IsEmpty()) return Root(m_aVehicleButtons[0]);
		return null;
	}

	protected Widget SelectedTicketRow()
	{
		if (m_iSelectedTicket >= 0 && m_iSelectedTicket < m_aTickets.Count()) return Root(m_aTicketButtons[m_iSelectedTicket]);
		if (!m_aTickets.IsEmpty()) return Root(m_aTicketButtons[0]);
		return null;
	}

	//! Up / down between neighbours (stop at the ends), left and right to the given targets (stop when none)
	protected static void LinkColumn(array<Widget> column, Widget left, Widget right)
	{
		int count = column.Count();
		for (int i = 0; i < count; i++)
		{
			Widget up, down;
			if (i > 0) up = column[i - 1];
			if (i + 1 < count) down = column[i + 1];
			LinkAll(column[i], up, down, left, right);
		}
	}

	protected static void LinkAll(Widget widget, Widget up, Widget down, Widget left, Widget right)
	{
		if (!widget) return;
		Link(widget, WidgetNavigationDirection.UP, up);
		Link(widget, WidgetNavigationDirection.DOWN, down);
		Link(widget, WidgetNavigationDirection.LEFT, left);
		Link(widget, WidgetNavigationDirection.RIGHT, right);
	}

	protected static void Link(Widget widget, WidgetNavigationDirection direction, Widget target)
	{
		if (!widget) return;
		if (target) widget.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, target.GetName());
		else widget.SetNavigation(direction, WidgetNavigationRuleType.STOP, "");
	}

	protected static bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	protected bool IsTyping()
	{
		return m_PlateEdit && m_PlateEdit.IsInWriteMode();
	}

	protected static void FocusWidget(Widget widget)
	{
		if (widget) GetGame().GetWorkspace().SetFocusedWidget(widget);
	}

	//! Gamepad: the first thing to use on the current tab, or nothing (a tab with nothing to use yet must not leave
	//! focus on a hidden control of the previous tab, where A would still press it)
	protected void FocusDefault()
	{
		if (!IsUsingGamepad()) return;
		Widget target;
		if (m_iTab == TAB_PLATES)
		{
			target = SelectedVehicleRow();
			array<Widget> office = OfficeColumn();
			if (!target && !office.IsEmpty()) target = office[0];
		}
		else if (m_iTab == TAB_TICKETS)
		{
			target = SelectedTicketRow();
		}
		else
		{
			target = Root(m_HomePlatesTile);
		}
		GetGame().GetWorkspace().SetFocusedWidget(target);
	}

	//! Gamepad: never leave focus on nothing or on a hidden or greyed-out control (the plate box's inner widget counts
	//! as greyed out when its root is)
	protected void UpdateFocus()
	{
		if (!IsUsingGamepad() || IsTyping()) return;
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		bool usable = focused && focused.IsVisibleInHierarchy() && focused.IsEnabled();
		if (usable && m_PlateEdit && focused == m_PlateEdit.GetEditBoxWidget() && !Usable(m_wPlateEditRoot)) usable = false;
		if (usable) return;
		if (!focused && !SelectedVehicleRow() && !SelectedTicketRow() && m_iTab != TAB_HOME) return;
		FocusDefault();
	}

	//! Gamepad: focusing a row selects it (the mouse selects by clicking), and the focused row stays in view
	protected void FollowFocus()
	{
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (!focused || focused == m_wLastFocus) return;
		m_wLastFocus = focused;
		if (!IsUsingGamepad()) return;

		for (int i = 0; i < m_aVehicles.Count() && i < VEHICLE_ROWS; i++)
		{
			if (Root(m_aVehicleButtons[i]) != focused) continue;
			if (i != m_iSelectedVehicle) SelectVehicle(i);
			RL_MarketplaceVisuals.ScrollIntoView(m_wVehicleScroll, m_aVehicleSizers[i]);
			return;
		}
		for (int i = 0; i < m_aTickets.Count() && i < TICKET_ROWS; i++)
		{
			if (Root(m_aTicketButtons[i]) != focused) continue;
			if (i != m_iSelectedTicket) SelectTicket(i);
			RL_MarketplaceVisuals.ScrollIntoView(m_wTicketScroll, m_aTicketSizers[i]);
			return;
		}
	}

	//! Right stick scrolls the current tab's list
	protected void UpdateScroll(float tDelta)
	{
		ScrollLayoutWidget scroll;
		if (m_iTab == TAB_PLATES) scroll = m_wVehicleScroll;
		else if (m_iTab == TAB_TICKETS) scroll = m_wTicketScroll;
		if (!scroll) return;

		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1) return;
		float x, y;
		scroll.GetSliderPos(x, y);
		scroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}

	//------------------------------------------------------------------------------------------------
	// Notice
	//------------------------------------------------------------------------------------------------
	protected void ShowNotice(int kind, string title, string body, string warning, string confirmLabel = "")
	{
		m_iNotice = kind;
		m_fGrace = INPUT_GRACE;
		m_fWait = 0;
		SetText(m_wNoticeTitle, title);
		SetRich(m_wNoticeBody, body);
		SetText(m_wNoticeWarning, warning);
		if (m_wNoticeWarning) m_wNoticeWarning.SetVisible(!warning.IsEmpty());
		if (m_wNoticeCancelSizer) m_wNoticeCancelSizer.SetVisible(kind == NOTICE_CONFIRM);
		if (m_NoticeAck)
		{
			if (kind == NOTICE_CONFIRM) m_NoticeAck.SetLabel(confirmLabel);
			else if (kind == NOTICE_WAITING) m_NoticeAck.SetLabel("Please wait");
			else m_NoticeAck.SetLabel("Acknowledge");
			m_NoticeAck.SetEnabled(kind != NOTICE_WAITING);
		}
		if (m_wNotice) m_wNotice.SetVisible(true);
		GetGame().GetWorkspace().SetFocusedWidget(null);
	}

	protected void CloseNotice()
	{
		m_iNotice = NOTICE_NONE;
		m_iPendingAction = ACTION_NONE;
		m_fGrace = INPUT_GRACE;
		m_wLastFocus = null;
		if (m_wNotice) m_wNotice.SetVisible(false);
		Render();
		FocusDefault();
	}

	protected void ConfirmPlate(int action)
	{
		RL_GarageItem vehicle = SelectedVehicle();
		int plateType = ChosenType();
		if (!vehicle || !ChangeProblem(vehicle).IsEmpty() || plateType < 0) return;

		string plate;
		int fee = SCR_ChimeraCharacter.RANDOM_PLATE_FEE;
		if (action == ACTION_CUSTOM)
		{
			plate = TypedPlate();
			if (plate.IsEmpty()) return;
			if (!RL_LicensePlateUtils.IsPlateTextAllowed(plate))
			{
				ShowNotice(NOTICE_INFO, "PICK ANOTHER PLATE", Red() + "That plate isn't allowed. Pick something else." + End(), string.Empty);
				return;
			}
			fee = SCR_ChimeraCharacter.GetCustomPlateFee(plate.Length());
		}

		m_iPendingAction = action;
		m_iRequestVehicleId = vehicle.GetVehicleId();
		m_sRequestPlate = plate;
		m_iRequestType = plateType;

		string body = Gold() + Esc(SelectedVehicleName()) + End() + "   Title no. " + vehicle.GetVehicleId() + "\n\n";
		if (plate.IsEmpty()) body += "Plate   a random plate picked by the DMV\n";
		else body += "Plate   " + Gold() + plate + End() + "\n";
		body += "Plate type   " + TypeName(plateType) + "\n";
		body += "Fee   " + RL_Utils.FormatMoney(fee) + " from your bank account\n";
		body += Muted() + "Includes " + RL_Utils.FormatMoney(SCR_ChimeraCharacter.GetPlateTax(fee)) + " government tax (" + SCR_ChimeraCharacter.PLATE_TAX_PERCENT + "%)" + End() + "\n\n";
		if (vehicle.GetStatus() == STATUS_IN_GARAGE)
			body += Muted() + "The plate is fitted the next time the vehicle comes out of a garage." + End();
		else
			body += Muted() + "The vehicle is out: the plate goes on it straight away." + End();

		string warning = "Plate registrations are recorded under your character ID.";
		if (IsGovEmployee())
		{
			if (plateType == RL_ELicensePlateType.CIV)
				warning = "Civilian plate: " + PolicyWarning();
			else
				warning = "Government plate: only for government vehicles. " + NoSaleWarning() + " " + PolicyWarning();
		}
		ShowNotice(NOTICE_CONFIRM, "REGISTER PLATE", body, warning, "Pay " + RL_Utils.FormatMoney(fee));
	}

	protected void ConfirmUnregister()
	{
		RL_GarageItem vehicle = SelectedVehicle();
		if (!vehicle || !ChangeProblem(vehicle).IsEmpty() || vehicle.GetLicensePlate().IsEmpty()) return;

		m_iPendingAction = ACTION_UNREGISTER;
		m_iRequestVehicleId = vehicle.GetVehicleId();
		string body = Gold() + Esc(SelectedVehicleName()) + End() + "   Title no. " + vehicle.GetVehicleId() + "\n\n";
		body += "Plate   " + Gold() + Esc(vehicle.GetLicensePlate()) + End() + "\n\n";
		body += Muted() + "Unregistering is free. Register a new plate afterwards to give this vehicle a plate again." + End();
		ShowNotice(NOTICE_CONFIRM, "UNREGISTER PLATE", body, "Plate changes are recorded under your character ID.", "Unregister");
	}

	protected void ConfirmPay()
	{
		RL_TicketItem ticket = SelectedTicket();
		if (!ticket) return;

		m_iPendingAction = ACTION_PAY;
		m_iRequestTicketId = ticket.id;
		string body = Gold() + Esc(ticket.charge) + End() + "\n";
		body += "Ticket no. " + ticket.id + "   issued " + Esc(ticket.dateAdded) + "\n\n";
		body += "Amount   " + Gold() + RL_Utils.FormatMoney(ticket.ticketAmount) + End() + " from your bank account";
		ShowNotice(NOTICE_CONFIRM, "PAY TICKET", body, "Payments are recorded under your character ID.", "Pay " + RL_Utils.FormatMoney(ticket.ticketAmount));
	}

	protected void OnNoticeAck(SCR_InputButtonComponent button)
	{
		if (m_iNotice == NOTICE_NONE || m_iNotice == NOTICE_WAITING || m_fGrace > 0) return;
		if (m_iNotice != NOTICE_CONFIRM)
		{
			CloseNotice();
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
		{
			CloseNotice();
			return;
		}

		int action = m_iPendingAction;
		if (action == ACTION_RANDOM || action == ACTION_CUSTOM)
			character.RegisterNewPlate(m_iRequestVehicleId, m_sRequestPlate, m_iRequestType);
		else if (action == ACTION_UNREGISTER)
			character.UnregisterPlate(m_iRequestVehicleId);
		else if (action == ACTION_PAY)
			character.PayDmvTicket(m_iRequestTicketId);
		else
		{
			CloseNotice();
			return;
		}

		ShowNotice(NOTICE_WAITING, "PROCESSING", Muted() + "Waiting for the DMV..." + End(), string.Empty);
		m_iPendingAction = action;
	}

	protected void OnRegisterResult(bool registered, string plateText, string reason)
	{
		if (registered)
		{
			RL_GarageItem vehicle = FindVehicle(m_iRequestVehicleId);
			if (vehicle)
			{
				vehicle.licensePlate = plateText;
				vehicle.plateType = m_iRequestType;
			}
			ShowNotice(NOTICE_INFO, "PLATE REGISTERED", "Plate " + Gold() + Esc(plateText) + End() + " is registered.\n\n" + Muted() + "It's fitted the next time the vehicle comes out of a garage." + End(), string.Empty);
		}
		else
		{
			if (reason.IsEmpty()) reason = "The plate wasn't registered.";
			ShowNotice(NOTICE_INFO, "NOT REGISTERED", Red() + Esc(reason) + End(), string.Empty);
		}
		m_iPendingAction = ACTION_NONE;
		Render();
	}

	protected void OnUnregisterResult(bool unregistered, string reason)
	{
		if (unregistered)
		{
			RL_GarageItem vehicle = FindVehicle(m_iRequestVehicleId);
			if (vehicle) vehicle.licensePlate = string.Empty;
			m_iChosenType = -1;
			ShowNotice(NOTICE_INFO, "PLATE UNREGISTERED", "The plate is unregistered. You can register a new plate for this vehicle now.", string.Empty);
		}
		else
		{
			ShowNotice(NOTICE_INFO, "NOT UNREGISTERED", Red() + Esc(reason) + End(), string.Empty);
		}
		m_iPendingAction = ACTION_NONE;
		Render();
	}

	protected void OnTicketResult(bool paid, int ticketId, int amount, string message)
	{
		if (paid)
		{
			for (int i = m_aTickets.Count() - 1; i >= 0; i--)
			{
				if (m_aTickets[i].id == ticketId) m_aTickets.Remove(i);
			}
			if (m_iSelectedTicket >= m_aTickets.Count()) m_iSelectedTicket = m_aTickets.Count() - 1;
			m_iSelectedTicketId = 0;
			if (m_iSelectedTicket >= 0) m_iSelectedTicketId = m_aTickets[m_iSelectedTicket].id;
			ShowNotice(NOTICE_INFO, "TICKET PAID", Esc(message), string.Empty);
		}
		else
		{
			ShowNotice(NOTICE_INFO, "NOT PAID", Red() + Esc(message) + End(), string.Empty);
		}
		m_iPendingAction = ACTION_NONE;
		Render();
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void SetTab(int tab)
	{
		if (tab < 0 || tab >= TAB_COUNT) return;
		m_iTab = tab;
		m_wLastFocus = null;
		Render();
		FocusDefault();
	}

	protected void OnTabPrev(SCR_InputButtonComponent button)
	{
		if (m_iNotice != NOTICE_NONE || m_fGrace > 0 || IsTyping()) return;
		SetTab((m_iTab + TAB_COUNT - 1) % TAB_COUNT);
	}

	protected void OnTabNext(SCR_InputButtonComponent button)
	{
		if (m_iNotice != NOTICE_NONE || m_fGrace > 0 || IsTyping()) return;
		SetTab((m_iTab + 1) % TAB_COUNT);
	}

	//! Leaving the plate box (Enter, Esc, B) is the same key press the tab, back and select hints listen to: the grace
	//! keeps that press from also switching tabs or going Home.
	protected void OnPlateWriteModeLeave(string text)
	{
		m_fGrace = INPUT_GRACE;
	}

	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button || m_iNotice != NOTICE_NONE || m_fGrace > 0) return;

		if (button == m_CloseButton)
		{
			Close();
			return;
		}

		int tab = m_aTabButtons.Find(button);
		if (tab >= 0)
		{
			SetTab(tab);
			return;
		}
		if (button == m_HomePlatesTile)
		{
			SetTab(TAB_PLATES);
			return;
		}
		if (button == m_HomeTicketsTile)
		{
			SetTab(TAB_TICKETS);
			return;
		}

		int row = m_aVehicleButtons.Find(button);
		if (row >= 0 && row < m_aVehicles.Count())
		{
			SelectVehicle(row);
			// Gamepad: A on a vehicle goes on to the plate office.
			if (IsUsingGamepad())
			{
				array<Widget> office = OfficeColumn();
				if (!office.IsEmpty()) FocusWidget(office[0]);
			}
			return;
		}

		row = m_aTicketButtons.Find(button);
		if (row >= 0 && row < m_aTickets.Count())
		{
			SelectTicket(row);
			if (IsUsingGamepad() && Usable(Root(m_PayButton))) FocusWidget(Root(m_PayButton));
			return;
		}

		if (button == m_TypeCivButton)
		{
			m_iChosenType = RL_ELicensePlateType.CIV;
			Render();
			return;
		}
		if (button == m_TypeGovButton)
		{
			m_iChosenType = RL_ELicensePlateType.GOV;
			Render();
			return;
		}
		if (button == m_RandomButton)
		{
			ConfirmPlate(ACTION_RANDOM);
			return;
		}
		if (button == m_CustomButton)
		{
			ConfirmPlate(ACTION_CUSTOM);
			return;
		}
		if (button == m_UnregisterButton)
		{
			ConfirmUnregister();
			return;
		}
		if (button == m_PayButton)
			ConfirmPay();
	}

	protected void OnPlateTextChanged(string text)
	{
		RenderOffice();
		LinkNavigation();
	}

	protected void OnRefresh(SCR_InputButtonComponent button)
	{
		if (m_iNotice != NOTICE_NONE || m_fGrace > 0 || IsTyping()) return;
		if (m_fSinceRefresh < REFRESH_INTERVAL) return;
		RequestData();
	}

	//! B / Esc / Back / Cancel: cancels a confirmation or dismisses a result, then goes Home, then closes. Two buttons
	//! listen to the same key while a notice is up; the grace keeps the second from acting on the same press.
	protected void OnBack(SCR_InputButtonComponent button)
	{
		if (m_fGrace > 0 || m_iNotice == NOTICE_WAITING || IsTyping()) return;
		if (m_iNotice != NOTICE_NONE)
		{
			CloseNotice();
			return;
		}
		if (m_iTab != TAB_HOME)
		{
			SetTab(TAB_HOME);
			m_fGrace = INPUT_GRACE;
			return;
		}
		Close();
	}

	//------------------------------------------------------------------------------------------------
	// Text
	//------------------------------------------------------------------------------------------------
	protected static string Gold() { return "<color rgba=\"242,194,48,255\">"; }
	protected static string Amber() { return "<color rgba=\"242,153,64,255\">"; }
	protected static string Muted() { return "<color rgba=\"150,165,185,255\">"; }
	protected static string Red() { return "<color rgba=\"255,110,100,255\">"; }
	protected static string Green() { return "<color rgba=\"110,210,120,255\">"; }
	protected static string End() { return "</color>"; }

	protected static string Count(int count, string one, string many)
	{
		if (count == 1) return "1 " + one;
		return count.ToString() + " " + many;
	}

	protected static string Upper(string text)
	{
		string upper = text;
		upper.ToUpper();
		return upper;
	}

	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	protected static void SetText(TextWidget widget, string text)
	{
		if (widget) widget.SetText(text);
	}

	protected static void SetRich(RichTextWidget widget, string text)
	{
		if (widget) widget.SetText(text);
	}
}
