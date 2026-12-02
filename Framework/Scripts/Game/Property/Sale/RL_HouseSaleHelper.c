//! Context of one house sale request. IDs only; the receivers re-resolve characters and the house.
class RL_HouseSaleRequestContext : Managed
{
	int m_iKind;
	int m_iOfferId;
	string m_sCharacterId;
	string m_sHouseId;
	int m_iPrice;
	bool m_bAcceptFines;				// listing check: the owner accepted that unpaid fines are paid from the sale
	ref RL_MarketplaceAdText m_AdText;	// listing check: the Marketplace ad, posted once the listing stands
}

//! Delivers every outcome, timeouts included (RL_RestCallback drops a timeout without calling back).
class RL_CallbackHouseSale : RL_RestCallback
{
	protected ref RL_HouseSaleRequestContext m_SaleContext;

	void RL_CallbackHouseSale()
	{
		SetOnSuccess(OnSaleResult);
		SetOnError(OnSaleResult);
	}

	void SetSaleContext(RL_HouseSaleRequestContext context) { m_SaleContext = context; }

	protected void OnSaleResult(RestCallback cb)
	{
		bool received;
		string data;
		if (cb && cb.GetRestResult() == ERestResult.EREST_SUCCESS)
		{
			data = cb.GetData();
			received = !data.IsEmpty();
		}
		else if (cb)
		{
			Print("[RL_CallbackHouseSale] no answer result=" + typename.EnumToString(ERestResult, cb.GetRestResult()) + " http=" + cb.GetHttpCode() + " path=" + m_sRequestPath, LogLevel.WARNING);
		}

		RL_HouseSaleRequestContext context = m_SaleContext;
		m_SaleContext = null;
		Cleanup();
		if (context) RL_HouseSaleHelper.GetInstance().OnResult(context, received, data);
	}
}

//! Server only. Persistent receiver for the house sale backend calls (NLR_Backend src/house_sales.rs).
class RL_HouseSaleHelper : RL_DbHelper
{
	protected static const int KIND_CHECK_LISTING = 1;
	protected static const int KIND_COMPLETE = 2;
	protected static const int KIND_RESOLVE = 3;

	protected static ref RL_HouseSaleHelper s_Instance;

	static RL_HouseSaleHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_HouseSaleHelper();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected void Send(RL_HouseSaleRequestContext context, string path, bool post, string body)
	{
		if (RL_DBHelperCheckIfNotServer()) return;

		RL_CallbackHouseSale callback = new RL_CallbackHouseSale();
		callback.SetSaleContext(context);
		callback.SetRequestPath(path);
		if (!m_restContext)
		{
			Print("[RL_HouseSaleHelper] Rest context not initialized", LogLevel.ERROR);
			OnResult(context, false, string.Empty);
			return;
		}

		if (post)
			m_restContext.POST(callback, path, body);
		else
			m_restContext.GET(callback, path);
	}

	//------------------------------------------------------------------------------------------------
	//! Asks whether the house may be listed (owner, a resellable purchase price, the floor) and what the owner owes in
	//! unpaid fines.
	void CheckListing(string characterId, string houseId, int price, RL_MarketplaceAdText adText, bool acceptFines)
	{
		RL_HouseSaleRequestContext context = new RL_HouseSaleRequestContext();
		context.m_iKind = KIND_CHECK_LISTING;
		context.m_sCharacterId = characterId;
		context.m_sHouseId = houseId;
		context.m_iPrice = price;
		context.m_bAcceptFines = acceptFines;
		context.m_AdText = adText;
		Send(context, "housesale/check/" + characterId + "/" + houseId, false, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	//! The single transaction: money, the seller's unpaid fines, the house's new owner, its furniture cleared and the
	//! logs. Never resent with a new key. finesAccepted: the seller accepted, when listing, that their fines are paid from the sale.
	void Complete(int offerId, string saleKey, string houseId, string sellerId, string buyerId, string clerkId, int price, int fee, string location, bool finesAccepted)
	{
		RL_HouseSaleRequestContext context = new RL_HouseSaleRequestContext();
		context.m_iKind = KIND_COMPLETE;
		context.m_iOfferId = offerId;

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("saleKey", saleKey);
		json.WriteValue("houseId", houseId);
		json.WriteValue("sellerCid", sellerId.ToInt());
		json.WriteValue("buyerCid", buyerId.ToInt());
		json.WriteValue("clerkCid", clerkId.ToInt());
		json.WriteValue("price", price);
		json.WriteValue("fee", fee);
		json.WriteValue("location", location);
		json.WriteValue("finesAccepted", finesAccepted);
		Send(context, "housesale/complete", true, json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Settles a completion whose answer was lost: the recorded outcome, or the key voided.
	void Resolve(int offerId, string saleKey)
	{
		RL_HouseSaleRequestContext context = new RL_HouseSaleRequestContext();
		context.m_iKind = KIND_RESOLVE;
		context.m_iOfferId = offerId;
		Send(context, "housesale/resolve/" + saleKey, true, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	void OnResult(RL_HouseSaleRequestContext context, bool received, string data)
	{
		if (!Replication.IsServer() || !context) return;

		if (context.m_iKind == KIND_CHECK_LISTING)
		{
			OnListingChecked(context, received, data);
			return;
		}

		RL_HouseSaleManager manager = RL_HouseSaleManager.GetInstance();
		if (!manager) return;

		JsonLoadContext json = new JsonLoadContext();
		string status, reason;
		if (!received || !json.LoadFromString(data) || !json.ReadValue("status", status))
		{
			manager.OnSaleOutcome(context.m_iOfferId, false, string.Empty, string.Empty, null);
			return;
		}
		json.ReadValue("reason", reason);
		manager.OnSaleOutcome(context.m_iOfferId, true, status, reason, json);
	}

	//------------------------------------------------------------------------------------------------
	//! "House Sale Listed", or "Sale Listing Refused" with the reason when the seller's fines stop it.
	protected void LogListing(RL_HouseSaleRequestContext context, RL_HouseComponent house, int buyPrice, int fines, string refusal)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("sale", "house");
		json.WriteValue("houseId", context.m_sHouseId);
		json.WriteValue("price", context.m_iPrice);
		json.WriteValue("buyPrice", buyPrice);
		json.WriteValue("fines", fines);
		json.WriteValue("finesAccepted", context.m_bAcceptFines);
		if (house && house.GetOwner()) json.WriteValue("location", house.GetOwner().GetOrigin().ToString());
		string logType = "House Sale Listed";
		if (!refusal.IsEmpty())
		{
			logType = "Sale Listing Refused";
			json.WriteValue("reason", refusal);
		}
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, logType, json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnListingChecked(RL_HouseSaleRequestContext context, bool received, string data)
	{
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return;
		character.OnHouseSaleListingChecked();

		JsonLoadContext json = new JsonLoadContext();
		bool sellable;
		if (!received || !json.LoadFromString(data) || !json.ReadValue("sellable", sellable))
		{
			character.Notify("The title office couldn't check that house. Try again.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		if (!sellable)
		{
			string reason;
			json.ReadValue("reason", reason);
			if (reason.IsEmpty()) reason = "That house can't be sold.";
			character.Notify(reason, RL_VehicleSaleRules.NotificationTitle(), 6, RL_NotificationType.ERROR);
			return;
		}

		// The house and its owner may have changed while the backend answered.
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		RL_HouseComponent house;
		if (houseManager) house = houseManager.GetHouseCompByUniqueId(context.m_sHouseId);
		int characterId = context.m_sCharacterId.ToInt();
		if (!house || !house.IsPlayerOwner(characterId) || house.IsSalePending())
		{
			character.Notify("That house is no longer available to list.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		int buyPrice;
		json.ReadValue("buyPrice", buyPrice);
		if (!RL_HouseSaleRules.IsPriceAllowed(buyPrice, context.m_iPrice))
		{
			character.Notify("The asking price has to be at least " + RL_Utils.FormatMoney(RL_VehicleSaleRules.MinPrice(buyPrice)) + ".", RL_VehicleSaleRules.NotificationTitle(), 6, RL_NotificationType.ERROR);
			return;
		}

		// Unpaid fines are paid from what the sale pays the seller; the backend checks them again at the transfer.
		int fines;
		json.ReadValue("finesOwed", fines);
		string finesProblem = RL_VehicleSaleRules.FinesProblem(fines, RL_HouseSaleRules.SellerNet(context.m_iPrice), context.m_bAcceptFines);
		LogListing(context, house, buyPrice, fines, finesProblem);
		if (!finesProblem.IsEmpty())
		{
			character.Notify(finesProblem, RL_VehicleSaleRules.NotificationTitle(), 8, RL_NotificationType.ERROR);
			return;
		}

		house.SetSaleListing(characterId, context.m_iPrice, buyPrice, fines, context.m_bAcceptFines);
		RL_MarketplaceManager marketplace = RL_MarketplaceManager.GetInstance();
		if (marketplace && context.m_AdText) marketplace.PostHouseAd(house, context.m_sCharacterId, context.m_AdText);
		string finesNote;
		if (fines > 0) finesNote = " Your unpaid fines (" + RL_Utils.FormatMoney(fines) + ") are paid from the sale.";
		character.Notify("House listed for " + RL_Utils.FormatMoney(context.m_iPrice) + " and advertised on Market-Bait." + finesNote + " Bring your buyer to the title office counter (DMV); a government title clerk sends them the offer.", RL_VehicleSaleRules.NotificationTitle(), 8, RL_NotificationType.SUCCESS);
		Print("[RL_HouseSaleHelper] Listed house=" + context.m_sHouseId + " cid=" + context.m_sCharacterId + " price=" + context.m_iPrice + " buyPrice=" + buyPrice + " fines=" + fines + " finesAccepted=" + context.m_bAcceptFines);
	}
}
