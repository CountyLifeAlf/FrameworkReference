// LVSO MDT Records app (opened from the MDT index). PERSON mode searches by exact CID or full name; the person found
// shows their active warrants, unpaid citations and total owed, and their last 10 charges on the Record tab, and every
// vehicle they own on the Vehicles tab (loaded the first time the tab opens). VIN mode shows one vehicle and its
// registered owner, with Open Owner Record to look the owner up. The server keeps each person and VIN for 10 minutes
// and limits lookups, person and VIN together (RL_MdtRecordsCharacter); there is no refresh button.
class RL_MdtRecordWarrant
{
	int id;
	int crimeId;
	string issuer;
	string details;
	string issuedAt;
}

class RL_MdtRecordCitation
{
	int id;
	string charge;
	int amount;
	string date;
}

class RL_MdtRecordCharge
{
	string charge;
	int fine;
	int jail;
	string officer;
	string notes;
	string date;
}

class RL_MdtRecordsMenu : ChimeraMenuBase
{
	protected static const float LOOKUP_COOLDOWN = 5.0;   // same as the server (RL_MdtRecordsCharacter)
	protected static const int GROUP_POOL = 40;           // vehicle group rows in the layout (gen_mdt_records.py)
	protected static const int COLLAPSE_OVER = 10;        // more vehicles than this: make groups start collapsed
	protected static const float WAIT_TIMEOUT = 15.0;
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string RED = "<color rgba=\"255,110,100,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
	protected TextWidget m_wStatus;
	protected TextWidget m_wPersonName;
	protected TextWidget m_wPersonCid;
	protected RichTextWidget m_wPersonSummary;
	protected TextWidget m_wAsOf;
	protected TextWidget m_wPanelTitle;
	protected RichTextWidget m_wBody;
	protected TextWidget m_wFooterText;
	protected ScrollLayoutWidget m_wScroll;

	protected SCR_EditBoxComponent m_QueryInput;
	protected SCR_ModularButtonComponent m_SearchButton;
	protected SCR_ModularButtonComponent m_RecordTab;
	protected SCR_ModularButtonComponent m_VehiclesTab;
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_ModularButtonComponent m_PersonModeButton;
	protected SCR_ModularButtonComponent m_VinModeButton;
	protected SCR_ModularButtonComponent m_OwnerRecordButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected Widget m_wOwnerRecord;
	protected TextWidget m_wSearchTitle;
	protected TextWidget m_wQueryLabel;
	protected TextWidget m_wPersonModeText;
	protected TextWidget m_wVinModeText;

	// Search mode. PLATE is written but DISABLED while license plates are broken (the MODE_PLATE parts below;
	// RL_MdtRecordsCharacter.RpcAsk_MdtPlateLookup lists everything to uncomment).
	protected static const int MODE_PERSON = 0;
	protected static const int MODE_VIN = 1;
	// protected static const int MODE_PLATE = 2;
	// protected SCR_ModularButtonComponent m_PlateModeButton;
	// protected TextWidget m_wPlateModeText;
	// protected int m_iSearchMode;		// mode of the last search sent (the no-vehicle text names a VIN or a plate)
	protected int m_iMode;

	// The vehicle on screen (VIN mode)
	protected bool m_bHasVin;
	protected int m_iVin;
	protected int m_iVinOwnerCid;		// 0 when no owner is on record
	protected string m_sVinOwner;
	protected string m_sVinPrefab;
	protected string m_sVinPlate;
	protected int m_iVinStatus;
	protected int m_iVinAsOf;

	// Centred notice over the whole window (Internal Affairs, busy, limit and error messages): the deputy must press
	// Acknowledge. While it is open the rest of the screen ignores input.
	protected Widget m_wNotice;
	protected ImageWidget m_wNoticeSeal;
	protected TextWidget m_wNoticeTitle;
	protected RichTextWidget m_wNoticeBody;
	protected SCR_InputButtonComponent m_NoticeAck;
	protected bool m_bNoticeOpen;
	protected float m_fNoticeGrace;		// ignore Acknowledge for a moment, so a held key cannot dismiss it unseen
	protected string m_sNoticeSeal;

	// The person on screen
	protected bool m_bHasPerson;
	protected string m_sName;
	protected int m_iCid;
	protected int m_iRecordAsOf;
	protected int m_iCitationCount;
	protected int m_iCitationTotal;
	protected ref array<ref RL_MdtRecordWarrant> m_aWarrants = {};
	protected ref array<ref RL_MdtRecordCitation> m_aCitations = {};
	protected ref array<ref RL_MdtRecordCharge> m_aCharges = {};
	protected bool m_bHasVehicles;
	protected int m_iVehicleTotal;
	protected int m_iVehiclesAsOf;
	protected ref array<ref RL_MdtVehicle> m_aVehicles = {};
	protected ref map<string, string> m_mVehicleNames = new map<string, string>();   // prefab -> name, this menu only

	// Vehicles tab: one collapsible row per make. m_aGroupKeys is the make group on each shown row; m_aOpenGroups the
	// groups opened for the person on screen (at most one entry per make, cleared for each new vehicle list).
	protected Widget m_wVehicleGroups;
	protected ref array<Widget> m_aGroupItems = {};
	protected ref array<SCR_ModularButtonComponent> m_aGroupButtons = {};
	protected ref array<TextWidget> m_aGroupTexts = {};
	protected ref array<RichTextWidget> m_aGroupBodies = {};
	protected ref array<int> m_aGroupKeys = {};
	protected ref set<int> m_aOpenGroups = new set<int>();

	protected bool m_bVehiclesTab;
	protected bool m_bWaitingRecord;
	protected bool m_bWaitingVehicles;
	protected float m_fWait;
	protected float m_fCooldown;
	protected float m_fInputGrace;
	protected float m_fClock;
	protected bool m_bGamepad;

	static RL_MdtRecordsMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		if (!RL_MdtService.CanUseMdt(RL_Utils.GetLocalCharacter()))
			return null;
		return RL_MdtRecordsMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_MdtRecordsMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("searchStatus"));
		m_wPersonName = TextWidget.Cast(m_wRoot.FindAnyWidget("personName"));
		m_wPersonCid = TextWidget.Cast(m_wRoot.FindAnyWidget("personCid"));
		m_wPersonSummary = RichTextWidget.Cast(m_wRoot.FindAnyWidget("personSummary"));
		m_wAsOf = TextWidget.Cast(m_wRoot.FindAnyWidget("asOfText"));
		m_wPanelTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("recordPanelTitle"));
		m_wBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("recordBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("recordScroll"));

		m_QueryInput = SCR_EditBoxComponent.GetEditBoxComponent("QueryEditBox", m_wRoot);
		if (m_QueryInput)
		{
			m_QueryInput.m_OnConfirm.Insert(OnQueryConfirm);
			m_QueryInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		}
		m_SearchButton = HookButton("SearchButton");
		m_RecordTab = HookButton("RecordTab");
		m_VehiclesTab = HookButton("VehiclesTab");
		m_CloseButton = HookButton("RecordsCloseButton");
		m_PersonModeButton = HookButton("PersonModeButton");
		m_VinModeButton = HookButton("VinModeButton");
		m_OwnerRecordButton = HookButton("OwnerRecordButton");
		m_wOwnerRecord = m_wRoot.FindAnyWidget("OwnerRecordButtonSizer");
		m_wSearchTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("searchPanelTitle"));
		m_wQueryLabel = TextWidget.Cast(m_wRoot.FindAnyWidget("queryGroupLabel"));
		m_wPersonModeText = TextWidget.Cast(m_wRoot.FindAnyWidget("personModeText"));
		m_wVinModeText = TextWidget.Cast(m_wRoot.FindAnyWidget("vinModeText"));
		// m_PlateModeButton = HookButton("PlateModeButton");
		// m_wPlateModeText = TextWidget.Cast(m_wRoot.FindAnyWidget("plateModeText"));
		m_wVehicleGroups = m_wRoot.FindAnyWidget("vehicleGroups");
		for (int i = 0; i < GROUP_POOL; i++)
		{
			m_aGroupItems.Insert(m_wRoot.FindAnyWidget("VehicleGroupItem" + i));
			m_aGroupButtons.Insert(HookButton("VehicleGroup" + i));
			m_aGroupTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleGroupText" + i)));
			m_aGroupBodies.Insert(RichTextWidget.Cast(m_wRoot.FindAnyWidget("vehicleGroupBody" + i)));
		}
		m_BackButton = RL_CoolButtonComponent.FindInputButton("RecordsBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);
		m_wNotice = m_wRoot.FindAnyWidget("noticeOverlay");
		m_wNoticeSeal = ImageWidget.Cast(m_wRoot.FindAnyWidget("noticeSeal"));
		m_wNoticeTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeTitle"));
		m_wNoticeBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("noticeBody"));
		m_NoticeAck = RL_CoolButtonComponent.FindInputButton("NoticeAckRoot", m_wRoot);
		if (m_NoticeAck)
			m_NoticeAck.m_OnActivated.Insert(OnAcknowledge);

		m_bGamepad = IsUsingGamepad();
		UpdateFooter();
		SetMode(MODE_PERSON);
		ShowEmpty();
		if (m_QueryInput)
			GetGame().GetWorkspace().SetFocusedWidget(m_QueryInput.GetRootWidget());
	}

	override void OnMenuClose()
	{
		array<SCR_ModularButtonComponent> buttons = {m_SearchButton, m_RecordTab, m_VehiclesTab, m_CloseButton, m_PersonModeButton, m_VinModeButton, m_OwnerRecordButton};
		// buttons.Insert(m_PlateModeButton);
		buttons.InsertAll(m_aGroupButtons);
		foreach (SCR_ModularButtonComponent button : buttons)
		{
			if (button)
				button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_QueryInput)
		{
			m_QueryInput.m_OnConfirm.Remove(OnQueryConfirm);
			m_QueryInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		}
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_NoticeAck)
			m_NoticeAck.m_OnActivated.Remove(OnAcknowledge);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;
		if (m_fCooldown > 0)
			m_fCooldown -= tDelta;
		if (m_fNoticeGrace > 0)
			m_fNoticeGrace -= tDelta;

		if (m_bWaitingRecord || m_bWaitingVehicles)
		{
			m_fWait += tDelta;
			if (m_fWait >= WAIT_TIMEOUT)
			{
				m_bWaitingRecord = false;
				m_bWaitingVehicles = false;
				ShowError("No response from the records system. Try again.");
			}
		}

		// "As of" text ages once a second.
		m_fClock += tDelta;
		if (m_fClock >= 1)
		{
			m_fClock = 0;
			UpdateAsOf();
		}

		bool gamepad = IsUsingGamepad();
		if (gamepad != m_bGamepad)
		{
			m_bGamepad = gamepad;
			UpdateFooter();
		}
		UpdateFocus();
		UpdateScroll(tDelta);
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
	// Requests
	//------------------------------------------------------------------------------------------------
	protected void Search()
	{
		if (!m_QueryInput || m_bWaitingRecord || m_bNoticeOpen)
			return;
		string query = m_QueryInput.GetValue().Trim();
		if (query.IsEmpty())
		{
			SetStatus(QueryPrompt());
			return;
		}
		if (m_iMode == MODE_VIN)
		{
			int vin;
			if (RL_MdtRecordsService.VinKey(query, vin).IsEmpty())
			{
				SetStatus("A VIN is numbers only, as the Vehicles tab shows it.");
				return;
			}
		}
		// else if (m_iMode == MODE_PLATE)
		// {
		// 	string plate;
		// 	if (RL_MdtRecordsService.PlateKey(query, plate).IsEmpty())
		// 	{
		// 		SetStatus("A plate is up to 7 letters and numbers.");
		// 		return;
		// 	}
		// }
		else if (query.Length() > RL_MdtRecordsService.QUERY_MAX)
		{
			SetStatus("That is longer than any name.");
			return;
		}
		if (m_fCooldown > 0)
		{
			int seconds = Math.Ceil(m_fCooldown);
			ShowRefusal("Wait " + seconds + " s before the next lookup.");
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;
		m_fCooldown = LOOKUP_COOLDOWN;
		m_bWaitingRecord = true;
		m_fWait = 0;
		SetStatus("Searching...");
		// m_iSearchMode = m_iMode;
		if (m_iMode == MODE_VIN)
			character.RequestMdtVinLookup(this, query);
		// else if (m_iMode == MODE_PLATE)
		// 	character.RequestMdtPlateLookup(this, query);
		else
			character.RequestMdtLookup(this, query);
	}

	//! VIN result: look the registered owner up by CID (a normal person lookup, same limits).
	protected void OpenOwnerRecord()
	{
		if (!m_bHasVin || m_iVinOwnerCid <= 0 || !m_QueryInput || m_bWaitingRecord)
			return;
		SetMode(MODE_PERSON);
		m_QueryInput.SetValue(m_iVinOwnerCid.ToString());
		if (m_fCooldown > 0)
		{
			int seconds = Math.Ceil(m_fCooldown);
			SetStatus("Owner's CID entered. Search in " + seconds + " s.");
			return;
		}
		Search();
	}

	//------------------------------------------------------------------------------------------------
	// Mode
	//------------------------------------------------------------------------------------------------
	//! MODE_PERSON (exact CID or full name) or MODE_VIN. What is on screen stays until the next result.
	protected void SetMode(int mode)
	{
		m_iMode = mode;
		SetModeColor(m_wPersonModeText, mode == MODE_PERSON);
		SetModeColor(m_wVinModeText, mode == MODE_VIN);
		// SetModeColor(m_wPlateModeText, mode == MODE_PLATE);

		string title = "PERSON LOOKUP";
		string label = "Exact CID or full name";
		string placeholder = "e.g. 41318 or John Smith";
		switch (mode)
		{
			case MODE_VIN:
			{
				title = "VEHICLE LOOKUP";
				label = "VIN";
				placeholder = "e.g. 18342";
				break;
			}
			// case MODE_PLATE:
			// {
			// 	title = "VEHICLE LOOKUP";
			// 	label = "License plate";
			// 	placeholder = "e.g. 07CD99S";
			// 	break;
			// }
		}
		SetText(m_wSearchTitle, title);
		SetText(m_wQueryLabel, label);
		if (m_QueryInput)
			m_QueryInput.SetPlaceholderText(placeholder);
		if (!m_bWaitingRecord)
			SetStatus(QueryPrompt());
	}

	//! The selected mode's label is gold.
	protected static void SetModeColor(TextWidget label, bool selected)
	{
		if (!label)
			return;
		if (selected)
			label.SetColor(Color.FromSRGBA(242, 194, 48, 255));
		else
			label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
	}

	protected string QueryPrompt()
	{
		if (m_iMode == MODE_VIN)
			return "Enter the VIN.";
		// if (m_iMode == MODE_PLATE)
		// 	return "Enter the license plate.";
		return "Enter an exact CID or full name.";
	}

	protected void RequestVehicles()
	{
		if (!m_bHasPerson || m_bHasVehicles || m_bWaitingVehicles)
			return;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;
		m_bWaitingVehicles = true;
		m_fWait = 0;
		character.RequestMdtVehicles(this);
	}

	//------------------------------------------------------------------------------------------------
	// Replies (RL_MdtRecordsCharacter)
	//------------------------------------------------------------------------------------------------
	void OnRecord(RL_EMdtLookupResult result, string record, int asOf, string message)
	{
		m_bWaitingRecord = false;
		switch (result)
		{
			case RL_EMdtLookupResult.REFUSED:
			{
				ShowRefusal(message);
				return;
			}
			case RL_EMdtLookupResult.NOT_FOUND:
			{
				ShowNoRecord();
				return;
			}
			case RL_EMdtLookupResult.FAILED:
			{
				ShowError("The records system did not answer. Try again.");
				return;
			}
			case RL_EMdtLookupResult.REDACTED:
			{
				ShowRedacted();
				return;
			}
		}

		if (!ReadRecord(record))
		{
			ShowError("The record could not be read. Try again.");
			return;
		}
		m_iRecordAsOf = asOf;
		ClearVin();
		m_bHasPerson = true;
		m_bHasVehicles = false;
		m_bWaitingVehicles = false;
		m_aVehicles.Clear();
		SetStatus("");
		RenderPerson();
		ShowTab(m_bVehiclesTab);
	}

	void OnVin(RL_EMdtLookupResult result, string vehicle, int asOf, string message)
	{
		m_bWaitingRecord = false;
		switch (result)
		{
			case RL_EMdtLookupResult.REFUSED:
			{
				ShowRefusal(message);
				return;
			}
			case RL_EMdtLookupResult.NOT_FOUND:
			{
				ShowNoVehicle();
				return;
			}
			case RL_EMdtLookupResult.FAILED:
			{
				ShowError("The records system did not answer. Try again.");
				return;
			}
			case RL_EMdtLookupResult.REDACTED:
			{
				ShowRedacted();
				return;
			}
		}

		if (!ReadVin(vehicle))
		{
			ShowError("The vehicle record could not be read. Try again.");
			return;
		}
		m_iVinAsOf = asOf;
		ShowVin();
	}

	void OnVehicles(RL_EMdtLookupResult result, string vehicles, int asOf)
	{
		m_bWaitingVehicles = false;
		if (result == RL_EMdtLookupResult.REFUSED)
		{
			if (m_bVehiclesTab)
				SetBody("VEHICLES", MUTED + "The records system is busy. Open the tab again in a few seconds." + END);
			ShowRefusal("The records system is busy. Open the Vehicles tab again in a few seconds.");
			return;
		}
		if (result != RL_EMdtLookupResult.OK || !ReadVehicles(vehicles))
		{
			if (m_bVehiclesTab)
				SetBody("VEHICLES", MUTED + "The garage records did not load. Open the tab again to retry." + END);
			ShowError("The garage records did not load. Open the Vehicles tab again to retry.");
			return;
		}
		m_iVehiclesAsOf = asOf;
		m_bHasVehicles = true;
		// A short list opens every make; a long one starts collapsed to its make headers.
		m_aOpenGroups.Clear();
		if (m_aVehicles.Count() <= COLLAPSE_OVER)
		{
			map<int, ref array<int>> groups = new map<int, ref array<int>>();
			array<int> order = {};
			GroupVehiclesByMake(groups, order);
			foreach (int group : order)
				m_aOpenGroups.Insert(group);
		}
		if (m_bVehiclesTab)
			ShowTab(true);
	}

	protected bool ReadRecord(string record)
	{
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(record))
			return false;

		string name;
		int cid;
		if (!load.ReadValue("name", name) || !load.ReadValue("cid", cid))
			return false;
		m_sName = name;
		m_iCid = cid;
		m_iCitationCount = 0;
		m_iCitationTotal = 0;
		load.ReadValue("citationCount", m_iCitationCount);
		load.ReadValue("citationTotal", m_iCitationTotal);

		m_aWarrants.Clear();
		m_aCitations.Clear();
		m_aCharges.Clear();
		load.ReadValue("warrants", m_aWarrants);
		load.ReadValue("citations", m_aCitations);
		load.ReadValue("charges", m_aCharges);
		return true;
	}

	//! {vin, cid, owner, prefab, status, plate} (backend police.rs mdt_vin_lookup).
	protected bool ReadVin(string vehicle)
	{
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(vehicle))
			return false;

		int vin;
		string prefab;
		if (!load.ReadValue("vin", vin) || vin <= 0 || !load.ReadValue("prefab", prefab))
			return false;
		m_iVin = vin;
		m_sVinPrefab = prefab;
		m_iVinOwnerCid = 0;
		m_sVinOwner = "";
		m_sVinPlate = "";
		m_iVinStatus = -1;
		load.ReadValue("cid", m_iVinOwnerCid);
		load.ReadValue("owner", m_sVinOwner);
		load.ReadValue("plate", m_sVinPlate);
		load.ReadValue("status", m_iVinStatus);
		return true;
	}

	protected bool ReadVehicles(string vehicles)
	{
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(vehicles))
			return false;
		m_iVehicleTotal = 0;
		m_aVehicles.Clear();
		load.ReadValue("total", m_iVehicleTotal);
		load.ReadValue("vehicles", m_aVehicles);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Rendering
	//------------------------------------------------------------------------------------------------
	// A restricted record (RL_MdtRecordsService): the Internal Affairs seal and notice, and nothing about the person.
	protected void ShowRedacted()
	{
		SetGroupsVisible(false);
		ClearVin();
		m_bHasPerson = false;
		m_bHasVehicles = false;
		m_bWaitingVehicles = false;
		m_bVehiclesTab = false;
		m_aVehicles.Clear();
		SetStatus("");
		SetText(m_wPersonName, "REDACTED");
		SetText(m_wPersonCid, "");
		if (m_wPersonSummary)
			m_wPersonSummary.SetText(RED + "Restricted record" + END);
		SetText(m_wAsOf, "");
		SetTabsVisible(false);

		SetBody("RECORD", MUTED + "Restricted record." + END);

		string body = RED + "THIS RECORD HAS BEEN REDACTED" + END;
		body += "\n" + RED + "YOUR COMMAND TEAM HAS BEEN NOTIFIED" + END;
		body += "\n" + RED + "USE OF INTERNAL SYSTEMS IS LOGGED AND MONITORED" + END;
		ShowNotice("LVSO_IA", "INTERNAL AFFAIRS", body);	// LVSO_IA: the Internal Affairs seal in RL_MdtService.INSIGNIA
	}

	//------------------------------------------------------------------------------------------------
	// Notice
	//------------------------------------------------------------------------------------------------
	//! seal: image name in RL_MdtService.INSIGNIA.
	protected void ShowNotice(string seal, string title, string body)
	{
		SetStatus("");
		m_sNoticeSeal = seal;
		if (m_wNoticeSeal)
			m_wNoticeSeal.LoadImageFromSet(0, RL_MdtService.INSIGNIA, seal);
		SetText(m_wNoticeTitle, title);
		if (m_wNoticeBody)
			m_wNoticeBody.SetText(body);
		if (m_wNotice)
			m_wNotice.SetVisible(true);
		m_bNoticeOpen = true;
		m_fNoticeGrace = INPUT_GRACE;
		// Acknowledge is a key-hint button and takes no focus. Nothing else may keep it either, or A (Enter) would
		// also press the button under the notice (Search again, straight into another limit notice).
		GetGame().GetWorkspace().SetFocusedWidget(null);
	}

	//! A server refusal: the server-wide caps ("busy") or this deputy's own limits.
	protected void ShowRefusal(string message)
	{
		string title = "LOOKUP LIMIT";
		if (message.Contains("busy"))
			title = "RECORDS SYSTEM BUSY";
		ShowNotice("LVSO", title, Esc(message));
	}

	protected void ShowError(string message)
	{
		ShowNotice("LVSO", "RECORDS SYSTEM ERROR", Esc(message));
	}

	protected void CloseNotice()
	{
		m_bNoticeOpen = false;
		if (m_wNotice)
			m_wNotice.SetVisible(false);
		if (m_QueryInput)
			GetGame().GetWorkspace().SetFocusedWidget(m_QueryInput.GetRootWidget());
	}

	protected void OnAcknowledge(SCR_InputButtonComponent btn)
	{
		if (!m_bNoticeOpen || m_fNoticeGrace > 0)
			return;
		CloseNotice();
	}

	// Nobody has that CID or name: clear whoever was on screen (a person or a redacted record) so it cannot be
	// mistaken for this search.
	protected void ShowNoRecord()
	{
		SetGroupsVisible(false);
		ClearVin();
		m_bHasPerson = false;
		m_bHasVehicles = false;
		m_bWaitingVehicles = false;
		m_bVehiclesTab = false;
		m_aVehicles.Clear();
		SetStatus("");
		SetText(m_wPersonName, "NO RECORD EXISTS");
		SetText(m_wPersonCid, "");
		if (m_wPersonSummary)
			m_wPersonSummary.SetText(MUTED + "No one has that exact CID or name." + END);
		SetText(m_wAsOf, "");
		SetTabsVisible(false);
		SetBody("RECORD", GOLD + "NO RECORD EXISTS" + END + "\n" + MUTED + "Search by the exact CID or the full name as written." + END);
	}

	protected void ShowEmpty()
	{
		SetGroupsVisible(false);
		ClearVin();
		SetText(m_wPersonName, "");
		SetText(m_wPersonCid, "");
		if (m_wPersonSummary)
			m_wPersonSummary.SetText("");
		SetText(m_wAsOf, "");
		SetTabsVisible(false);
		SetBody("RECORD", MUTED + "Look up a person by their exact CID or full name.\n\nThe Record tab shows active warrants, "
			+ "unpaid citations with the total owed, and their last 10 charges. The Vehicles tab lists every vehicle they own."
			+ "\n\nSwitch to VIN to look up a vehicle by its VIN and see its registered owner." + END);
	}

	// No vehicle has that VIN: clear whatever was on screen, as ShowNoRecord does.
	protected void ShowNoVehicle()
	{
		string what = "VIN";
		string hint = "Check the VIN. A vehicle gets a new VIN when it is sold.";
		// if (m_iSearchMode == MODE_PLATE)
		// {
		// 	what = "plate";
		// 	hint = "Check the plate, or search the VIN instead.";
		// }
		SetGroupsVisible(false);
		ClearVin();
		m_bHasPerson = false;
		m_bHasVehicles = false;
		m_bWaitingVehicles = false;
		m_bVehiclesTab = false;
		m_aVehicles.Clear();
		SetStatus("");
		SetText(m_wPersonName, "NO VEHICLE FOUND");
		SetText(m_wPersonCid, "");
		if (m_wPersonSummary)
			m_wPersonSummary.SetText(MUTED + "No vehicle has that " + what + "." + END);
		SetText(m_wAsOf, "");
		SetTabsVisible(false);
		SetBody("VEHICLE", GOLD + "NO VEHICLE FOUND" + END + "\n" + MUTED + hint + END);
	}

	// One vehicle and its registered owner; the person view and its tabs are cleared.
	protected void ShowVin()
	{
		SetGroupsVisible(false);
		m_bHasPerson = false;
		m_bHasVehicles = false;
		m_bWaitingVehicles = false;
		m_bVehiclesTab = false;
		m_aVehicles.Clear();
		m_bHasVin = true;
		SetStatus("");
		SetTabsVisible(false);

		SetText(m_wPersonName, VehicleName(m_sVinPrefab));
		SetText(m_wPersonCid, "VIN " + m_iVin);
		string owner = "No owner on record";
		if (m_iVinOwnerCid > 0)
			owner = "Owner: " + Esc(VinOwnerName()) + "  -  CID " + m_iVinOwnerCid;
		if (m_wPersonSummary)
			m_wPersonSummary.SetText(Esc(VinPlate()) + "  -  " + StatusLabel(m_iVinStatus) + "\n" + owner);
		if (m_wOwnerRecord)
			m_wOwnerRecord.SetVisible(m_iVinOwnerCid > 0);

		SetBody("VEHICLE", VinBody());
		UpdateAsOf();
	}

	protected string VinBody()
	{
		string body = GOLD + "REGISTERED OWNER" + END + "\n";
		if (m_iVinOwnerCid > 0)
		{
			body += Esc(VinOwnerName()) + "  -  CID " + m_iVinOwnerCid + "\n";
			body += MUTED + "Open Owner Record looks them up; it counts as a lookup." + END + "\n";
		}
		else
		{
			body += MUTED + "No owner on record" + END + "\n";
		}

		body += "\n" + GOLD + "VEHICLE" + END + "\n";
		body += Esc(VehicleName(m_sVinPrefab)) + "\n";
		int make = RL_VehicleClassification.MakeGroup(RL_VehicleClassification.GetMake(m_sVinPrefab));
		body += MUTED + "Make  " + END + RL_VehicleClassification.MakeLabel(make) + "\n";
		string kind = VehicleKind(m_sVinPrefab);
		if (!kind.IsEmpty())
			body += MUTED + "Type  " + END + kind + "\n";
		body += MUTED + "Plate  " + END + Esc(VinPlate()) + "\n";
		body += MUTED + "VIN  " + END + m_iVin + "\n";
		body += MUTED + "Status  " + END + StatusLabel(m_iVinStatus) + "\n";
		return body;
	}

	protected string VinOwnerName()
	{
		if (m_sVinOwner.IsEmpty())
			return "Unknown";
		return m_sVinOwner;
	}

	protected string VinPlate()
	{
		if (m_sVinPlate.IsEmpty())
			return "No plate";
		return m_sVinPlate;
	}

	protected void ClearVin()
	{
		m_bHasVin = false;
		m_iVinOwnerCid = 0;
		if (m_wOwnerRecord)
			m_wOwnerRecord.SetVisible(false);
	}

	protected void RenderPerson()
	{
		SetText(m_wPersonName, m_sName);
		SetText(m_wPersonCid, "CID " + m_iCid);

		string warrants = m_aWarrants.Count().ToString() + " active warrant";
		if (m_aWarrants.Count() != 1)
			warrants += "s";
		if (!m_aWarrants.IsEmpty())
			warrants = RED + warrants + END;

		string citations = m_iCitationCount.ToString() + " unpaid citation";
		if (m_iCitationCount != 1)
			citations += "s";
		if (m_iCitationCount > 0)
			citations += "  -  " + GOLD + RL_Utils.FormatMoney(m_iCitationTotal) + " owed" + END;

		if (m_wPersonSummary)
			m_wPersonSummary.SetText(warrants + "\n" + citations);
		SetTabsVisible(true);
		UpdateAsOf();
	}

	protected void ShowTab(bool vehicles)
	{
		m_bVehiclesTab = vehicles;
		UpdateAsOf();
		SetGroupsVisible(false);
		if (!m_bHasPerson)
			return;
		if (!vehicles)
		{
			SetBody("RECORD", RecordBody());
			return;
		}
		if (!m_bHasVehicles)
		{
			SetBody("VEHICLES", MUTED + "Loading vehicles..." + END);
			RequestVehicles();
			return;
		}
		SetBody("VEHICLES", VehiclesBody());
		RenderVehicleGroups();
	}

	protected string RecordBody()
	{
		string body = GOLD + "ACTIVE WARRANTS (" + m_aWarrants.Count() + ")" + END + "\n";
		if (m_aWarrants.IsEmpty())
			body += MUTED + "None" + END + "\n";
		foreach (RL_MdtRecordWarrant warrant : m_aWarrants)
		{
			body += Esc(RL_CrimeLaws.FormatWarrantCrime(warrant.crimeId)) + "\n";
			body += MUTED + "Issued by " + Esc(warrant.issuer) + "  -  " + warrant.issuedAt + END + "\n";
			string reason = warrant.details;
			int lineEnd = reason.IndexOf("\n");
			if (lineEnd >= 0)
				reason = reason.Substring(0, lineEnd);
			if (!reason.Trim().IsEmpty())
				body += Esc(reason) + "\n";
			body += "\n";
		}

		body += "\n" + GOLD + "UNPAID CITATIONS (" + m_iCitationCount + ")";
		if (m_iCitationCount > 0)
			body += "  -  " + RL_Utils.FormatMoney(m_iCitationTotal) + " owed";
		body += END + "\n";
		if (m_aCitations.IsEmpty())
			body += MUTED + "None" + END + "\n";
		foreach (RL_MdtRecordCitation citation : m_aCitations)
		{
			body += Esc(citation.charge) + "  -  " + RL_Utils.FormatMoney(citation.amount) + "  " + MUTED + citation.date + END + "\n";
		}
		if (m_iCitationCount > m_aCitations.Count())
			body += MUTED + "Newest " + m_aCitations.Count() + " of " + m_iCitationCount + " shown; the total covers all of them." + END + "\n";

		body += "\n" + GOLD + "LAST 10 CHARGES" + END + "\n";
		if (m_aCharges.IsEmpty())
			body += MUTED + "No charges on record" + END + "\n";
		foreach (RL_MdtRecordCharge charge : m_aCharges)
		{
			string sentence;
			if (charge.jail > 0)
				sentence = charge.jail.ToString() + " months";
			if (charge.fine > 0)
			{
				if (!sentence.IsEmpty())
					sentence += ", ";
				sentence += RL_Utils.FormatMoney(charge.fine);
			}
			body += Esc(charge.charge);
			if (!sentence.IsEmpty())
				body += "  -  " + sentence;
			body += "\n" + MUTED + charge.date + "  -  " + Esc(charge.officer) + END + "\n";
			if (!charge.notes.Trim().IsEmpty())
				body += MUTED + Esc(charge.notes) + END + "\n";
			body += "\n";
		}
		return body;
	}

	// Header above the make groups: the total, and how to open a group. The groups themselves are rows
	// (RenderVehicleGroups): make, category and type come from each vehicle's prefab (RL_VehicleClassification).
	protected string VehiclesBody()
	{
		string body = GOLD + "VEHICLES (" + m_iVehicleTotal + ")" + END;
		if (m_aVehicles.IsEmpty())
			return body + "\n" + MUTED + "No vehicles owned" + END;
		body += "\n" + MUTED + "Select a make to show or hide its vehicles." + END;
		if (m_iVehicleTotal > m_aVehicles.Count())
			body += "\n" + MUTED + "First " + m_aVehicles.Count() + " of " + m_iVehicleTotal + " shown." + END;
		return body;
	}

	//! One row per make, OTHER last: "+ DODGER  (52)" collapsed, "- DODGER  (52)" open with its vehicles below.
	protected void RenderVehicleGroups()
	{
		map<int, ref array<int>> groups = new map<int, ref array<int>>();
		array<int> order = {};
		GroupVehiclesByMake(groups, order);
		m_aGroupKeys.Clear();
		for (int i = 0; i < GROUP_POOL; i++)
		{
			bool used = i < order.Count();
			if (m_aGroupItems[i])
				m_aGroupItems[i].SetVisible(used);
			if (!used)
				continue;

			int group = order[i];
			m_aGroupKeys.Insert(group);
			array<int> members = groups.Get(group);
			bool open = m_aOpenGroups.Contains(group);
			string marker = "+  ";
			if (open)
				marker = "-  ";
			SetText(m_aGroupTexts[i], marker + RL_VehicleClassification.MakeLabel(group) + "   (" + members.Count() + ")");

			RichTextWidget body = m_aGroupBodies[i];
			if (!body)
				continue;
			body.SetVisible(open);
			if (!open)
				continue;
			string lines;
			foreach (int index : members)
			{
				RL_MdtVehicle vehicle = m_aVehicles[index];
				string plate = vehicle.l;
				if (plate.IsEmpty())
					plate = "No plate";
				if (!lines.IsEmpty())
					lines += "\n";
				lines += Esc(VehicleName(vehicle.p)) + "  -  " + Esc(plate) + "  -  VIN " + vehicle.v + "  -  " + StatusLabel(vehicle.s);
				string kind = VehicleKind(vehicle.p);
				if (!kind.IsEmpty())
					lines += "  " + MUTED + kind + END;
			}
			body.SetText(lines);
		}
		SetGroupsVisible(!order.IsEmpty());
	}

	protected void SetGroupsVisible(bool visible)
	{
		if (m_wVehicleGroups)
			m_wVehicleGroups.SetVisible(visible);
	}

	protected void ToggleGroup(int row)
	{
		if (row < 0 || row >= m_aGroupKeys.Count())
			return;
		int group = m_aGroupKeys[row];
		if (m_aOpenGroups.Contains(group))
			m_aOpenGroups.RemoveItem(group);
		else
			m_aOpenGroups.Insert(group);
		RenderVehicleGroups();
	}

	//! Indices into m_aVehicles per make group (RL_VehicleClassification.MakeGroup), groups sorted, OTHER last.
	protected void GroupVehiclesByMake(map<int, ref array<int>> groups, array<int> order)
	{
		for (int i = 0; i < m_aVehicles.Count(); i++)
		{
			int group = RL_VehicleClassification.MakeGroup(RL_VehicleClassification.GetMake(m_aVehicles[i].p));
			array<int> members = groups.Get(group);
			if (!members)
			{
				members = {};
				groups.Set(group, members);
				order.Insert(group);
			}
			members.Insert(i);
		}
		order.Sort();
	}

	//! "Truck", "Oversize Vehicle", "Helicopter"...: the category when set, plus the type when it is not a car.
	protected static string VehicleKind(string prefab)
	{
		RL_VehicleClassInfo info = RL_VehicleClassification.Get(prefab);
		string kind;
		if (info.m_eCategory != RL_EVehicleCategory.UNSET)
			kind = RL_VehicleClassification.CategoryLabel(info.m_eCategory);
		if (info.m_eType != RL_EVehicleType.CAR)
		{
			if (!kind.IsEmpty())
				kind += ", ";
			kind += RL_VehicleClassification.TypeLabel(info.m_eType);
		}
		return kind;
	}

	protected string VehicleName(string prefab)
	{
		string name;
		if (m_mVehicleNames.Find(prefab, name))
			return name;
		name = RL_ShopUtils.GetEntityDisplayName(prefab);
		if (name.IsEmpty())
			name = "Unknown vehicle";
		m_mVehicleNames.Set(prefab, name);
		return name;
	}

	// Garage states, as RL_GarageUI and the vehicle/chop shop code write them.
	protected static string StatusLabel(int status)
	{
		switch (status)
		{
			case 0: return "STORED";
			case 1: return GOLD + "OUT" + END;
			case 98: return RED + "IMPOUNDED" + END;
			case 99: return RED + "CHOPPED" + END;
		}
		return MUTED + "UNAVAILABLE" + END;
	}

	protected void UpdateAsOf()
	{
		if (m_wAsOf && m_bHasVin)
		{
			string vinAgo = RL_MdtService.Ago(m_iVinAsOf);
			if (vinAgo.IsEmpty())
				m_wAsOf.SetText("");
			else
				m_wAsOf.SetText("Vehicle as of " + vinAgo);
			return;
		}
		if (!m_wAsOf || !m_bHasPerson)
			return;
		int asOf = m_iRecordAsOf;
		string what = "Record";
		if (m_bVehiclesTab)
		{
			asOf = m_iVehiclesAsOf;
			what = "Vehicles";
			if (!m_bHasVehicles)
			{
				m_wAsOf.SetText("");
				return;
			}
		}
		string ago = RL_MdtService.Ago(asOf);
		if (ago.IsEmpty())
			m_wAsOf.SetText("");
		else
			m_wAsOf.SetText(what + " as of " + ago);
	}

	protected void SetBody(string title, string body)
	{
		SetText(m_wPanelTitle, title);
		if (m_wBody)
			m_wBody.SetText(body);
		if (m_wScroll)
			m_wScroll.SetSliderPos(0, 0);
	}

	protected void SetTabsVisible(bool visible)
	{
		Widget tabs = m_wRoot.FindAnyWidget("tabRow");
		if (tabs)
			tabs.SetVisible(visible);
	}

	protected void SetStatus(string text)
	{
		SetText(m_wStatus, text);
	}

	protected static void SetText(TextWidget widget, string text)
	{
		if (widget)
			widget.SetText(text);
	}

	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button || m_bNoticeOpen)
			return;
		if (button == m_CloseButton)
		{
			Close();
			return;
		}
		if (button == m_SearchButton)
		{
			Search();
			return;
		}
		if (button == m_PersonModeButton)
		{
			SetMode(MODE_PERSON);
			return;
		}
		if (button == m_VinModeButton)
		{
			SetMode(MODE_VIN);
			return;
		}
		// if (button == m_PlateModeButton)
		// {
		// 	SetMode(MODE_PLATE);
		// 	return;
		// }
		if (button == m_OwnerRecordButton)
		{
			OpenOwnerRecord();
			return;
		}
		if (button == m_RecordTab)
		{
			ShowTab(false);
			return;
		}
		int groupRow = m_aGroupButtons.Find(button);
		if (groupRow >= 0)
		{
			ToggleGroup(groupRow);
			return;
		}
		if (button == m_VehiclesTab)
			ShowTab(true);
	}

	protected void OnQueryConfirm(SCR_EditBoxComponent editBox, string text)
	{
		if (m_bNoticeOpen)
			return;
		Search();
	}

	protected void OnFieldWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	// B / Esc closes, except straight after leaving the text field.
	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (m_bNoticeOpen || m_fInputGrace > 0 || (m_QueryInput && m_QueryInput.IsInWriteMode()))
			return;
		Close();
	}

	// Right stick scrolls the record from wherever it is (the wheel, or focus moving down the vehicle groups).
	protected void UpdateScroll(float tDelta)
	{
		if (!m_wScroll)
			return;
		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;
		float x, y;
		m_wScroll.GetSliderPos(x, y);
		m_wScroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}

	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	// The notice keeps focus off the buttons under it (D-pad or mouse hover); otherwise, on a gamepad, something
	// visible is always focused (the search box).
	protected void UpdateFocus()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		Widget focused = workspace.GetFocusedWidget();
		if (m_bNoticeOpen)
		{
			if (focused)
				workspace.SetFocusedWidget(null);
			return;
		}
		if (!IsUsingGamepad())
			return;
		if ((!focused || !focused.IsVisibleInHierarchy()) && m_QueryInput)
			workspace.SetFocusedWidget(m_QueryInput.GetRootWidget());
	}

	protected void UpdateFooter()
	{
		if (!m_wFooterText)
			return;
		if (m_bGamepad)
			m_wFooterText.SetText("D-pad: move     A: type / select     RS: scroll record     B: close");
		else
			m_wFooterText.SetText("Records are kept for 10 minutes after a lookup. Enter searches, Esc closes.");
	}
}
