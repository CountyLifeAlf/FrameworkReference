enum RL_EVehicleSaleOfferState
{
	OFFERED,
	COMPLETING
}

//! A sale the title office offered to one buyer. IDs and the vehicle's RplId only, never characters:
//! every step re-resolves them. The VID is the vehicle's identity; the RplId only finds the live entity.
class RL_VehicleSaleOffer
{
	int m_iId;
	RL_EVehicleSaleOfferState m_eState;
	string m_sSaleKey;
	int m_iVehicleId;
	RplId m_VehicleRplId;
	string m_sPrefab;
	string m_sPlate;
	string m_sSellerId;
	string m_sSellerName;
	string m_sBuyerId;
	string m_sBuyerName;
	string m_sClerkId;
	string m_sClerkName;
	int m_iPrice;
	int m_iOriginalPrice;
	int m_iFee;
	int m_iSellerFines;			// the seller's unpaid fines when it was listed (the backend reads them again)
	bool m_bFinesAccepted;		// the seller accepted, when listing, that their fines are paid from the sale
	int m_iExpiresAt;
	int m_iCompletingSince;
	int m_iResolveAttempts;
}

//! The people and the vehicle of an offer, resolved for one check. Never stored.
class RL_VehicleSaleParties
{
	IEntity m_Vehicle;
	RL_VehicleManagerComponent m_VehicleManager;
	SCR_ChimeraCharacter m_Seller;
	SCR_ChimeraCharacter m_Buyer;
	SCR_ChimeraCharacter m_Clerk;
	IEntity m_OfficeEntity;
	RL_VehicleTitleOfficeAction m_Office;
	//! The check can pass if asked again shortly (the buyer's garage is still loading).
	bool m_bRetry;
}

//! Server only. Offers from the title office, keyed by offer ID. Bounded: one offer per vehicle and one incoming
//! offer per buyer across vehicle and house offers (a seller may be a buyer in another offer), at most MAX_OFFERS; an
//! offer ends on decline, expiry, failure, completion or an abandoned resolve, and the sweep timer stops when none are left.
class RL_VehicleSaleManager
{
	protected static const int MAX_OFFERS = 32;
	protected static const int SWEEP_INTERVAL_MS = 5000;
	protected static const int COMPLETION_WAIT_MS = 45000;
	protected static const int RESOLVE_DELAY_MS = 10000;
	protected static const int MAX_RESOLVE_ATTEMPTS = 6;

	protected static ref RL_VehicleSaleManager s_Instance;

	protected ref map<int, ref RL_VehicleSaleOffer> m_mOffers = new map<int, ref RL_VehicleSaleOffer>();
	protected int m_iNextOfferId = 1;
	protected bool m_bSweepRunning;

	static RL_VehicleSaleManager GetInstance()
	{
		if (!Replication.IsServer()) return null;
		if (!s_Instance) s_Instance = new RL_VehicleSaleManager();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	// Title office
	//------------------------------------------------------------------------------------------------
	//! The listed vehicles in the office's lot and the people at the counter, for the clerk's title office.
	//! vehicleInts per vehicle: VID, asking price, purchase price, seller at the counter (1/0), seller's unpaid fines at listing.
	//! vehicleTexts per vehicle: prefab, plate, seller name, seller character ID.
	void CollectOffice(notnull SCR_ChimeraCharacter clerk, notnull IEntity officeEntity, notnull RL_VehicleTitleOfficeAction office, notnull array<int> vehicleInts, notnull array<string> vehicleTexts, notnull array<string> peopleIds, notnull array<string> peopleNames)
	{
		array<IEntity> found = {};
		found.Copy(RL_Utils.GetNearbyVehicles(office.GetLotCenter(), office.GetLotRadius()));
		foreach (IEntity vehicle : found)
		{
			if (vehicleInts.Count() / 5 >= RL_VehicleSaleRules.MAX_LOT_VEHICLES) break;
			if (!vehicle || vehicle.IsDeleted() || !office.IsInLot(vehicle)) continue;

			RL_VehicleManagerComponent manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (!manager || !manager.HasValidSaleListing() || manager.IsSalePending() || manager.IsOnTowTruck()) continue;

			int sellerPresent = 0;
			if (IsAtCounter(RL_Utils.FindCharacterById(manager.GetOwnerId()), officeEntity)) sellerPresent = 1;

			vehicleInts.Insert(manager.GetGarageId());
			vehicleInts.Insert(manager.GetSaleAskingPrice());
			vehicleInts.Insert(manager.GetSaleOriginalPrice());
			vehicleInts.Insert(sellerPresent);
			vehicleInts.Insert(manager.GetSaleFines());
			vehicleTexts.Insert(RL_ShopUtils.ExtractEntityPrefabName(vehicle));
			vehicleTexts.Insert(RL_LicensePlateUtils.GetPlateTextFromVehicle(vehicle));
			vehicleTexts.Insert(manager.GetOwnerName());
			vehicleTexts.Insert(manager.GetOwnerId());
		}

		found.Clear();
		found.Copy(RL_Utils.GetNearbyCharacters(officeEntity.GetOrigin(), RL_VehicleSaleRules.COUNTER_RANGE));
		foreach (IEntity entity : found)
		{
			if (peopleIds.Count() >= RL_VehicleSaleRules.MAX_BUYERS) break;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || character == clerk || character.IsDeleted() || !character.IsValidCharacter() || !RL_MedicalUtils.IsAlive(character)) continue;

			peopleIds.Insert(character.GetCharacterId());
			peopleNames.Insert(character.GetCharacterName());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The clerk offers a listed vehicle in the lot to one person at the counter.
	bool TryCreateOffer(notnull SCR_ChimeraCharacter clerk, notnull RL_VehicleTitleOfficeAction office, int vehicleId, string buyerId, out string reason)
	{
		reason = string.Empty;
		if (m_mOffers.Count() >= MAX_OFFERS)
		{
			reason = "The title office is busy. Try again shortly.";
			return false;
		}

		string clerkId = clerk.GetCharacterId();
		if (buyerId.IsEmpty() || buyerId == clerkId)
		{
			reason = "Pick someone at the counter as the buyer.";
			return false;
		}

		IEntity vehicle = FindLotVehicle(office, vehicleId);
		RL_VehicleManagerComponent manager;
		if (vehicle) manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!manager || !manager.HasValidSaleListing())
		{
			reason = "That vehicle isn't listed for sale in the lot any more.";
			return false;
		}
		// A government plate attached with a kit after listing; the backend refuses a registered one at the transfer.
		if (RL_VehicleSaleRules.HasGovernmentPlate(vehicle))
		{
			reason = "That vehicle has a government plate. " + RL_VehicleSaleRules.GovernmentPlateProblem();
			return false;
		}

		string sellerId = manager.GetOwnerId();
		if (buyerId == sellerId)
		{
			reason = "The registered owner can't receive the offer for their own vehicle.";
			return false;
		}
		// A seller whose own sale is waiting can still be offered another vehicle; only these two conflict.
		if (HasOfferForVehicle(vehicleId))
		{
			reason = "That vehicle already has an offer waiting for an answer.";
			return false;
		}
		RL_HouseSaleManager houseSales = RL_HouseSaleManager.GetInstance();
		if (HasOfferForBuyer(buyerId) || (houseSales && houseSales.HasOfferForBuyer(buyerId)))
		{
			reason = "That person already has an offer waiting for their answer.";
			return false;
		}

		RL_VehicleSaleOffer offer = new RL_VehicleSaleOffer();
		offer.m_eState = RL_EVehicleSaleOfferState.OFFERED;
		offer.m_iVehicleId = vehicleId;
		offer.m_VehicleRplId = EPF_NetworkUtils.GetRplId(vehicle);
		offer.m_sPrefab = RL_ShopUtils.ExtractEntityPrefabName(vehicle);
		offer.m_sPlate = RL_LicensePlateUtils.GetPlateTextFromVehicle(vehicle);
		offer.m_sSellerId = sellerId;
		offer.m_sSellerName = manager.GetOwnerName();
		offer.m_sBuyerId = buyerId;
		offer.m_sClerkId = clerkId;
		offer.m_sClerkName = clerk.GetCharacterName();
		offer.m_iPrice = manager.GetSaleAskingPrice();
		offer.m_iOriginalPrice = manager.GetSaleOriginalPrice();
		offer.m_iFee = RL_VehicleSaleRules.Fee(offer.m_iPrice);
		offer.m_iSellerFines = manager.GetSaleFines();
		offer.m_bFinesAccepted = manager.IsSaleFinesAccepted();
		offer.m_iExpiresAt = System.GetTickCount() + RL_VehicleSaleRules.OFFER_SECONDS * 1000;

		RL_VehicleSaleParties parties = new RL_VehicleSaleParties();
		if (!CheckDeal(offer, parties, reason)) return false;

		// Numbered only once it passes, so the offer numbers players see have no gaps.
		offer.m_iId = NextOfferId();
		offer.m_sBuyerName = parties.m_Buyer.GetCharacterName();
		m_mOffers.Insert(offer.m_iId, offer);
		manager.SetSalePending(true);
		EnsureSweep();

		string vehicleName = RL_VehicleSaleRules.VehicleName(offer.m_sPrefab);
		parties.m_Buyer.SendVehicleSaleOffer(offer.m_iId, offer.m_sSellerName, offer.m_sPrefab, offer.m_sPlate, offer.m_iPrice, offer.m_iFee, offer.m_sClerkName, RL_VehicleSaleRules.OFFER_SECONDS);
		string payout = "You'll receive " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee) + ".";
		if (offer.m_iSellerFines > 0) payout = "You'll receive " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee - offer.m_iSellerFines) + " after your unpaid fines (" + RL_Utils.FormatMoney(offer.m_iSellerFines) + ", checked again at the transfer) are paid.";
		parties.m_Seller.Notify("The title clerk offered your " + vehicleName + " to " + offer.m_sBuyerName + " for " + RL_Utils.FormatMoney(offer.m_iPrice) + ". " + payout + " Stay at the counter until they answer.", RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.PRIMARY);
		parties.m_Clerk.SendTitleOfficeNotice(true, "OFFER SENT", "Offer no. " + offer.m_iId + " for the " + vehicleName + " went to " + offer.m_sBuyerName + " for " + RL_Utils.FormatMoney(offer.m_iPrice) + ". They have " + RL_VehicleSaleRules.OFFER_SECONDS + " seconds to answer; the seller and the buyer must stay at the counter.");

		Print("[RL_VehicleSaleManager] Offer id=" + offer.m_iId + " vid=" + vehicleId + " seller=" + sellerId + " buyer=" + buyerId + " clerk=" + clerkId + " price=" + offer.m_iPrice);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The buyer answers. expectedPrice is the price their dialog showed; anything else is refused.
	void Respond(notnull SCR_ChimeraCharacter responder, int offerId, bool accept, int expectedPrice)
	{
		RL_VehicleSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer)
		{
			responder.Notify("That offer is no longer available.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		// Offers are only sent to their buyer, so no legitimate client answers someone else's.
		if (offer.m_sBuyerId != responder.GetCharacterId())
		{
			LogCheat(responder, "Answered a vehicle sale offer addressed to someone else");
			return;
		}

		if (offer.m_eState != RL_EVehicleSaleOfferState.OFFERED) return;

		if (!accept)
		{
			EndOffer(offer, offer.m_sBuyerName + " declined the offer.");
			return;
		}

		if (System.GetTickCount() - offer.m_iExpiresAt >= 0)
		{
			EndOffer(offer, "The offer expired.");
			return;
		}

		if (expectedPrice != offer.m_iPrice)
		{
			EndOffer(offer, "The terms changed. Ask the clerk for a new offer.");
			return;
		}

		// The buyer's dialog has closed, so any refusal ends the offer; the clerk can send a new one.
		RL_VehicleSaleParties parties = new RL_VehicleSaleParties();
		string reason;
		if (!CheckDeal(offer, parties, reason))
		{
			EndOffer(offer, reason);
			return;
		}

		offer.m_eState = RL_EVehicleSaleOfferState.COMPLETING;
		offer.m_iCompletingSince = System.GetTickCount();
		offer.m_sSaleKey = "VS" + System.GetUnixTime() + "-" + offer.m_iId + "-" + Math.RandomInt(100000, 999999);

		string location = string.Empty;
		if (parties.m_OfficeEntity) location = parties.m_OfficeEntity.GetOrigin().ToString();
		RL_VehicleSaleHelper.GetInstance().Complete(offer.m_iId, offer.m_sSaleKey, offer.m_iVehicleId, offer.m_sSellerId, offer.m_sBuyerId, offer.m_sClerkId, offer.m_iPrice, offer.m_iFee, location, offer.m_bFinesAccepted);

		responder.Notify("Processing the title transfer...", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.PRIMARY);
		Print("[RL_VehicleSaleManager] Accepted id=" + offer.m_iId + " key=" + offer.m_sSaleKey + " vid=" + offer.m_iVehicleId + " buyer=" + offer.m_sBuyerId);
	}

	//------------------------------------------------------------------------------------------------
	// Backend results (RL_VehicleSaleHelper)
	//------------------------------------------------------------------------------------------------
	//! received: the backend answered with an outcome (completed, failed, void); false for a lost or unreadable answer.
	void OnSaleOutcome(int offerId, bool received, string status, string reason, JsonLoadContext outcome)
	{
		RL_VehicleSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer || offer.m_eState != RL_EVehicleSaleOfferState.COMPLETING) return;

		if (!received)
		{
			ScheduleResolve(offer);
			return;
		}

		if (status == "completed")
		{
			FinishSale(offer, outcome);
			return;
		}

		if (status == "failed" || status == "void")
		{
			if (reason.IsEmpty()) reason = "The title transfer didn't go through.";
			LogRefusedTransfer(offer, status, reason);
			EndOffer(offer, reason);
			return;
		}

		// "pending": another request still holds the key.
		ScheduleResolve(offer);
	}

	//------------------------------------------------------------------------------------------------
	//! "Vehicle Sale Refused" on the seller when the backend refused an accepted offer (e.g. unpaid fines it doesn't cover).
	protected void LogRefusedTransfer(RL_VehicleSaleOffer offer, string status, string reason)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("saleKey", offer.m_sSaleKey);
		json.WriteValue("status", status);
		json.WriteValue("reason", reason);
		json.WriteValue("vehicleId", offer.m_iVehicleId);
		json.WriteValue("licensePlate", offer.m_sPlate);
		json.WriteValue("buyerCid", offer.m_sBuyerId);
		json.WriteValue("clerkCid", offer.m_sClerkId);
		json.WriteValue("price", offer.m_iPrice);
		json.WriteValue("finesAtListing", offer.m_iSellerFines);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(offer.m_sSellerId, "Vehicle Sale Refused", json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void ScheduleResolve(RL_VehicleSaleOffer offer)
	{
		offer.m_iResolveAttempts++;
		if (offer.m_iResolveAttempts > MAX_RESOLVE_ATTEMPTS)
		{
			AbandonOffer(offer);
			return;
		}
		offer.m_iCompletingSince = System.GetTickCount();
		GetGame().GetCallqueue().CallLater(ResolveOffer, RESOLVE_DELAY_MS, false, offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	protected void ResolveOffer(int offerId)
	{
		RL_VehicleSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer || offer.m_eState != RL_EVehicleSaleOfferState.COMPLETING) return;
		RL_VehicleSaleHelper.GetInstance().Resolve(offer.m_iId, offer.m_sSaleKey);
	}

	//------------------------------------------------------------------------------------------------
	//! The backend never confirmed either way. The vehicle stays locked (it may already belong to the buyer)
	//! until the server restarts; the sale key in the log lets staff settle it.
	protected void AbandonOffer(RL_VehicleSaleOffer offer)
	{
		Print("[RL_VehicleSaleManager] UNRESOLVED key=" + offer.m_sSaleKey + " vid=" + offer.m_iVehicleId + " seller=" + offer.m_sSellerId + " buyer=" + offer.m_sBuyerId + " clerk=" + offer.m_sClerkId + " price=" + offer.m_iPrice, LogLevel.ERROR);

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("saleKey", offer.m_sSaleKey);
		jsonData.WriteValue("vehicleId", offer.m_iVehicleId);
		jsonData.WriteValue("buyerCid", offer.m_sBuyerId);
		jsonData.WriteValue("clerkCid", offer.m_sClerkId);
		jsonData.WriteValue("price", offer.m_iPrice);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(offer.m_sSellerId, "Vehicle Sale Unresolved", jsonData.SaveToString());

		string message = "The title transfer couldn't be confirmed. The vehicle stays locked; staff can check sale " + offer.m_sSaleKey + ".";
		NotifyParties(offer, message, RL_NotificationType.ERROR);
		m_mOffers.Remove(offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	//! The backend committed the sale: update balances, hand the live vehicle to the buyer, retire the old VID.
	protected void FinishSale(RL_VehicleSaleOffer offer, JsonLoadContext outcome)
	{
		int newVehicleId;
		outcome.ReadValue("newVid", newVehicleId);
		int finesPaid;
		outcome.ReadValue("finesPaid", finesPaid);
		RL_MdtRecordsService.ForgetVin(offer.m_iVehicleId);	// the old VIN no longer matches; MDT reads it again
		if (finesPaid > 0) RL_MdtRecordsService.Forget(offer.m_sSellerId);	// their tickets are paid now

		ApplyBalance(offer.m_sSellerId, outcome, "sellerCash", "sellerBank");
		ApplyBalance(offer.m_sBuyerId, outcome, "buyerCash", "buyerBank");
		ApplyBalance(offer.m_sClerkId, outcome, "clerkCash", "clerkBank");

		// In place when the vehicle is still the one that was sold; otherwise it waits in the buyer's garage.
		string handover = "garage";
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(offer.m_VehicleRplId);
		RL_VehicleManagerComponent manager;
		if (vehicle && !vehicle.IsDeleted()) manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (manager && newVehicleId > 0 && manager.GetGarageId() == offer.m_iVehicleId)
		{
			manager.SetProps(newVehicleId, offer.m_sBuyerId, offer.m_sBuyerName, offer.m_iOriginalPrice);
			// The backend moved the plate registration to the new VID; the plates on the car follow it.
			RL_LicensePlateUtils.RetitleVehiclePlates_S(vehicle, offer.m_iVehicleId, newVehicleId, offer.m_sBuyerId, offer.m_sBuyerName);
			manager.ClearSaleListing();
			manager.SetLockedState(true);
			EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(vehicle);
			if (persistence) persistence.Save();
			handover = "in_place";
		}
		else if (newVehicleId > 0)
		{
			RL_GarageDbHelper.GetInstance().UpdateGarageState(newVehicleId, 0);
		}

		SCR_ChimeraCharacter buyer = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (buyer && !buyer.IsDeleted())
		{
			RL_VehicleKeysComponent buyerKeys = RL_Comp<RL_VehicleKeysComponent>.Find(buyer);
			if (buyerKeys && newVehicleId > 0) buyerKeys.ReceiveVehicleKey(newVehicleId, offer.m_sPrefab);
			buyer.ForgetVehicleMakeCounts();
		}

		SCR_ChimeraCharacter seller = RL_Utils.FindCharacterById(offer.m_sSellerId);
		if (seller && !seller.IsDeleted())
		{
			RL_VehicleKeysComponent sellerKeys = RL_Comp<RL_VehicleKeysComponent>.Find(seller);
			if (sellerKeys)
			{
				sellerKeys.RemoveVehicleKeyById(offer.m_iVehicleId);
				sellerKeys.SyncKeysToOwner();
			}
			seller.ForgetGarageData();
			seller.ForgetVehicleMakeCounts();
		}

		RL_VehicleSaleHelper.GetInstance().ReportHandover(offer.m_sSaleKey, handover);

		string vehicleName = RL_VehicleSaleRules.VehicleName(offer.m_sPrefab);
		string price = RL_Utils.FormatMoney(offer.m_iPrice);
		string place = "It's yours in the lot.";
		if (handover == "garage") place = "It's waiting in your garage.";

		if (buyer) buyer.Notify("You bought the " + vehicleName + " from " + offer.m_sSellerName + " for " + price + ". " + place, RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.SUCCESS);
		string received = "You received " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee) + " after the title fee.";
		string finesNote;
		if (finesPaid > 0)
		{
			received = "You received " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee - finesPaid) + " after the title fee and " + RL_Utils.FormatMoney(finesPaid) + " for your unpaid fines, which are now paid.";
			finesNote = " The seller's unpaid fines of " + RL_Utils.FormatMoney(finesPaid) + " were paid from the proceeds.";
		}
		if (seller) seller.Notify("You sold your " + vehicleName + " to " + offer.m_sBuyerName + " for " + price + ". " + received, RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.SUCCESS);
		SCR_ChimeraCharacter clerk = RL_Utils.FindCharacterById(offer.m_sClerkId);
		if (clerk) clerk.SendTitleOfficeNotice(true, "TITLE TRANSFERRED", "The " + vehicleName + " is now registered to " + offer.m_sBuyerName + " (title no. " + newVehicleId + "). The buyer paid " + price + "; your title fee of " + RL_Utils.FormatMoney(offer.m_iFee) + " was paid into your bank account." + finesNote + " Record " + offer.m_sSaleKey + ".");

		Print("[RL_VehicleSaleManager] Completed key=" + offer.m_sSaleKey + " oldVid=" + offer.m_iVehicleId + " newVid=" + newVehicleId + " seller=" + offer.m_sSellerId + " buyer=" + offer.m_sBuyerId + " clerk=" + offer.m_sClerkId + " price=" + offer.m_iPrice + " fee=" + offer.m_iFee + " finesPaid=" + finesPaid + " handover=" + handover);
		m_mOffers.Remove(offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyBalance(string characterId, JsonLoadContext outcome, string cashKey, string bankKey)
	{
		int cash, bank;
		if (!outcome.ReadValue(cashKey, cash) || !outcome.ReadValue(bankKey, bank)) return;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (character && !character.IsDeleted()) character.TransactMoneyCallback(cash, bank);
	}

	//------------------------------------------------------------------------------------------------
	// Checks and endings
	//------------------------------------------------------------------------------------------------
	//! Re-resolves everyone and the vehicle from IDs and checks the deal still stands.
	protected bool CheckDeal(RL_VehicleSaleOffer offer, notnull RL_VehicleSaleParties parties, out string reason)
	{
		reason = string.Empty;

		parties.m_Clerk = RL_Utils.FindCharacterById(offer.m_sClerkId);
		if (!IsPresent(parties.m_Clerk) || !parties.m_Clerk.IsGovernment())
		{
			reason = "The title clerk is no longer on duty.";
			return false;
		}
		if (!RL_VehicleTitleOfficeAction.FindOffice(parties.m_Clerk, parties.m_OfficeEntity, parties.m_Office))
		{
			reason = "The title clerk left the counter.";
			return false;
		}

		if (offer.m_sSellerId == offer.m_sBuyerId)
		{
			reason = "You can't sell a vehicle to its owner.";
			return false;
		}
		if (offer.m_sSellerId == offer.m_sClerkId)
		{
			reason = "Another clerk has to process the sale of your own vehicle.";
			return false;
		}

		parties.m_Seller = RL_Utils.FindCharacterById(offer.m_sSellerId);
		if (!IsAtCounter(parties.m_Seller, parties.m_OfficeEntity))
		{
			reason = "The seller has to stand at the title office counter.";
			return false;
		}

		parties.m_Buyer = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (!IsAtCounter(parties.m_Buyer, parties.m_OfficeEntity))
		{
			reason = "The buyer has to stand at the title office counter.";
			return false;
		}

		parties.m_Vehicle = EPF_NetworkUtils.FindEntityByRplId(offer.m_VehicleRplId);
		if (parties.m_Vehicle && !parties.m_Vehicle.IsDeleted()) parties.m_VehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(parties.m_Vehicle);
		RL_VehicleManagerComponent manager = parties.m_VehicleManager;
		if (!manager || manager.GetGarageId() != offer.m_iVehicleId || manager.GetOwnerId() != offer.m_sSellerId || !manager.HasValidSaleListing() || manager.GetSaleAskingPrice() != offer.m_iPrice)
		{
			reason = "The vehicle is no longer listed at that price.";
			return false;
		}
		if (!parties.m_Office.IsInLot(parties.m_Vehicle) || manager.IsOnTowTruck())
		{
			reason = "The vehicle has to be parked in the courthouse lot.";
			return false;
		}

		DamageManagerComponent damageManager = RL_Comp<DamageManagerComponent>.Find(parties.m_Vehicle);
		if (damageManager && damageManager.GetState() == EDamageState.DESTROYED)
		{
			reason = "A destroyed vehicle can't be sold.";
			return false;
		}

		Vehicle vehicle = Vehicle.Cast(parties.m_Vehicle);
		if (vehicle && vehicle.IsOccupied())
		{
			reason = "Everyone has to get out of the vehicle first.";
			return false;
		}
		if (HasTrunkItems(parties.m_Vehicle))
		{
			reason = "The seller has to empty the vehicle's storage first.";
			return false;
		}

		if (!RL_VehicleSaleRules.IsPriceAllowed(offer.m_iOriginalPrice, offer.m_iPrice) || offer.m_iFee != RL_VehicleSaleRules.Fee(offer.m_iPrice))
		{
			reason = "The price is out of range.";
			return false;
		}
		if (parties.m_Buyer.GetBank() < offer.m_iPrice)
		{
			reason = "The buyer doesn't have enough money in the bank.";
			return false;
		}

		int make = RL_VehicleClassification.GetMake(offer.m_sPrefab);
		if (RL_VehicleOwnershipLimit.Applies(parties.m_Buyer, make))
		{
			if (!parties.m_Buyer.HasVehicleMakeCounts())
			{
				RL_VehiclePurchaseHelper.GetInstance().LoadMakeCounts(offer.m_sBuyerId);
				reason = "Checking the buyer's garage. Try again in a moment.";
				parties.m_bRetry = true;
				return false;
			}
			if (parties.m_Buyer.GetVehicleMakeCount(make) >= RL_VehicleOwnershipLimit.MAX_PER_MAKE)
			{
				reason = "The buyer already owns " + RL_VehicleOwnershipLimit.MAX_PER_MAKE + " vehicles of this make.";
				return false;
			}
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsPresent(SCR_ChimeraCharacter character)
	{
		return character && !character.IsDeleted() && character.IsValidCharacter() && RL_MedicalUtils.IsAlive(character) && !character.IsRestrained();
	}

	//------------------------------------------------------------------------------------------------
	//! Alive, free and standing at the title office counter (inside the courthouse, not out in the lot).
	protected bool IsAtCounter(SCR_ChimeraCharacter character, IEntity officeEntity)
	{
		return officeEntity && IsPresent(character) && vector.Distance(character.GetOrigin(), officeEntity.GetOrigin()) <= RL_VehicleSaleRules.COUNTER_RANGE;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasTrunkItems(IEntity vehicle)
	{
		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(vehicle);
		if (!storageManager) return false;

		array<BaseInventoryStorageComponent> storages = {};
		storageManager.GetStorages(storages);
		foreach (BaseInventoryStorageComponent storage : storages)
		{
			if (!storage || storage.GetPurpose() != EStoragePurpose.PURPOSE_DEPOSIT) continue;

			array<IEntity> items = {};
			storage.GetAll(items);
			if (!items.IsEmpty()) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity FindLotVehicle(notnull RL_VehicleTitleOfficeAction office, int vehicleId)
	{
		if (vehicleId <= 0) return null;

		array<IEntity> found = {};
		found.Copy(RL_Utils.GetNearbyVehicles(office.GetLotCenter(), office.GetLotRadius()));
		foreach (IEntity vehicle : found)
		{
			if (!vehicle || vehicle.IsDeleted() || !office.IsInLot(vehicle)) continue;
			RL_VehicleManagerComponent manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (manager && manager.GetGarageId() == vehicleId) return vehicle;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasOfferForVehicle(int vehicleId)
	{
		foreach (int id, RL_VehicleSaleOffer offer : m_mOffers)
		{
			if (offer.m_iVehicleId == vehicleId) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Offer numbers are shared with the house offers (RL_HouseSaleManager), so the buyer's offer screen and the
	//! clerk's notices never show the same number for two offers.
	int NextOfferId()
	{
		return m_iNextOfferId++;
	}

	//------------------------------------------------------------------------------------------------
	//! A buyer answers one offer at a time (their offer screen shows one); RL_HouseSaleManager asks too.
	bool HasOfferForBuyer(string characterId)
	{
		foreach (int id, RL_VehicleSaleOffer offer : m_mOffers)
		{
			if (offer.m_sBuyerId == characterId) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends an offer that did not complete: releases the vehicle and tells everyone.
	protected void EndOffer(RL_VehicleSaleOffer offer, string message)
	{
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(offer.m_VehicleRplId);
		if (vehicle && !vehicle.IsDeleted())
		{
			RL_VehicleManagerComponent manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (manager && manager.GetGarageId() == offer.m_iVehicleId) manager.SetSalePending(false);
		}

		SCR_ChimeraCharacter buyer = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (buyer) buyer.SendVehicleSaleOfferClosed(offer.m_iId);

		NotifyParties(offer, "Vehicle sale ended: " + message, RL_NotificationType.WARNING);
		Print("[RL_VehicleSaleManager] Ended id=" + offer.m_iId + " vid=" + offer.m_iVehicleId + " reason=" + message);
		m_mOffers.Remove(offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyParties(RL_VehicleSaleOffer offer, string message, int type)
	{
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(offer.m_sSellerId);
		if (character) character.Notify(message, RL_VehicleSaleRules.NotificationTitle(), 8, type);
		character = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (character) character.Notify(message, RL_VehicleSaleRules.NotificationTitle(), 8, type);
		character = RL_Utils.FindCharacterById(offer.m_sClerkId);
		if (character) character.SendTitleOfficeNotice(type == RL_NotificationType.SUCCESS, "OFFER NO. " + offer.m_iId, message);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogCheat(notnull SCR_ChimeraCharacter character, string what)
	{
		Print("[RL_VehicleSaleManager] Cheater cid=" + character.GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("type", what);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(character.GetCharacterId(), "Cheater", jsonData.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void EnsureSweep()
	{
		if (m_bSweepRunning) return;
		m_bSweepRunning = true;
		GetGame().GetCallqueue().Remove(Sweep);
		GetGame().GetCallqueue().CallLater(Sweep, SWEEP_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Expires unanswered offers and resolves completions whose answer never came.
	protected void Sweep()
	{
		int now = System.GetTickCount();
		array<int> expired = {};
		array<int> stalled = {};
		foreach (int id, RL_VehicleSaleOffer offer : m_mOffers)
		{
			if (offer.m_eState == RL_EVehicleSaleOfferState.OFFERED && now - offer.m_iExpiresAt >= 0)
				expired.Insert(id);
			else if (offer.m_eState == RL_EVehicleSaleOfferState.COMPLETING && offer.m_iResolveAttempts == 0 && now - offer.m_iCompletingSince > COMPLETION_WAIT_MS)
				stalled.Insert(id);
		}

		foreach (int id : expired)
		{
			RL_VehicleSaleOffer offer = m_mOffers.Get(id);
			if (offer) EndOffer(offer, "The buyer didn't answer in time.");
		}
		foreach (int id : stalled)
		{
			RL_VehicleSaleOffer offer = m_mOffers.Get(id);
			if (offer) ScheduleResolve(offer);
		}

		if (m_mOffers.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Sweep);
			m_bSweepRunning = false;
		}
	}
}
