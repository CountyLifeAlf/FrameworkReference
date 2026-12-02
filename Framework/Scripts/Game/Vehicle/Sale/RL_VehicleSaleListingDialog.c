//! Owner's "Place for sale" dialog: the asking price, with the floor, the clerk's fee and the payout shown as
//! they type. Feedback only; RpcAsk_VehicleSaleListing and the backend decide.
class RL_VehicleSaleListingDialog : RL_VehicleSaleDialog
{
	protected RplId m_VehicleId;
	protected string m_sVehicleName;
	protected int m_iOriginalPrice;
	protected int m_iCurrentPrice;

	//------------------------------------------------------------------------------------------------
	//! adKey: the vehicle's Marketplace key (RL_MarketplaceRules.VehicleKey).
	static void Open(RplId vehicleId, string vehicleName, int originalPrice, int currentPrice, string adKey)
	{
		RL_VehicleSaleListingDialog dialog = new RL_VehicleSaleListingDialog();
		dialog.m_sAdKey = adKey;
		dialog.m_VehicleId = vehicleId;
		dialog.m_sVehicleName = vehicleName;
		dialog.m_iOriginalPrice = originalPrice;
		dialog.m_iCurrentPrice = currentPrice;

		SCR_ConfigurableDialogUiPreset preset = CreatePreset("Place " + vehicleName + " for sale", string.Empty);
		if (originalPrice > 0)
		{
			AddConfirmButton(preset, "List for sale");
			if (currentPrice > 0) AddButton(preset, "remove", "MenuDelete", "Remove listing", EConfigurableDialogUiButtonAlign.RIGHT);
		}
		AddCancelButton(preset, "Cancel");
		Show(preset, dialog);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnMenuOpen(SCR_ConfigurableDialogUiPreset preset)
	{
		super.OnMenuOpen(preset);

		if (m_iOriginalPrice <= 0)
		{
			SetMessage("This vehicle has no recorded purchase price, so it can't be sold.");
			return;
		}

		AddPriceBox(m_iOriginalPrice, m_iCurrentPrice);
		AddAdBoxes(m_sAdKey, m_iCurrentPrice > 0);
		FinishFields();
		RequestFines();
		UpdateMessage();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnFieldsChanged()
	{
		UpdateMessage();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateMessage()
	{
		int minPrice = RL_VehicleSaleRules.MinPrice(m_iOriginalPrice);
		string text = "Purchase price: " + RL_Utils.FormatMoney(m_iOriginalPrice) + "\n";
		text += "Lowest asking price (45%): " + RL_Utils.FormatMoney(minPrice) + "\n";

		int price = GetTypedPrice();
		int sellerNet = -1;
		if (RL_VehicleSaleRules.IsPriceAllowed(m_iOriginalPrice, price))
		{
			sellerNet = RL_VehicleSaleRules.SellerNet(price);
			text += "Title fee (5%, paid to the clerk): " + RL_Utils.FormatMoney(RL_VehicleSaleRules.Fee(price)) + "\n";
			text += "You receive: " + RL_Utils.FormatMoney(sellerNet) + "\n";
		}
		else if (price > RL_VehicleSaleRules.MAX_PRICE)
		{
			text += "The highest asking price is " + RL_Utils.FormatMoney(RL_VehicleSaleRules.MAX_PRICE) + ".\n";
		}
		else
		{
			text += "Enter a price of at least " + RL_Utils.FormatMoney(minPrice) + ".\n";
		}

		text += GetFinesMessage(sellerNet);
		text += "\n\nPark it in the courthouse lot. A government title clerk sends the offer to your buyer; you must be there when they accept.";
		text += GetAdMessage();
		text += GetControllerHint();
		SetMessage(text);
		UpdateConfirmLabel();
		SetButtonEnabled(BUTTON_CONFIRM, CanList(price));
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanList(int price)
	{
		if (!RL_VehicleSaleRules.IsPriceAllowed(m_iOriginalPrice, price) || !GetAdProblem().IsEmpty()) return false;
		return FinesAllowListing(RL_VehicleSaleRules.SellerNet(price));
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnConfirm()
	{
		int price = GetTypedPrice();
		if (!CanList(price))
		{
			UpdateMessage();
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			RL_MarketplaceAdText ad = GetTypedAd();
			RememberTypedAd(character, ad);
			// The dialog showed the fines rule (and the fines, if any); confirming accepts it.
			character.RequestVehicleSaleListing(m_VehicleId, price, ad.m_sTitle, ad.m_sDescription, ad.m_sLocation, true);
		}
		super.OnConfirm();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnButtonPressed(SCR_InputButtonComponent button)
	{
		super.OnButtonPressed(button);
		if (GetButtonTag(button) != "remove") return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.RequestVehicleSaleListing(m_VehicleId, 0);
		Close();
	}
}
