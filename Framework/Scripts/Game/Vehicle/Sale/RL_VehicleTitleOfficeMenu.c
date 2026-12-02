modded enum ChimeraMenuPreset
{
	RL_VehicleTitleOfficeMenu
}

//! One row of the title office: a listed vehicle in the lot, or a listed house of someone at the counter.
class RL_VehicleTitleOfficeListing
{
	bool m_bHouse;
	int m_iVehicleId;
	string m_sHouseId;
	int m_iPrice;
	int m_iOriginalPrice;
	int m_iFines;			// the seller's unpaid fines when it was listed; paid from the sale
	bool m_bSellerPresent;
	string m_sPrefab;
	string m_sPlate;
	string m_sSellerName;
	string m_sSellerId;

	//! Selection key that survives a refresh.
	string Key()
	{
		if (m_bHouse) return "H" + m_sHouseId;
		return "V" + m_iVehicleId;
	}

	string Name()
	{
		if (m_bHouse) return RL_HouseSaleRules.HouseName(m_sPrefab);
		return RL_VehicleSaleRules.VehicleName(m_sPrefab);
	}

	//! The clerk's title fee: 2% on a house, 5% on a vehicle.
	int Fee()
	{
		if (m_bHouse) return RL_HouseSaleRules.Fee(m_iPrice);
		return RL_VehicleSaleRules.Fee(m_iPrice);
	}

	int FeePercent()
	{
		if (m_bHouse) return RL_HouseSaleRules.FEE_PERCENT;
		return RL_VehicleSaleRules.FEE_PERCENT;
	}
}

//! Government clerk's title office (UI/Layouts/TitleOffice/TitleOffice.layout, Tools/UILayouts/gen_title_office.py).
//! Left: what is for sale: the listed houses of the people at the counter, then the listed vehicles in the courthouse
//! lot. Middle: the selected title or deed record (owner and whether they are at the counter, prices, the transfer).
//! Right: who can receive the offer: the people at the counter except the selected listing's owner, who stays a
//! possible buyer for everything else. Everything shown comes from the server (RpcAsk_TitleOffice) and is checked
//! again when the offer is sent (RL_VehicleSaleManager / RL_HouseSaleManager.TryCreateOffer). Sending asks for
//! confirmation with the logging warning first.
class RL_VehicleTitleOfficeMenu : ChimeraMenuBase
{
	protected static const int VEHICLE_ROWS = 12;	// gen_title_office.py VEHICLE_ROWS (houses and vehicles together)
	protected static const int BUYER_ROWS = 12;		// gen_title_office.py BUYER_ROWS
	protected static const float INPUT_GRACE = 0.35;
	protected static const float WAIT_TIMEOUT = 10.0;

	protected static const int NOTICE_NONE = 0;
	protected static const int NOTICE_INFO = 1;
	protected static const int NOTICE_CONFIRM = 2;
	protected static const int NOTICE_WAITING = 3;

	protected static RL_VehicleTitleOfficeMenu s_Open;

	protected Widget m_wRoot;
	protected TextWidget m_wClerkName;
	protected TextWidget m_wSessionNote;
	protected TextWidget m_wLotStatus;
	protected TextWidget m_wRecordName;
	protected TextWidget m_wRecordSub;
	protected TextWidget m_wSellerName;
	protected RichTextWidget m_wSellerPresence;
	protected RichTextWidget m_wPriceBody;
	protected RichTextWidget m_wTransferBody;
	protected RichTextWidget m_wChecksBody;
	protected TextWidget m_wBuyerStatus;
	protected TextWidget m_wFooterText;

	protected ref array<Widget> m_aVehicleSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aVehicleButtons = {};
	protected ref array<TextWidget> m_aVehicleTexts = {};
	protected ref array<ImageWidget> m_aVehicleBgs = {};
	protected ref array<Widget> m_aBuyerSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aBuyerButtons = {};
	protected ref array<TextWidget> m_aBuyerTexts = {};
	protected ref array<ImageWidget> m_aBuyerBgs = {};

	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_RefreshButton;
	protected SCR_InputButtonComponent m_SendButton;
	protected SCR_InputButtonComponent m_BackButton;

	protected Widget m_wNotice;
	protected TextWidget m_wNoticeTitle;
	protected RichTextWidget m_wNoticeBody;
	protected TextWidget m_wNoticeWarning;
	protected Widget m_wNoticeCancelSizer;
	protected SCR_InputButtonComponent m_NoticeAck;
	protected SCR_InputButtonComponent m_NoticeCancel;
	protected int m_iNotice;
	protected float m_fGrace;
	protected float m_fWait;

	// What the server sent, and what is selected (by listing key and character ID, so a refresh keeps the selection).
	protected ref array<ref RL_VehicleTitleOfficeListing> m_aVehicles = {};
	protected ref array<string> m_aPeopleIds = {};
	protected ref array<string> m_aPeopleNames = {};
	protected ref array<int> m_aBuyerIndex = {};	// buyer row -> index in m_aPeopleIds
	protected int m_iSelectedVehicle = -1;
	protected string m_sSelectedKey;
	protected string m_sSelectedBuyerId;
	protected Widget m_wLastFocus;
	protected ScrollLayoutWidget m_wLotScroll;
	protected ScrollLayoutWidget m_wBuyerScroll;

	//------------------------------------------------------------------------------------------------
	//! Opens the office, or refreshes it when it is already open.
	static void ShowOffice(array<int> vehicleInts, array<string> vehicleTexts, array<int> houseInts, array<string> houseTexts, array<string> peopleIds, array<string> peopleNames)
	{
		RL_VehicleTitleOfficeMenu menu = s_Open;
		if (!menu)
			menu = RL_VehicleTitleOfficeMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_VehicleTitleOfficeMenu));
		if (menu)
			menu.SetData(vehicleInts, vehicleTexts, houseInts, houseTexts, peopleIds, peopleNames);
	}

	//! A result or refusal from the server; false when the office isn't open (the caller notifies instead).
	static bool ShowServerNotice(bool ok, string title, string message)
	{
		if (!s_Open) return false;
		s_Open.OnServerNotice(ok, title, message);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		s_Open = this;
		m_wRoot = GetRootWidget();
		m_wClerkName = TextWidget.Cast(m_wRoot.FindAnyWidget("clerkName"));
		m_wSessionNote = TextWidget.Cast(m_wRoot.FindAnyWidget("sessionNote"));
		m_wLotStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("lotStatus"));
		m_wRecordName = TextWidget.Cast(m_wRoot.FindAnyWidget("recordName"));
		m_wRecordSub = TextWidget.Cast(m_wRoot.FindAnyWidget("recordSub"));
		m_wSellerName = TextWidget.Cast(m_wRoot.FindAnyWidget("sellerName"));
		m_wSellerPresence = RichTextWidget.Cast(m_wRoot.FindAnyWidget("sellerPresence"));
		m_wPriceBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("priceBody"));
		m_wTransferBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("transferBody"));
		m_wChecksBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("checksBody"));
		m_wBuyerStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("buyerStatus"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wLotScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("lotListScroll"));
		m_wBuyerScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("buyerListScroll"));

		for (int i = 0; i < VEHICLE_ROWS; i++)
		{
			m_aVehicleSizers.Insert(m_wRoot.FindAnyWidget("VehicleRow" + i + "Sizer"));
			m_aVehicleButtons.Insert(HookButton("VehicleRow" + i));
			m_aVehicleTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleRowText" + i)));
			m_aVehicleBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("VehicleRow" + i + "Bg")));
		}
		for (int i = 0; i < BUYER_ROWS; i++)
		{
			m_aBuyerSizers.Insert(m_wRoot.FindAnyWidget("BuyerRow" + i + "Sizer"));
			m_aBuyerButtons.Insert(HookButton("BuyerRow" + i));
			m_aBuyerTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("buyerRowText" + i)));
			m_aBuyerBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("BuyerRow" + i + "Bg")));
		}

		m_CloseButton = HookButton("OfficeCloseButton");
		m_RefreshButton = RL_CoolButtonComponent.FindInputButton("RefreshRoot", m_wRoot);
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Insert(OnRefresh);
		m_SendButton = RL_CoolButtonComponent.FindInputButton("SendRoot", m_wRoot);
		if (m_SendButton) m_SendButton.m_OnActivated.Insert(OnSend);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("OfficeBackRoot", m_wRoot);
		if (m_BackButton) m_BackButton.m_OnActivated.Insert(OnBack);

		m_wNotice = m_wRoot.FindAnyWidget("noticeOverlay");
		m_wNoticeTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeTitle"));
		m_wNoticeBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("noticeBody"));
		m_wNoticeWarning = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeWarning"));
		m_wNoticeCancelSizer = m_wRoot.FindAnyWidget("noticeCancelSizer");
		m_NoticeAck = RL_CoolButtonComponent.FindInputButton("NoticeAckRoot", m_wRoot);
		if (m_NoticeAck) m_NoticeAck.m_OnActivated.Insert(OnNoticeAck);
		m_NoticeCancel = RL_CoolButtonComponent.FindInputButton("NoticeCancelRoot", m_wRoot);
		if (m_NoticeCancel) m_NoticeCancel.m_OnActivated.Insert(OnBack);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			SetText(m_wClerkName, "TITLE CLERK  " + Upper(character.GetCharacterName()));
			SetText(m_wSessionNote, "SESSION RECORDED  -  CID " + character.GetCharacterId());
		}
		SetText(m_wFooterText, "Select a vehicle or house, check the seller is at the counter, select the buyer, then Send offer (Y on a controller).   Esc / B closes.");
		Render();
		FocusDefault();
	}

	override void OnMenuClose()
	{
		array<SCR_ModularButtonComponent> buttons = {m_CloseButton};
		buttons.InsertAll(m_aVehicleButtons);
		buttons.InsertAll(m_aBuyerButtons);
		foreach (SCR_ModularButtonComponent button : buttons)
		{
			if (button) button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Remove(OnRefresh);
		if (m_SendButton) m_SendButton.m_OnActivated.Remove(OnSend);
		if (m_BackButton) m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_NoticeAck) m_NoticeAck.m_OnActivated.Remove(OnNoticeAck);
		if (m_NoticeCancel) m_NoticeCancel.m_OnActivated.Remove(OnBack);
		if (s_Open == this) s_Open = null;
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fGrace > 0) m_fGrace -= tDelta;

		if (m_iNotice == NOTICE_WAITING)
		{
			m_fWait += tDelta;
			if (m_fWait >= WAIT_TIMEOUT)
				ShowNotice(NOTICE_INFO, "NO RESPONSE", Muted() + "The title system did not answer. Refresh to see whether the offer went out." + End(), string.Empty);
			return;
		}
		if (m_iNotice != NOTICE_NONE) return;

		FollowFocus();
		UpdateFocus();
	}

	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button) return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp) comp.m_OnClicked.Insert(OnButtonClicked);
		return comp;
	}

	//------------------------------------------------------------------------------------------------
	// Data
	//------------------------------------------------------------------------------------------------
	protected void SetData(array<int> vehicleInts, array<string> vehicleTexts, array<int> houseInts, array<string> houseTexts, array<string> peopleIds, array<string> peopleNames)
	{
		m_aVehicles.Clear();
		m_aPeopleIds.Clear();
		m_aPeopleNames.Clear();

		// Houses first: their sellers are at the counter now.
		int houses = 0;
		if (houseInts && houseTexts)
		{
			houses = houseInts.Count() / 3;
			if (houseTexts.Count() / 4 < houses) houses = houseTexts.Count() / 4;
		}
		for (int i = 0; i < houses && m_aVehicles.Count() < VEHICLE_ROWS; i++)
		{
			RL_VehicleTitleOfficeListing house = new RL_VehicleTitleOfficeListing();
			house.m_bHouse = true;
			house.m_iPrice = houseInts[i * 3];
			house.m_iOriginalPrice = houseInts[i * 3 + 1];
			house.m_iFines = houseInts[i * 3 + 2];
			house.m_bSellerPresent = true;
			house.m_sHouseId = houseTexts[i * 4];
			house.m_sPrefab = houseTexts[i * 4 + 1];
			house.m_sSellerName = houseTexts[i * 4 + 2];
			house.m_sSellerId = houseTexts[i * 4 + 3];
			m_aVehicles.Insert(house);
		}

		int count = 0;
		if (vehicleInts && vehicleTexts)
		{
			count = vehicleInts.Count() / 5;
			if (vehicleTexts.Count() / 4 < count) count = vehicleTexts.Count() / 4;
		}
		for (int i = 0; i < count && m_aVehicles.Count() < VEHICLE_ROWS; i++)
		{
			RL_VehicleTitleOfficeListing vehicle = new RL_VehicleTitleOfficeListing();
			vehicle.m_iVehicleId = vehicleInts[i * 5];
			vehicle.m_iPrice = vehicleInts[i * 5 + 1];
			vehicle.m_iOriginalPrice = vehicleInts[i * 5 + 2];
			vehicle.m_bSellerPresent = vehicleInts[i * 5 + 3] == 1;
			vehicle.m_iFines = vehicleInts[i * 5 + 4];
			vehicle.m_sPrefab = vehicleTexts[i * 4];
			vehicle.m_sPlate = vehicleTexts[i * 4 + 1];
			vehicle.m_sSellerName = vehicleTexts[i * 4 + 2];
			vehicle.m_sSellerId = vehicleTexts[i * 4 + 3];
			m_aVehicles.Insert(vehicle);
		}

		if (peopleIds && peopleNames)
		{
			for (int i = 0; i < peopleIds.Count() && i < peopleNames.Count(); i++)
			{
				m_aPeopleIds.Insert(peopleIds[i]);
				m_aPeopleNames.Insert(peopleNames[i]);
			}
		}

		// Keep the selected listing across a refresh; otherwise the first one.
		m_iSelectedVehicle = -1;
		foreach (int index, RL_VehicleTitleOfficeListing listing : m_aVehicles)
		{
			if (listing.Key() == m_sSelectedKey) m_iSelectedVehicle = index;
		}
		if (m_iSelectedVehicle < 0 && !m_aVehicles.IsEmpty()) m_iSelectedVehicle = 0;
		m_sSelectedKey = string.Empty;
		if (m_iSelectedVehicle >= 0) m_sSelectedKey = m_aVehicles[m_iSelectedVehicle].Key();

		Render();
	}

	protected RL_VehicleTitleOfficeListing SelectedVehicle()
	{
		if (m_iSelectedVehicle < 0 || m_iSelectedVehicle >= m_aVehicles.Count()) return null;
		return m_aVehicles[m_iSelectedVehicle];
	}

	//! Character ID of the selected buyer, or empty (also when they left the counter list).
	protected string SelectedBuyer()
	{
		foreach (int peopleIndex : m_aBuyerIndex)
		{
			if (m_aPeopleIds[peopleIndex] == m_sSelectedBuyerId) return m_sSelectedBuyerId;
		}
		return string.Empty;
	}

	protected string BuyerName(string characterId)
	{
		int index = m_aPeopleIds.Find(characterId);
		if (index < 0) return characterId;
		return m_aPeopleNames[index];
	}

	//------------------------------------------------------------------------------------------------
	// Rendering
	//------------------------------------------------------------------------------------------------
	protected void Render()
	{
		RenderVehicles();
		RenderRecord();
		RenderBuyers();
		RenderSend();
		LinkNavigation();
	}

	protected void RenderVehicles()
	{
		for (int i = 0; i < VEHICLE_ROWS; i++)
		{
			bool used = i < m_aVehicles.Count();
			if (m_aVehicleSizers[i]) m_aVehicleSizers[i].SetVisible(used);
			if (!used) continue;

			RL_VehicleTitleOfficeListing listing = m_aVehicles[i];
			string line;
			if (listing.m_bHouse)
				line = "House   " + listing.Name() + "   " + RL_Utils.FormatMoney(listing.m_iPrice);
			else
				line = listing.Name() + "   " + Plate(listing.m_sPlate) + "   " + RL_Utils.FormatMoney(listing.m_iPrice);
			SetRow(m_aVehicleTexts[i], m_aVehicleBgs[i], line, i == m_iSelectedVehicle);
		}

		int houses = 0;
		foreach (RL_VehicleTitleOfficeListing listing : m_aVehicles)
		{
			if (listing.m_bHouse) houses++;
		}
		int vehicles = m_aVehicles.Count() - houses;

		if (m_aVehicles.IsEmpty())
			SetText(m_wLotStatus, "Nothing is listed for sale. Owners list a vehicle with \"Place for sale\" and park it in the courthouse lot, or list a house at its key rack and come to the counter.");
		else
			SetText(m_wLotStatus, Count(vehicles, "listed vehicle", "listed vehicles") + " in the courthouse lot, " + Count(houses, "listed house", "listed houses") + " of people at the counter.");
	}

	protected static string Count(int count, string one, string many)
	{
		if (count == 1) return "1 " + one;
		return count.ToString() + " " + many;
	}

	protected void RenderRecord()
	{
		RL_VehicleTitleOfficeListing vehicle = SelectedVehicle();
		if (!vehicle)
		{
			SetText(m_wRecordName, "NOTHING SELECTED");
			SetText(m_wRecordSub, "");
			SetText(m_wSellerName, "");
			SetRich(m_wSellerPresence, "");
			SetRich(m_wPriceBody, Muted() + "Select a vehicle or house that is for sale." + End());
			SetRich(m_wTransferBody, "");
			SetRich(m_wChecksBody, "");
			return;
		}

		SetText(m_wRecordName, Upper(vehicle.Name()));
		if (vehicle.m_bHouse)
			SetText(m_wRecordSub, RL_HouseSaleRules.DeedText(vehicle.m_sHouseId));
		else
			SetText(m_wRecordSub, "Title no. " + vehicle.m_iVehicleId + "     Plate " + Plate(vehicle.m_sPlate));
		SetText(m_wSellerName, vehicle.m_sSellerName + "   (CID " + vehicle.m_sSellerId + ")");
		if (vehicle.m_bSellerPresent)
			SetRich(m_wSellerPresence, Green() + "AT THE COUNTER" + End());
		else
			SetRich(m_wSellerPresence, Red() + "NOT AT THE COUNTER" + End() + "\n" + Muted() + "The seller must stand at the counter to sell." + End());

		int fee = vehicle.Fee();
		string prices = "Purchase price   " + RL_Utils.FormatMoney(vehicle.m_iOriginalPrice) + "\n";
		prices += "Lowest allowed (45%)   " + RL_Utils.FormatMoney(RL_VehicleSaleRules.MinPrice(vehicle.m_iOriginalPrice)) + "\n";
		prices += "Asking price   " + Gold() + RL_Utils.FormatMoney(vehicle.m_iPrice) + End();
		SetRich(m_wPriceBody, prices);

		string transfer = "Buyer pays   " + Gold() + RL_Utils.FormatMoney(vehicle.m_iPrice) + End() + "\n";
		transfer += "Title fee to you (" + vehicle.FeePercent() + "%)   " + RL_Utils.FormatMoney(fee) + "\n";
		if (vehicle.m_iFines > 0)
		{
			transfer += "Seller's unpaid fines   " + Red() + RL_Utils.FormatMoney(vehicle.m_iFines) + End() + "   paid from the sale\n";
			transfer += "Seller receives   " + RL_Utils.FormatMoney(vehicle.m_iPrice - fee - vehicle.m_iFines);
		}
		else
		{
			transfer += "Seller's unpaid fines   none at listing\n";
			transfer += "Seller receives   " + RL_Utils.FormatMoney(vehicle.m_iPrice - fee);
		}
		SetRich(m_wTransferBody, transfer);

		string checks;
		if (vehicle.m_bHouse)
		{
			checks = "- Registered owner and purchase price: checked when it was listed\n";
			checks += "- The buyer can't already own a house\n";
			checks += "- The seller and the buyer must both be at the counter when you send the offer and when it is accepted\n";
			checks += "- The house's upgrades go to the buyer; the seller's placed furniture is removed and their storage stays with them";
		}
		else
		{
			checks = "- Public dealership vehicle: checked when it was listed\n";
			checks += "- Faction, donator, admin and starter vehicles are refused\n";
			checks += "- The seller and the buyer must both be at the counter when you send the offer and when it is accepted\n";
			checks += "- The buyer gets a new title number and new keys; old keys stop working";
		}
		SetRich(m_wChecksBody, Muted() + checks + End());
	}

	//! The people at the counter, without the selected listing's owner (they can buy anything else).
	protected void RenderBuyers()
	{
		RL_VehicleTitleOfficeListing vehicle = SelectedVehicle();
		m_aBuyerIndex.Clear();
		if (vehicle)
		{
			for (int i = 0; i < m_aPeopleIds.Count(); i++)
			{
				if (m_aPeopleIds[i] == vehicle.m_sSellerId) continue;
				m_aBuyerIndex.Insert(i);
			}
		}

		string selected = SelectedBuyer();
		for (int i = 0; i < BUYER_ROWS; i++)
		{
			bool used = i < m_aBuyerIndex.Count();
			if (m_aBuyerSizers[i]) m_aBuyerSizers[i].SetVisible(used);
			if (!used) continue;

			int peopleIndex = m_aBuyerIndex[i];
			string id = m_aPeopleIds[peopleIndex];
			SetRow(m_aBuyerTexts[i], m_aBuyerBgs[i], m_aPeopleNames[peopleIndex] + "   (CID " + id + ")", id == selected);
		}

		if (!vehicle)
			SetText(m_wBuyerStatus, "");
		else if (m_aBuyerIndex.IsEmpty())
			SetText(m_wBuyerStatus, "Nobody else is at the counter. Ask the buyer to stand at the counter, then Refresh.");
		else if (selected.IsEmpty())
			SetText(m_wBuyerStatus, "Select who receives the offer.");
		else
			SetText(m_wBuyerStatus, "");
	}

	protected void RenderSend()
	{
		if (!m_SendButton) return;
		RL_VehicleTitleOfficeListing vehicle = SelectedVehicle();
		m_SendButton.SetEnabled(vehicle && vehicle.m_bSellerPresent && !SelectedBuyer().IsEmpty());
	}

	protected void SetRow(TextWidget label, ImageWidget background, string line, bool selected)
	{
		if (label)
		{
			label.SetText(Esc(line));
			if (selected)
				label.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			else
				label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
		}
		if (background)
		{
			if (selected)
				background.SetColor(Color.FromSRGBA(28, 51, 82, 255));
			else
				background.SetColor(Color.FromSRGBA(5, 14, 25, 255));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Notice
	//------------------------------------------------------------------------------------------------
	protected void ShowNotice(int kind, string title, string body, string warning)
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
			if (kind == NOTICE_CONFIRM)
				m_NoticeAck.SetLabel("Confirm and send");
			else
				m_NoticeAck.SetLabel("Acknowledge");
			m_NoticeAck.SetEnabled(kind != NOTICE_WAITING);
		}
		if (m_wNotice) m_wNotice.SetVisible(true);
		GetGame().GetWorkspace().SetFocusedWidget(null);
	}

	protected void CloseNotice()
	{
		m_iNotice = NOTICE_NONE;
		m_fGrace = INPUT_GRACE;
		if (m_wNotice) m_wNotice.SetVisible(false);
		m_wLastFocus = null;
		FocusDefault();
	}

	protected void OnServerNotice(bool ok, string title, string message)
	{
		string body = Esc(message);
		if (!ok) body = Red() + body + End();
		ShowNotice(NOTICE_INFO, title, body, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button || m_iNotice != NOTICE_NONE || m_fGrace > 0) return;
		if (button == m_CloseButton)
		{
			Close();
			return;
		}

		int row = m_aVehicleButtons.Find(button);
		if (row >= 0 && row < m_aVehicles.Count())
		{
			SelectVehicle(row);
			// Gamepad: A on a listing goes on to the buyers.
			if (IsUsingGamepad()) FocusWidget(SelectedBuyerRow());
			return;
		}

		row = m_aBuyerButtons.Find(button);
		if (row >= 0 && row < m_aBuyerIndex.Count())
		{
			m_sSelectedBuyerId = m_aPeopleIds[m_aBuyerIndex[row]];
			Render();
		}
	}

	protected void OnRefresh(SCR_InputButtonComponent button)
	{
		if (m_iNotice != NOTICE_NONE || m_fGrace > 0) return;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.RequestTitleOffice();
	}

	protected void OnSend(SCR_InputButtonComponent button)
	{
		if (m_iNotice != NOTICE_NONE || m_fGrace > 0) return;
		RL_VehicleTitleOfficeListing vehicle = SelectedVehicle();
		string buyer = SelectedBuyer();
		if (!vehicle || buyer.IsEmpty() || !vehicle.m_bSellerPresent || buyer == vehicle.m_sSellerId) return;

		int fee = vehicle.Fee();
		string body;
		if (vehicle.m_bHouse)
			body = Gold() + Esc(vehicle.Name()) + End() + "   " + Esc(RL_HouseSaleRules.DeedText(vehicle.m_sHouseId)) + "\n\n";
		else
			body = Gold() + Esc(vehicle.Name()) + End() + "   Title no. " + vehicle.m_iVehicleId + "   Plate " + Esc(Plate(vehicle.m_sPlate)) + "\n\n";
		body += "Seller   " + Esc(vehicle.m_sSellerName) + "  (CID " + vehicle.m_sSellerId + ")\n";
		body += "Buyer   " + Esc(BuyerName(buyer)) + "  (CID " + buyer + ")\n\n";
		body += "Buyer pays " + RL_Utils.FormatMoney(vehicle.m_iPrice) + "   -   title fee to you " + RL_Utils.FormatMoney(fee) + "   -   seller receives " + RL_Utils.FormatMoney(vehicle.m_iPrice - fee - vehicle.m_iFines);
		if (vehicle.m_iFines > 0) body += "\nThe seller's unpaid fines (" + RL_Utils.FormatMoney(vehicle.m_iFines) + " at listing) are paid from the sale; the transfer checks them again.";

		string warning = "This offer and its outcome are recorded under your character ID together with the seller's and the buyer's, the vehicle or house, the amounts and the time.";
		if (vehicle.m_bHouse)
			ShowNotice(NOTICE_CONFIRM, "CONFIRM DEED TRANSFER OFFER", body, warning);
		else
			ShowNotice(NOTICE_CONFIRM, "CONFIRM TITLE TRANSFER OFFER", body, warning);
	}

	protected void OnNoticeAck(SCR_InputButtonComponent button)
	{
		if (m_iNotice == NOTICE_NONE || m_iNotice == NOTICE_WAITING || m_fGrace > 0) return;

		if (m_iNotice == NOTICE_CONFIRM)
		{
			RL_VehicleTitleOfficeListing vehicle = SelectedVehicle();
			string buyer = SelectedBuyer();
			SCR_ChimeraCharacter clerk = RL_Utils.GetLocalCharacter();
			if (!vehicle || buyer.IsEmpty() || !clerk)
			{
				CloseNotice();
				return;
			}
			if (vehicle.m_bHouse)
				clerk.OfferHouseSale(vehicle.m_sHouseId, buyer);
			else
				clerk.OfferVehicleSale(vehicle.m_iVehicleId, buyer);
			ShowNotice(NOTICE_WAITING, "SENDING OFFER", Muted() + "Waiting for the title system..." + End(), string.Empty);
			return;
		}

		// After a result the list has changed (a sent offer takes the listing off it): fetch it again.
		CloseNotice();
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.RequestTitleOffice();
	}

	//! Esc / Close / Cancel: cancels a confirmation, dismisses a result, otherwise closes the office. Both Esc buttons
	//! fire on one key press; the grace keeps the second from closing the office right after the notice.
	protected void OnBack(SCR_InputButtonComponent button)
	{
		if (m_fGrace > 0 || m_iNotice == NOTICE_WAITING) return;
		if (m_iNotice != NOTICE_NONE)
		{
			CloseNotice();
			return;
		}
		Close();
	}

	protected void SelectVehicle(int row)
	{
		if (row < 0 || row >= m_aVehicles.Count()) return;
		m_iSelectedVehicle = row;
		m_sSelectedKey = m_aVehicles[row].Key();
		Render();
	}

	//------------------------------------------------------------------------------------------------
	// Gamepad: listings on the left, buyers on the right; focusing a row selects it, Y sends
	//------------------------------------------------------------------------------------------------
	protected static bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	protected static Widget Root(SCR_ModularButtonComponent button)
	{
		if (!button) return null;
		return button.GetRootWidget();
	}

	protected static void FocusWidget(Widget widget)
	{
		if (widget) GetGame().GetWorkspace().SetFocusedWidget(widget);
	}

	protected Widget SelectedVehicleRow()
	{
		if (m_iSelectedVehicle >= 0 && m_iSelectedVehicle < m_aVehicles.Count() && m_iSelectedVehicle < VEHICLE_ROWS) return Root(m_aVehicleButtons[m_iSelectedVehicle]);
		if (!m_aVehicles.IsEmpty()) return Root(m_aVehicleButtons[0]);
		return null;
	}

	protected Widget SelectedBuyerRow()
	{
		string selected = SelectedBuyer();
		for (int i = 0; i < m_aBuyerIndex.Count() && i < BUYER_ROWS; i++)
		{
			if (m_aPeopleIds[m_aBuyerIndex[i]] == selected) return Root(m_aBuyerButtons[i]);
		}
		if (!m_aBuyerIndex.IsEmpty()) return Root(m_aBuyerButtons[0]);
		return null;
	}

	//! Explicit D-pad links: up and down within a list (stop at the ends), right from a listing to the buyers and left
	//! back again, so automatic navigation never lands on a hidden row or a footer button.
	protected void LinkNavigation()
	{
		int vehicles = Math.Min(m_aVehicles.Count(), VEHICLE_ROWS);
		int buyers = Math.Min(m_aBuyerIndex.Count(), BUYER_ROWS);
		Widget vehicleTarget = SelectedVehicleRow();
		Widget buyerTarget = SelectedBuyerRow();
		for (int i = 0; i < vehicles; i++)
		{
			Widget up, down;
			if (i > 0) up = Root(m_aVehicleButtons[i - 1]);
			if (i + 1 < vehicles) down = Root(m_aVehicleButtons[i + 1]);
			LinkAll(Root(m_aVehicleButtons[i]), up, down, null, buyerTarget);
		}
		for (int i = 0; i < buyers; i++)
		{
			Widget above, below;
			if (i > 0) above = Root(m_aBuyerButtons[i - 1]);
			if (i + 1 < buyers) below = Root(m_aBuyerButtons[i + 1]);
			LinkAll(Root(m_aBuyerButtons[i]), above, below, vehicleTarget, null);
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
		if (target) widget.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, target.GetName());
		else widget.SetNavigation(direction, WidgetNavigationRuleType.STOP, "");
	}

	//! The selected listing, or nothing when the office is empty (A must not press a hidden row)
	protected void FocusDefault()
	{
		if (!IsUsingGamepad() || m_iNotice != NOTICE_NONE) return;
		GetGame().GetWorkspace().SetFocusedWidget(SelectedVehicleRow());
	}

	protected void UpdateFocus()
	{
		if (!IsUsingGamepad()) return;
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (focused && focused.IsVisibleInHierarchy() && focused.IsEnabled()) return;
		if (!focused && m_aVehicles.IsEmpty()) return;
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
			RL_MarketplaceVisuals.ScrollIntoView(m_wLotScroll, m_aVehicleSizers[i]);
			return;
		}
		for (int j = 0; j < m_aBuyerIndex.Count() && j < BUYER_ROWS; j++)
		{
			if (Root(m_aBuyerButtons[j]) != focused) continue;
			string id = m_aPeopleIds[m_aBuyerIndex[j]];
			if (id != m_sSelectedBuyerId)
			{
				m_sSelectedBuyerId = id;
				Render();
			}
			RL_MarketplaceVisuals.ScrollIntoView(m_wBuyerScroll, m_aBuyerSizers[j]);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Text
	//------------------------------------------------------------------------------------------------
	protected static string Gold() { return "<color rgba=\"242,194,48,255\">"; }
	protected static string Muted() { return "<color rgba=\"150,165,185,255\">"; }
	protected static string Red() { return "<color rgba=\"255,110,100,255\">"; }
	protected static string Green() { return "<color rgba=\"110,210,120,255\">"; }
	protected static string End() { return "</color>"; }

	protected static string Plate(string plate)
	{
		if (plate.IsEmpty()) return "no plate";
		return plate;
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
