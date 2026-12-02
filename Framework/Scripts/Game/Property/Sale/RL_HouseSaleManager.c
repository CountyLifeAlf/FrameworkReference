enum RL_EHouseSaleOfferState
{
	OFFERED,
	COMPLETING
}

//! A house sale the title office offered to one buyer. IDs only, never characters: every step re-resolves them.
class RL_HouseSaleOffer
{
	int m_iId;
	RL_EHouseSaleOfferState m_eState;
	string m_sSaleKey;
	string m_sHouseId;
	string m_sPrefab;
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

//! The people and the house of an offer, resolved for one check. Never stored.
class RL_HouseSaleParties
{
	RL_HouseComponent m_House;
	SCR_ChimeraCharacter m_Seller;
	SCR_ChimeraCharacter m_Buyer;
	SCR_ChimeraCharacter m_Clerk;
	IEntity m_OfficeEntity;
	RL_VehicleTitleOfficeAction m_Office;
}

//! Server only. House offers from the title office, keyed by offer ID (numbered with the vehicle offers). Bounded: one
//! offer per house and one incoming offer per buyer across house and vehicle offers, at most MAX_OFFERS; an offer ends
//! on decline, expiry, failure, completion or an abandoned resolve, and the sweep timer stops when none are left.
class RL_HouseSaleManager
{
	protected static const int MAX_OFFERS = 32;
	protected static const int SWEEP_INTERVAL_MS = 5000;
	protected static const int COMPLETION_WAIT_MS = 45000;
	protected static const int RESOLVE_DELAY_MS = 10000;
	protected static const int MAX_RESOLVE_ATTEMPTS = 6;

	protected static ref RL_HouseSaleManager s_Instance;

	protected ref map<int, ref RL_HouseSaleOffer> m_mOffers = new map<int, ref RL_HouseSaleOffer>();
	protected bool m_bSweepRunning;

	static RL_HouseSaleManager GetInstance()
	{
		if (!Replication.IsServer()) return null;
		if (!s_Instance) s_Instance = new RL_HouseSaleManager();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	// Title office
	//------------------------------------------------------------------------------------------------
	//! The listed houses of the people at the counter (peopleIds from RL_VehicleSaleManager.CollectOffice, without the clerk).
	//! houseInts per house: asking price, purchase price, seller's unpaid fines at listing. houseTexts per house: house ID,
	//! prefab, seller name, seller character ID.
	void CollectOffice(notnull array<string> peopleIds, notnull array<int> houseInts, notnull array<string> houseTexts)
	{
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		if (!houseManager) return;

		foreach (string characterId : peopleIds)
		{
			if (houseTexts.Count() / 4 >= RL_HouseSaleRules.MAX_OFFICE_HOUSES) break;

			SCR_ChimeraCharacter seller = RL_Utils.FindCharacterById(characterId);
			if (!seller || !seller.HasOwnedHouse()) continue;

			RL_HouseComponent house = houseManager.GetHouseCompByUniqueId(seller.GetOwnedHouseId());
			if (!house || !house.HasValidSaleListing() || house.IsSalePending() || !house.IsPlayerOwner(characterId.ToInt())) continue;

			houseInts.Insert(house.GetSaleAskingPrice());
			houseInts.Insert(house.GetSaleOriginalPrice());
			houseInts.Insert(house.GetSaleFines());
			houseTexts.Insert(house.GetHouseId());
			houseTexts.Insert(EPF_Utils.GetPrefabName(house.GetOwner()));
			houseTexts.Insert(seller.GetCharacterName());
			houseTexts.Insert(characterId);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The clerk offers the listed house of someone at the counter to another person at the counter.
	bool TryCreateOffer(notnull SCR_ChimeraCharacter clerk, string houseId, string buyerId, out string reason)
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

		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		RL_HouseComponent house;
		if (houseManager && !houseId.IsEmpty()) house = houseManager.GetHouseCompByUniqueId(houseId);
		if (!house || !house.HasValidSaleListing())
		{
			reason = "That house isn't listed for sale any more.";
			return false;
		}

		string sellerId = house.GetOwnerCid().ToString();
		if (buyerId == sellerId)
		{
			reason = "The owner can't receive the offer for their own house.";
			return false;
		}
		if (HasOfferForHouse(houseId))
		{
			reason = "That house already has an offer waiting for an answer.";
			return false;
		}
		RL_VehicleSaleManager vehicleSales = RL_VehicleSaleManager.GetInstance();
		if (!vehicleSales)
		{
			reason = "The title office is busy. Try again shortly.";
			return false;
		}
		if (HasOfferForBuyer(buyerId) || vehicleSales.HasOfferForBuyer(buyerId))
		{
			reason = "That person already has an offer waiting for their answer.";
			return false;
		}

		RL_HouseSaleOffer offer = new RL_HouseSaleOffer();
		offer.m_eState = RL_EHouseSaleOfferState.OFFERED;
		offer.m_sHouseId = houseId;
		offer.m_sPrefab = EPF_Utils.GetPrefabName(house.GetOwner());
		offer.m_sSellerId = sellerId;
		offer.m_sBuyerId = buyerId;
		offer.m_sClerkId = clerkId;
		offer.m_sClerkName = clerk.GetCharacterName();
		offer.m_iPrice = house.GetSaleAskingPrice();
		offer.m_iOriginalPrice = house.GetSaleOriginalPrice();
		offer.m_iFee = RL_HouseSaleRules.Fee(offer.m_iPrice);
		offer.m_iSellerFines = house.GetSaleFines();
		offer.m_bFinesAccepted = house.IsSaleFinesAccepted();
		offer.m_iExpiresAt = System.GetTickCount() + RL_VehicleSaleRules.OFFER_SECONDS * 1000;

		RL_HouseSaleParties parties = new RL_HouseSaleParties();
		if (!CheckDeal(offer, parties, reason)) return false;

		// Numbered only once it passes, so the offer numbers players see have no gaps.
		offer.m_iId = vehicleSales.NextOfferId();
		offer.m_sSellerName = parties.m_Seller.GetCharacterName();
		offer.m_sBuyerName = parties.m_Buyer.GetCharacterName();
		m_mOffers.Insert(offer.m_iId, offer);
		house.SetSalePending(true);
		EnsureSweep();

		string houseName = RL_HouseSaleRules.HouseName(offer.m_sPrefab);
		parties.m_Buyer.SendHouseSaleOffer(offer.m_iId, offer.m_sSellerName, offer.m_sPrefab, offer.m_sHouseId, offer.m_iPrice, offer.m_iFee, offer.m_sClerkName, RL_VehicleSaleRules.OFFER_SECONDS);
		string payout = "You'll receive " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee) + ".";
		if (offer.m_iSellerFines > 0) payout = "You'll receive " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee - offer.m_iSellerFines) + " after your unpaid fines (" + RL_Utils.FormatMoney(offer.m_iSellerFines) + ", checked again at the transfer) are paid.";
		parties.m_Seller.Notify("The title clerk offered your house to " + offer.m_sBuyerName + " for " + RL_Utils.FormatMoney(offer.m_iPrice) + ". " + payout + " Stay at the counter until they answer.", RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.PRIMARY);
		RL_VehicleTitleOfficeAction.NotifyClerk(parties.m_Clerk, true, "OFFER SENT", "Offer no. " + offer.m_iId + " for the " + houseName + " (deed no. " + offer.m_sHouseId + ") went to " + offer.m_sBuyerName + " for " + RL_Utils.FormatMoney(offer.m_iPrice) + ". They have " + RL_VehicleSaleRules.OFFER_SECONDS + " seconds to answer; the seller and the buyer must stay at the counter.");

		Print("[RL_HouseSaleManager] Offer id=" + offer.m_iId + " house=" + houseId + " seller=" + sellerId + " buyer=" + buyerId + " clerk=" + clerkId + " price=" + offer.m_iPrice);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The buyer answers. expectedPrice is the price their offer showed; anything else is refused.
	void Respond(notnull SCR_ChimeraCharacter responder, int offerId, bool accept, int expectedPrice)
	{
		RL_HouseSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer)
		{
			responder.Notify("That offer is no longer available.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		// Offers are only sent to their buyer, so no legitimate client answers someone else's.
		if (offer.m_sBuyerId != responder.GetCharacterId())
		{
			LogCheat(responder, "Answered a house sale offer addressed to someone else");
			return;
		}

		if (offer.m_eState != RL_EHouseSaleOfferState.OFFERED) return;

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

		// The buyer's offer screen has closed, so any refusal ends the offer; the clerk can send a new one.
		RL_HouseSaleParties parties = new RL_HouseSaleParties();
		string reason;
		if (!CheckDeal(offer, parties, reason))
		{
			EndOffer(offer, reason);
			return;
		}

		offer.m_eState = RL_EHouseSaleOfferState.COMPLETING;
		offer.m_iCompletingSince = System.GetTickCount();
		offer.m_sSaleKey = "HS" + System.GetUnixTime() + "-" + offer.m_iId + "-" + Math.RandomInt(100000, 999999);

		string location = string.Empty;
		if (parties.m_OfficeEntity) location = parties.m_OfficeEntity.GetOrigin().ToString();
		RL_HouseSaleHelper.GetInstance().Complete(offer.m_iId, offer.m_sSaleKey, offer.m_sHouseId, offer.m_sSellerId, offer.m_sBuyerId, offer.m_sClerkId, offer.m_iPrice, offer.m_iFee, location, offer.m_bFinesAccepted);

		responder.Notify("Processing the deed transfer...", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.PRIMARY);
		Print("[RL_HouseSaleManager] Accepted id=" + offer.m_iId + " key=" + offer.m_sSaleKey + " house=" + offer.m_sHouseId + " buyer=" + offer.m_sBuyerId);
	}

	//------------------------------------------------------------------------------------------------
	// Backend results (RL_HouseSaleHelper)
	//------------------------------------------------------------------------------------------------
	//! received: the backend answered with an outcome (completed, failed, void); false for a lost or unreadable answer.
	void OnSaleOutcome(int offerId, bool received, string status, string reason, JsonLoadContext outcome)
	{
		RL_HouseSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer || offer.m_eState != RL_EHouseSaleOfferState.COMPLETING) return;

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
			if (reason.IsEmpty()) reason = "The deed transfer didn't go through.";
			LogRefusedTransfer(offer, status, reason);
			EndOffer(offer, reason);
			return;
		}

		// "pending": another request still holds the key.
		ScheduleResolve(offer);
	}

	//------------------------------------------------------------------------------------------------
	//! "House Sale Refused" on the seller when the backend refused an accepted offer (e.g. unpaid fines it doesn't cover).
	protected void LogRefusedTransfer(RL_HouseSaleOffer offer, string status, string reason)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("saleKey", offer.m_sSaleKey);
		json.WriteValue("status", status);
		json.WriteValue("reason", reason);
		json.WriteValue("houseId", offer.m_sHouseId);
		json.WriteValue("buyerCid", offer.m_sBuyerId);
		json.WriteValue("clerkCid", offer.m_sClerkId);
		json.WriteValue("price", offer.m_iPrice);
		json.WriteValue("finesAtListing", offer.m_iSellerFines);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(offer.m_sSellerId, "House Sale Refused", json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void ScheduleResolve(RL_HouseSaleOffer offer)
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
		RL_HouseSaleOffer offer = m_mOffers.Get(offerId);
		if (!offer || offer.m_eState != RL_EHouseSaleOfferState.COMPLETING) return;
		RL_HouseSaleHelper.GetInstance().Resolve(offer.m_iId, offer.m_sSaleKey);
	}

	//------------------------------------------------------------------------------------------------
	//! The backend never confirmed either way. The house stays in a pending sale (it may already belong to the buyer)
	//! until the server restarts; the sale key in the log lets staff settle it.
	protected void AbandonOffer(RL_HouseSaleOffer offer)
	{
		Print("[RL_HouseSaleManager] UNRESOLVED key=" + offer.m_sSaleKey + " house=" + offer.m_sHouseId + " seller=" + offer.m_sSellerId + " buyer=" + offer.m_sBuyerId + " clerk=" + offer.m_sClerkId + " price=" + offer.m_iPrice, LogLevel.ERROR);

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("saleKey", offer.m_sSaleKey);
		jsonData.WriteValue("houseId", offer.m_sHouseId);
		jsonData.WriteValue("buyerCid", offer.m_sBuyerId);
		jsonData.WriteValue("clerkCid", offer.m_sClerkId);
		jsonData.WriteValue("price", offer.m_iPrice);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(offer.m_sSellerId, "House Sale Unresolved", jsonData.SaveToString());

		string message = "The deed transfer couldn't be confirmed. The house stays in the sale until the server restarts; staff can check sale " + offer.m_sSaleKey + ".";
		NotifyParties(offer, message, RL_NotificationType.ERROR);
		m_mOffers.Remove(offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	//! The backend committed the sale: update balances, register the house to the buyer here, respawn its upgrades.
	protected void FinishSale(RL_HouseSaleOffer offer, JsonLoadContext outcome)
	{
		int furnitureRemoved;
		outcome.ReadValue("furnitureRemoved", furnitureRemoved);
		int finesPaid;
		outcome.ReadValue("finesPaid", finesPaid);
		if (finesPaid > 0) RL_MdtRecordsService.Forget(offer.m_sSellerId);	// their tickets are paid now

		ApplyBalance(offer.m_sSellerId, outcome, "sellerCash", "sellerBank");
		ApplyBalance(offer.m_sBuyerId, outcome, "buyerCash", "buyerBank");
		ApplyBalance(offer.m_sClerkId, outcome, "clerkCash", "clerkBank");

		// The other servers get the new owner from the backend's HOUSE_NEWOWNER tasks.
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		RL_HouseComponent house;
		if (houseManager) house = houseManager.GetHouseCompByUniqueId(offer.m_sHouseId);
		vector origin, boundsMin, boundsMax;
		if (house)
		{
			house.TransferOwnership(offer.m_sBuyerId.ToInt());
			house.GetHouseBounds(boundsMin, boundsMax);
			IEntity houseEntity = house.GetOwner();
			if (houseEntity) origin = houseEntity.GetOrigin();
			houseManager.ClearLoadedUpgradeHouseId(offer.m_sHouseId);
		}

		SCR_ChimeraCharacter seller = RL_Utils.FindCharacterById(offer.m_sSellerId);
		if (seller && !seller.IsDeleted()) seller.OnHouseSoldToPlayer(offer.m_sHouseId);

		// The buyer's upgrades (and their own storage box) load like at login; offline, they load at their next login.
		SCR_ChimeraCharacter buyer = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (buyer && !buyer.IsDeleted() && house)
		{
			buyer.OnHouseBoughtFromPlayer(offer.m_sHouseId, origin, boundsMin, boundsMax);
			houseManager.GetAndSpawnUpgrades(offer.m_sHouseId);
		}

		string houseName = RL_HouseSaleRules.HouseName(offer.m_sPrefab);
		string price = RL_Utils.FormatMoney(offer.m_iPrice);
		string furniture = string.Empty;
		if (furnitureRemoved == 1)
			furniture = " 1 piece of placed furniture was removed.";
		else if (furnitureRemoved > 1)
			furniture = " " + furnitureRemoved + " pieces of placed furniture were removed.";

		if (buyer) buyer.Notify("You bought the " + houseName + " from " + offer.m_sSellerName + " for " + price + ". It's registered to you and locked; its upgrades came with it.", RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.SUCCESS);
		string received = "You received " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee) + " after the title fee.";
		string finesNote;
		if (finesPaid > 0)
		{
			received = "You received " + RL_Utils.FormatMoney(offer.m_iPrice - offer.m_iFee - finesPaid) + " after the title fee and " + RL_Utils.FormatMoney(finesPaid) + " for your unpaid fines, which are now paid.";
			finesNote = " The seller's unpaid fines of " + RL_Utils.FormatMoney(finesPaid) + " were paid from the proceeds.";
		}
		if (seller) seller.Notify("You sold your house to " + offer.m_sBuyerName + " for " + price + ". " + received + furniture + " Your storage items stay with you.", RL_VehicleSaleRules.NotificationTitle(), 10, RL_NotificationType.SUCCESS);
		SCR_ChimeraCharacter clerk = RL_Utils.FindCharacterById(offer.m_sClerkId);
		RL_VehicleTitleOfficeAction.NotifyClerk(clerk, true, "DEED TRANSFERRED", "The " + houseName + " (deed no. " + offer.m_sHouseId + ") is now registered to " + offer.m_sBuyerName + ". The buyer paid " + price + "; your title fee of " + RL_Utils.FormatMoney(offer.m_iFee) + " was paid into your bank account." + finesNote + " Record " + offer.m_sSaleKey + ".");

		string live = "0";
		if (house) live = "1";
		Print("[RL_HouseSaleManager] Completed key=" + offer.m_sSaleKey + " house=" + offer.m_sHouseId + " seller=" + offer.m_sSellerId + " buyer=" + offer.m_sBuyerId + " clerk=" + offer.m_sClerkId + " price=" + offer.m_iPrice + " fee=" + offer.m_iFee + " finesPaid=" + finesPaid + " furnitureRemoved=" + furnitureRemoved + " live=" + live);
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
	//! Re-resolves everyone and the house from IDs and checks the deal still stands.
	protected bool CheckDeal(RL_HouseSaleOffer offer, notnull RL_HouseSaleParties parties, out string reason)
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
			reason = "You can't sell a house to its owner.";
			return false;
		}
		if (offer.m_sSellerId == offer.m_sClerkId)
		{
			reason = "Another clerk has to process the sale of your own house.";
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

		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		if (houseManager) parties.m_House = houseManager.GetHouseCompByUniqueId(offer.m_sHouseId);
		RL_HouseComponent house = parties.m_House;
		if (!house || !house.IsPlayerOwner(offer.m_sSellerId.ToInt()) || !house.HasValidSaleListing() || house.GetSaleAskingPrice() != offer.m_iPrice)
		{
			reason = "The house is no longer listed at that price.";
			return false;
		}

		if (!RL_HouseSaleRules.IsPriceAllowed(offer.m_iOriginalPrice, offer.m_iPrice) || offer.m_iFee != RL_HouseSaleRules.Fee(offer.m_iPrice))
		{
			reason = "The price is out of range.";
			return false;
		}
		if (parties.m_Buyer.GetBank() < offer.m_iPrice)
		{
			reason = "The buyer doesn't have enough money in the bank.";
			return false;
		}
		if (parties.m_Buyer.HasOwnedHouse())
		{
			reason = "The buyer already owns a house. Players can own one house at a time.";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsPresent(SCR_ChimeraCharacter character)
	{
		return character && !character.IsDeleted() && character.IsValidCharacter() && RL_MedicalUtils.IsAlive(character) && !character.IsRestrained();
	}

	//------------------------------------------------------------------------------------------------
	//! Alive, free and standing at the title office counter.
	protected bool IsAtCounter(SCR_ChimeraCharacter character, IEntity officeEntity)
	{
		return officeEntity && IsPresent(character) && vector.Distance(character.GetOrigin(), officeEntity.GetOrigin()) <= RL_VehicleSaleRules.COUNTER_RANGE;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasOfferForHouse(string houseId)
	{
		foreach (int id, RL_HouseSaleOffer offer : m_mOffers)
		{
			if (offer.m_sHouseId == houseId) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A buyer answers one offer at a time (their offer screen shows one); RL_VehicleSaleManager asks too.
	bool HasOfferForBuyer(string characterId)
	{
		foreach (int id, RL_HouseSaleOffer offer : m_mOffers)
		{
			if (offer.m_sBuyerId == characterId) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends an offer that did not complete: releases the house and tells everyone.
	protected void EndOffer(RL_HouseSaleOffer offer, string message)
	{
		RL_HouseManager houseManager = RL_HouseManager.GetInstance();
		RL_HouseComponent house;
		if (houseManager) house = houseManager.GetHouseCompByUniqueId(offer.m_sHouseId);
		if (house) house.SetSalePending(false);

		SCR_ChimeraCharacter buyer = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (buyer) buyer.SendHouseSaleOfferClosed(offer.m_iId);

		NotifyParties(offer, "House sale ended: " + message, RL_NotificationType.WARNING);
		Print("[RL_HouseSaleManager] Ended id=" + offer.m_iId + " house=" + offer.m_sHouseId + " reason=" + message);
		m_mOffers.Remove(offer.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyParties(RL_HouseSaleOffer offer, string message, int type)
	{
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(offer.m_sSellerId);
		if (character) character.Notify(message, RL_VehicleSaleRules.NotificationTitle(), 8, type);
		character = RL_Utils.FindCharacterById(offer.m_sBuyerId);
		if (character) character.Notify(message, RL_VehicleSaleRules.NotificationTitle(), 8, type);
		character = RL_Utils.FindCharacterById(offer.m_sClerkId);
		RL_VehicleTitleOfficeAction.NotifyClerk(character, type == RL_NotificationType.SUCCESS, "OFFER NO. " + offer.m_iId, message);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogCheat(notnull SCR_ChimeraCharacter character, string what)
	{
		Print("[RL_HouseSaleManager] Cheater cid=" + character.GetCharacterId() + " " + what, LogLevel.WARNING);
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
		foreach (int id, RL_HouseSaleOffer offer : m_mOffers)
		{
			if (offer.m_eState == RL_EHouseSaleOfferState.OFFERED && now - offer.m_iExpiresAt >= 0)
				expired.Insert(id);
			else if (offer.m_eState == RL_EHouseSaleOfferState.COMPLETING && offer.m_iResolveAttempts == 0 && now - offer.m_iCompletingSince > COMPLETION_WAIT_MS)
				stalled.Insert(id);
		}

		foreach (int id : expired)
		{
			RL_HouseSaleOffer offer = m_mOffers.Get(id);
			if (offer) EndOffer(offer, "The buyer didn't answer in time.");
		}
		foreach (int id : stalled)
		{
			RL_HouseSaleOffer offer = m_mOffers.Get(id);
			if (offer) ScheduleResolve(offer);
		}

		if (m_mOffers.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Sweep);
			m_bSweepRunning = false;
		}
	}
}
