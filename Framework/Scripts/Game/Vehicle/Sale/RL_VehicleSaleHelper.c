//! Context of one sale request. IDs only; the receivers re-resolve characters and the vehicle.
class RL_VehicleSaleRequestContext : Managed
{
	int m_iKind;
	int m_iOfferId;
	string m_sCharacterId;
	RplId m_VehicleRplId;
	int m_iVehicleId;
	int m_iPrice;
	bool m_bAcceptFines;				// listing check: the owner accepted that unpaid fines are paid from the sale
	ref RL_MarketplaceAdText m_AdText;	// listing check: the Marketplace ad, posted once the listing stands
}

//! Delivers every outcome, timeouts included (RL_RestCallback drops a timeout without calling back).
class RL_CallbackVehicleSale : RL_RestCallback
{
	protected ref RL_VehicleSaleRequestContext m_SaleContext;

	void RL_CallbackVehicleSale()
	{
		SetOnSuccess(OnSaleResult);
		SetOnError(OnSaleResult);
	}

	void SetSaleContext(RL_VehicleSaleRequestContext context) { m_SaleContext = context; }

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
			Print("[RL_CallbackVehicleSale] no answer result=" + typename.EnumToString(ERestResult, cb.GetRestResult()) + " http=" + cb.GetHttpCode() + " path=" + m_sRequestPath, LogLevel.WARNING);
		}

		RL_VehicleSaleRequestContext context = m_SaleContext;
		m_SaleContext = null;
		Cleanup();
		if (context) RL_VehicleSaleHelper.GetInstance().OnResult(context, received, data);
	}
}

//! Server only. Persistent receiver for the sale backend calls (NLR_Backend src/vehicle_sales.rs).
class RL_VehicleSaleHelper : RL_DbHelper
{
	protected static const int KIND_CHECK_LISTING = 1;
	protected static const int KIND_COMPLETE = 2;
	protected static const int KIND_RESOLVE = 3;
	protected static const int KIND_HANDOVER = 4;

	protected static ref RL_VehicleSaleHelper s_Instance;

	static RL_VehicleSaleHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_VehicleSaleHelper();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected void Send(RL_VehicleSaleRequestContext context, string path, bool post, string body)
	{
		if (RL_DBHelperCheckIfNotServer()) return;

		RL_CallbackVehicleSale callback = new RL_CallbackVehicleSale();
		callback.SetSaleContext(context);
		callback.SetRequestPath(path);
		if (!m_restContext)
		{
			Print("[RL_VehicleSaleHelper] Rest context not initialized", LogLevel.ERROR);
			OnResult(context, false, string.Empty);
			return;
		}

		if (post)
			m_restContext.POST(callback, path, body);
		else
			m_restContext.GET(callback, path);
	}

	//------------------------------------------------------------------------------------------------
	//! Asks whether the vehicle may be listed (owner, out on this server, public dealership vehicle, floor) and what
	//! the owner owes in unpaid fines.
	void CheckListing(string characterId, RplId vehicleRplId, int vehicleId, int price, RL_MarketplaceAdText adText, bool acceptFines)
	{
		RL_VehicleSaleRequestContext context = new RL_VehicleSaleRequestContext();
		context.m_iKind = KIND_CHECK_LISTING;
		context.m_sCharacterId = characterId;
		context.m_VehicleRplId = vehicleRplId;
		context.m_iVehicleId = vehicleId;
		context.m_iPrice = price;
		context.m_bAcceptFines = acceptFines;
		context.m_AdText = adText;
		Send(context, "vehiclesale/check/" + vehicleId + "/" + characterId, false, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	//! The single transaction: money, the seller's unpaid fines, the buyer's new garage row and the logs. Never resent
	//! with a new key. finesAccepted: the seller accepted, when listing, that their fines are paid from the sale.
	void Complete(int offerId, string saleKey, int vehicleId, string sellerId, string buyerId, string clerkId, int price, int fee, string location, bool finesAccepted)
	{
		RL_VehicleSaleRequestContext context = new RL_VehicleSaleRequestContext();
		context.m_iKind = KIND_COMPLETE;
		context.m_iOfferId = offerId;

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("saleKey", saleKey);
		json.WriteValue("vid", vehicleId);
		json.WriteValue("sellerCid", sellerId.ToInt());
		json.WriteValue("buyerCid", buyerId.ToInt());
		json.WriteValue("clerkCid", clerkId.ToInt());
		json.WriteValue("price", price);
		json.WriteValue("fee", fee);
		json.WriteValue("location", location);
		json.WriteValue("finesAccepted", finesAccepted);
		Send(context, "vehiclesale/complete", true, json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Settles a completion whose answer was lost: the recorded outcome, or the key voided.
	void Resolve(int offerId, string saleKey)
	{
		RL_VehicleSaleRequestContext context = new RL_VehicleSaleRequestContext();
		context.m_iKind = KIND_RESOLVE;
		context.m_iOfferId = offerId;
		Send(context, "vehiclesale/resolve/" + saleKey, true, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	//! state: "in_place" or "garage".
	void ReportHandover(string saleKey, string state)
	{
		RL_VehicleSaleRequestContext context = new RL_VehicleSaleRequestContext();
		context.m_iKind = KIND_HANDOVER;
		Send(context, "vehiclesale/handover/" + saleKey + "/" + state, true, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	void OnResult(RL_VehicleSaleRequestContext context, bool received, string data)
	{
		if (!Replication.IsServer() || !context) return;

		if (context.m_iKind == KIND_CHECK_LISTING)
		{
			OnListingChecked(context, received, data);
			return;
		}

		if (context.m_iKind == KIND_COMPLETE || context.m_iKind == KIND_RESOLVE)
		{
			RL_VehicleSaleManager manager = RL_VehicleSaleManager.GetInstance();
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
			return;
		}

		if (context.m_iKind == KIND_HANDOVER && !received)
			Print("[RL_VehicleSaleHelper] Handover status was not recorded", LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! "Vehicle Sale Listed", or "Sale Listing Refused" with the reason when the seller's fines stop it.
	protected void LogListing(RL_VehicleSaleRequestContext context, IEntity vehicle, int originalPrice, int fines, string refusal)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("sale", "vehicle");
		json.WriteValue("vehicleId", context.m_iVehicleId);
		json.WriteValue("prefab", RL_ShopUtils.ExtractEntityPrefabName(vehicle));
		json.WriteValue("licensePlate", RL_LicensePlateUtils.GetPlateTextFromVehicle(vehicle));
		json.WriteValue("price", context.m_iPrice);
		json.WriteValue("originalPrice", originalPrice);
		json.WriteValue("fines", fines);
		json.WriteValue("finesAccepted", context.m_bAcceptFines);
		json.WriteValue("location", vehicle.GetOrigin().ToString());
		string logType = "Vehicle Sale Listed";
		if (!refusal.IsEmpty())
		{
			logType = "Sale Listing Refused";
			json.WriteValue("reason", refusal);
		}
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, logType, json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnListingChecked(RL_VehicleSaleRequestContext context, bool received, string data)
	{
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return;
		character.OnVehicleSaleListingChecked();

		JsonLoadContext json = new JsonLoadContext();
		bool sellable;
		if (!received || !json.LoadFromString(data) || !json.ReadValue("sellable", sellable))
		{
			character.Notify("The title office couldn't check that vehicle. Try again.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		if (!sellable)
		{
			string reason;
			json.ReadValue("reason", reason);
			if (reason.IsEmpty()) reason = "That vehicle can't be sold.";
			character.Notify(reason, RL_VehicleSaleRules.NotificationTitle(), 6, RL_NotificationType.ERROR);
			return;
		}

		// The vehicle and its owner may have changed while the backend answered.
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(context.m_VehicleRplId);
		RL_VehicleManagerComponent manager;
		if (vehicle && !vehicle.IsDeleted()) manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!manager || manager.GetGarageId() != context.m_iVehicleId || !manager.IsOwner(character) || manager.IsSalePending())
		{
			character.Notify("That vehicle is no longer available to list.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		int originalPrice;
		json.ReadValue("vehiclePrice", originalPrice);
		if (!RL_VehicleSaleRules.IsPriceAllowed(originalPrice, context.m_iPrice))
		{
			character.Notify("The asking price has to be at least " + RL_Utils.FormatMoney(RL_VehicleSaleRules.MinPrice(originalPrice)) + ".", RL_VehicleSaleRules.NotificationTitle(), 6, RL_NotificationType.ERROR);
			return;
		}

		// Unpaid fines are paid from what the sale pays the seller; the backend checks them again at the transfer.
		int fines;
		json.ReadValue("finesOwed", fines);
		string finesProblem = RL_VehicleSaleRules.FinesProblem(fines, RL_VehicleSaleRules.SellerNet(context.m_iPrice), context.m_bAcceptFines);
		LogListing(context, vehicle, originalPrice, fines, finesProblem);
		if (!finesProblem.IsEmpty())
		{
			character.Notify(finesProblem, RL_VehicleSaleRules.NotificationTitle(), 8, RL_NotificationType.ERROR);
			return;
		}

		manager.SetSaleListing(context.m_sCharacterId, context.m_iPrice, originalPrice, fines, context.m_bAcceptFines);
		RL_MarketplaceManager marketplace = RL_MarketplaceManager.GetInstance();
		if (marketplace && context.m_AdText) marketplace.PostVehicleAd(manager, context.m_VehicleRplId, context.m_sCharacterId, context.m_AdText);
		string finesNote;
		if (fines > 0) finesNote = " Your unpaid fines (" + RL_Utils.FormatMoney(fines) + ") are paid from the sale.";
		character.Notify("Listed for " + RL_Utils.FormatMoney(context.m_iPrice) + " and advertised on Market-Bait." + finesNote + " Park it in the courthouse lot, then go to the title office counter (DMV) inside with your buyer.", RL_VehicleSaleRules.NotificationTitle(), 8, RL_NotificationType.SUCCESS);
		Print("[RL_VehicleSaleHelper] Listed vid=" + context.m_iVehicleId + " cid=" + context.m_sCharacterId + " price=" + context.m_iPrice + " original=" + originalPrice + " fines=" + fines + " finesAccepted=" + context.m_bAcceptFines);
	}
}
