modded enum ChimeraMenuPreset
{
	RL_VehicleSaleOfferMenu
}

//! The buyer's title or deed transfer offer (UI/Layouts/TitleOffice/TitleTransferOffer.layout, Tools/UILayouts/gen_title_office.py).
//! Shows the vehicle or house, the seller, the clerk and the terms with the recording notice. Accept sends the price it
//! showed, so the server refuses if the terms differ. Decline, Esc, the X and any other close decline the offer, which
//! releases the seller's vehicle or house at once; the server also expires unanswered offers. Vehicle and house offers
//! share one numbering, and a buyer has at most one of either at a time.
class RL_VehicleSaleOfferMenu : ChimeraMenuBase
{
	//! Accept is ignored this long after the offer appears, so a key held from before can't accept it unseen.
	protected static const float ACCEPT_GRACE = 1.0;

	protected static RL_VehicleSaleOfferMenu s_Open;

	protected Widget m_wRoot;
	protected TextWidget m_wOfferNumber;
	protected TextWidget m_wOfferExpiry;
	protected TextWidget m_wPanelTitle;
	protected TextWidget m_wVehicleName;
	protected TextWidget m_wVehiclePlate;
	protected TextWidget m_wSellerName;
	protected TextWidget m_wClerkName;
	protected RichTextWidget m_wTermsBody;
	protected TextWidget m_wKeysNote;
	protected TextWidget m_wFooterText;
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_AcceptButton;
	protected SCR_InputButtonComponent m_DeclineButton;

	protected int m_iOfferId;
	protected bool m_bHouse;
	protected int m_iPrice;
	protected float m_fRemaining;
	protected float m_fGrace;
	protected int m_iShownSeconds = -1;
	protected bool m_bAnswered;

	//------------------------------------------------------------------------------------------------
	static void ShowOffer(int offerId, string sellerName, string prefab, string plate, int price, int fee, string clerkName, int expiresInSeconds)
	{
		RL_VehicleSaleOfferMenu menu = s_Open;
		if (!menu)
			menu = RL_VehicleSaleOfferMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_VehicleSaleOfferMenu));
		if (menu)
		{
			menu.SetOffer(offerId, sellerName, price, fee, RL_VehicleSaleRules.FEE_PERCENT, clerkName, expiresInSeconds);
			menu.SetVehicleTexts(prefab, plate);
		}
	}

	//! A house offer: the same screen with the deed in place of the plate.
	static void ShowHouseOffer(int offerId, string sellerName, string prefab, string houseId, int price, int fee, string clerkName, int expiresInSeconds)
	{
		RL_VehicleSaleOfferMenu menu = s_Open;
		if (!menu)
			menu = RL_VehicleSaleOfferMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_VehicleSaleOfferMenu));
		if (menu)
		{
			menu.SetOffer(offerId, sellerName, price, fee, RL_HouseSaleRules.FEE_PERCENT, clerkName, expiresInSeconds);
			menu.SetHouseTexts(prefab, houseId);
		}
	}

	//! The server ended the offer (expired, a party left, the vehicle moved): close without answering.
	static void CloseOffer(int offerId)
	{
		if (!s_Open || s_Open.m_iOfferId != offerId) return;
		s_Open.m_bAnswered = true;
		s_Open.Close();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		s_Open = this;
		m_wRoot = GetRootWidget();
		m_wOfferNumber = TextWidget.Cast(m_wRoot.FindAnyWidget("offerNumber"));
		m_wOfferExpiry = TextWidget.Cast(m_wRoot.FindAnyWidget("offerExpiry"));
		m_wPanelTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("vehiclePanelTitle"));
		m_wVehicleName = TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleName"));
		m_wVehiclePlate = TextWidget.Cast(m_wRoot.FindAnyWidget("vehiclePlate"));
		m_wSellerName = TextWidget.Cast(m_wRoot.FindAnyWidget("sellerName"));
		m_wClerkName = TextWidget.Cast(m_wRoot.FindAnyWidget("clerkName"));
		m_wTermsBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("termsBody"));
		m_wKeysNote = TextWidget.Cast(m_wRoot.FindAnyWidget("keysNote"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));

		ButtonWidget close = ButtonWidget.Cast(m_wRoot.FindAnyWidget("OfferCloseButton"));
		if (close) m_CloseButton = SCR_ModularButtonComponent.FindComponent(close);
		if (m_CloseButton) m_CloseButton.m_OnClicked.Insert(OnCloseClicked);
		m_AcceptButton = RL_CoolButtonComponent.FindInputButton("AcceptRoot", m_wRoot);
		if (m_AcceptButton) m_AcceptButton.m_OnActivated.Insert(OnAccept);
		m_DeclineButton = RL_CoolButtonComponent.FindInputButton("DeclineRoot", m_wRoot);
		if (m_DeclineButton) m_DeclineButton.m_OnActivated.Insert(OnDecline);

		if (m_wFooterText) m_wFooterText.SetText("Read the terms before you accept.   Enter accepts, Esc declines.");
	}

	override void OnMenuClose()
	{
		if (m_CloseButton) m_CloseButton.m_OnClicked.Remove(OnCloseClicked);
		if (m_AcceptButton) m_AcceptButton.m_OnActivated.Remove(OnAccept);
		if (m_DeclineButton) m_DeclineButton.m_OnActivated.Remove(OnDecline);

		// Closed any other way (another menu, death): decline, so the seller's vehicle or house doesn't stay locked.
		if (!m_bAnswered) Answer(false);
		if (s_Open == this) s_Open = null;
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fGrace > 0) m_fGrace -= tDelta;
		if (m_bAnswered) return;

		m_fRemaining -= tDelta;
		if (m_fRemaining <= 0)
		{
			// The server expires it too; nothing to send.
			m_bAnswered = true;
			Close();
			return;
		}
		UpdateExpiry();
	}

	//------------------------------------------------------------------------------------------------
	//! The terms both kinds of offer share; SetVehicleTexts or SetHouseTexts fill in what is sold.
	protected void SetOffer(int offerId, string sellerName, int price, int fee, int feePercent, string clerkName, int expiresInSeconds)
	{
		m_iOfferId = offerId;
		m_iPrice = price;
		m_fRemaining = expiresInSeconds;
		m_fGrace = ACCEPT_GRACE;
		m_bAnswered = false;
		m_iShownSeconds = -1;

		SetText(m_wOfferNumber, "OFFER NO. " + offerId);
		SetText(m_wSellerName, sellerName);
		SetText(m_wClerkName, clerkName);

		string gold = "<color rgba=\"242,194,48,255\">";
		string muted = "<color rgba=\"150,165,185,255\">";
		string end = "</color>";
		string terms = "Price   " + gold + RL_Utils.FormatMoney(price) + end + "\n";
		terms += "You pay from your bank   " + RL_Utils.FormatMoney(price) + "\n";
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			int after = character.GetBank() - price;
			if (after < 0)
				terms += "<color rgba=\"255,110,100,255\">Your bank has " + RL_Utils.FormatMoney(character.GetBank()) + ": not enough to pay</color>\n";
			else
				terms += muted + "Your bank after the sale   " + RL_Utils.FormatMoney(after) + end + "\n";
		}
		terms += "\nTitle fee (" + feePercent + "%, from the seller's proceeds to the clerk)   " + RL_Utils.FormatMoney(fee) + "\n";
		terms += "Seller receives   " + RL_Utils.FormatMoney(price - fee);
		if (m_wTermsBody) m_wTermsBody.SetText(terms);
		UpdateExpiry();
	}

	protected void SetVehicleTexts(string prefab, string plate)
	{
		m_bHouse = false;
		string vehicleName = RL_VehicleSaleRules.VehicleName(prefab);
		vehicleName.ToUpper();
		if (plate.IsEmpty()) plate = "no plate";

		SetText(m_wPanelTitle, "VEHICLE");
		SetText(m_wVehicleName, vehicleName);
		SetText(m_wVehiclePlate, "Plate " + plate);
		SetText(m_wKeysNote, "You receive a new title number and new keys; keys to the old title stop working. The vehicle is handed over where it is parked in the courthouse lot. Stay at the counter until the transfer is complete.");
	}

	protected void SetHouseTexts(string prefab, string houseId)
	{
		m_bHouse = true;
		string houseName = RL_HouseSaleRules.HouseName(prefab);
		houseName.ToUpper();

		SetText(m_wPanelTitle, "PROPERTY");
		SetText(m_wVehicleName, houseName);
		SetText(m_wVehiclePlate, RL_HouseSaleRules.DeedText(houseId));
		SetText(m_wKeysNote, "The house is registered to you and locked as soon as the transfer completes, and its upgrades come with it. The seller's placed furniture is removed and their storage stays with them. You can own one house at a time. Stay at the counter until the transfer is complete.");
	}

	protected void UpdateExpiry()
	{
		int seconds = Math.Ceil(m_fRemaining);
		if (seconds == m_iShownSeconds) return;
		m_iShownSeconds = seconds;
		SetText(m_wOfferExpiry, "EXPIRES IN " + seconds + " S");
	}

	protected void Answer(bool accept)
	{
		if (m_bAnswered) return;
		m_bAnswered = true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character) return;
		if (m_bHouse)
			character.RespondHouseSaleOffer(m_iOfferId, accept, m_iPrice);
		else
			character.RespondVehicleSaleOffer(m_iOfferId, accept, m_iPrice);
	}

	protected void OnAccept(SCR_InputButtonComponent button)
	{
		if (m_bAnswered || m_fGrace > 0) return;
		Answer(true);
		Close();
	}

	protected void OnDecline(SCR_InputButtonComponent button)
	{
		if (m_bAnswered) return;
		Answer(false);
		Close();
	}

	protected void OnCloseClicked(SCR_ModularButtonComponent button)
	{
		OnDecline(null);
	}

	protected static void SetText(TextWidget widget, string text)
	{
		if (widget) widget.SetText(text);
	}
}
