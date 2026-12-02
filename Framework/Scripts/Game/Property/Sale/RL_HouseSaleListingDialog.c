//! Owner's "Place for sale" dialog for a house: the asking price, with the floor, the clerk's fee, the payout and what
//! moves with the house shown as they type. Feedback only; RpcAsk_HouseSaleListing and the backend decide.
class RL_HouseSaleListingDialog : RL_VehicleSaleDialog
{
	protected RplId m_RackId;
	protected string m_sHouseName;
	protected int m_iBuyPrice;
	protected int m_iCurrentPrice;

	//------------------------------------------------------------------------------------------------
	//! adKey: the house's Marketplace key (RL_MarketplaceRules.HouseKey).
	static void Open(RplId rackId, string houseName, int buyPrice, int currentPrice, string adKey)
	{
		RL_HouseSaleListingDialog dialog = new RL_HouseSaleListingDialog();
		dialog.m_sAdKey = adKey;
		dialog.m_RackId = rackId;
		dialog.m_sHouseName = houseName;
		dialog.m_iBuyPrice = buyPrice;
		dialog.m_iCurrentPrice = currentPrice;

		SCR_ConfigurableDialogUiPreset preset = CreatePreset("Place " + houseName + " for sale", string.Empty);
		if (RL_HouseSaleRules.IsResellable(buyPrice))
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

		if (!RL_HouseSaleRules.IsResellable(m_iBuyPrice))
		{
			SetMessage("This house can't be resold to another player.");
			return;
		}

		AddPriceBox(m_iBuyPrice, m_iCurrentPrice);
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
		int minPrice = RL_VehicleSaleRules.MinPrice(m_iBuyPrice);
		string text = "Purchase price: " + RL_Utils.FormatMoney(m_iBuyPrice) + "\n";
		text += "Lowest asking price (45%): " + RL_Utils.FormatMoney(minPrice) + "\n";

		int price = GetTypedPrice();
		int sellerNet = -1;
		if (RL_HouseSaleRules.IsPriceAllowed(m_iBuyPrice, price))
		{
			sellerNet = RL_HouseSaleRules.SellerNet(price);
			text += "Title fee (" + RL_HouseSaleRules.FEE_PERCENT + "%, paid to the clerk): " + RL_Utils.FormatMoney(RL_HouseSaleRules.Fee(price)) + "\n";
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
		text += "\n\nThe house's upgrades go to the buyer. As with a bank sale, your placed furniture is removed and your storage items stay with you.";
		text += "\nBring your buyer to the title office counter (DMV). A government title clerk sends them the offer; you must both be there when they accept.";
		text += GetAdMessage();
		text += GetControllerHint();
		SetMessage(text);
		UpdateConfirmLabel();
		SetButtonEnabled(BUTTON_CONFIRM, CanList(price));
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanList(int price)
	{
		if (!RL_HouseSaleRules.IsPriceAllowed(m_iBuyPrice, price) || !GetAdProblem().IsEmpty()) return false;
		return FinesAllowListing(RL_HouseSaleRules.SellerNet(price));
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
			character.RequestHouseSaleListing(m_RackId, price, ad.m_sTitle, ad.m_sDescription, ad.m_sLocation, true);
		}
		super.OnConfirm();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnButtonPressed(SCR_InputButtonComponent button)
	{
		super.OnButtonPressed(button);
		if (GetButtonTag(button) != "remove") return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.RequestHouseSaleListing(m_RackId, 0);
		Close();
	}
}
