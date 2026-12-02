//! Player-to-player vehicle sale RPCs (RL_VehicleSaleRules). Every request is checked on the server against
//! the requesting character; the client never names who acts or what anything costs.
modded class SCR_ChimeraCharacter
{
	protected static const int VEHICLE_SALE_COOLDOWN_MS = 1000;
	protected static const int VEHICLE_SALE_CHECK_TIMEOUT_MS = 15000;

	// Server: last sale request and the listing check still waiting on the backend. Die with the character.
	protected int m_iVehicleSaleRequestTick;
	protected int m_iVehicleSaleCheckTick;

	//------------------------------------------------------------------------------------------------
	//! Server: at most one sale request per second per character.
	protected bool TryVehicleSaleRequest()
	{
		int now = System.GetTickCount();
		if (m_iVehicleSaleRequestTick != 0 && now - m_iVehicleSaleRequestTick < VEHICLE_SALE_COOLDOWN_MS) return false;
		m_iVehicleSaleRequestTick = now;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogVehicleSaleCheat(string what)
	{
		Print("[RL_VehicleSaleCharacter] Cheater cid=" + GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("type", what);
		RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	// Owner: list or unlist a vehicle
	//------------------------------------------------------------------------------------------------
	//! Owner client: price > 0 lists the vehicle (or changes the price), 0 removes the listing.
	//! title, description and location are the Marketplace ad (RL_MarketplaceRules); the server cleans them again.
	//! acceptFines: the owner accepted that their unpaid fines are paid from the sale (the dialog shows them).
	void RequestVehicleSaleListing(RplId vehicleId, int price, string title = "", string description = "", string location = "", bool acceptFines = false)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_VehicleSaleListing, vehicleId, price, title, description, location, acceptFines);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_VehicleSaleListing(RplId vehicleId, int price, string title, string description, string location, bool acceptFines)
	{
		RL_Utils.LogRpcAsk("RpcAsk_VehicleSaleListing", this);
		if (IsDeleted() || !IsValidCharacter() || !TryVehicleSaleRequest()) return;
		if (m_iVehicleSaleCheckTick != 0 && System.GetTickCount() - m_iVehicleSaleCheckTick < VEHICLE_SALE_CHECK_TIMEOUT_MS) return;

		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleId);
		RL_VehicleManagerComponent manager;
		if (vehicle && !vehicle.IsDeleted()) manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!manager || manager.GetGarageId() <= 0 || !manager.IsOwner(this))
		{
			Notify("You don't own that vehicle.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (!RL_Utils.WithinDistance(this, vehicle, RL_VehicleSaleRules.LIST_REACH) || !RL_MedicalUtils.IsAlive(this))
		{
			Notify("You're too far from the vehicle.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (manager.IsSalePending())
		{
			Notify("That vehicle is in a sale that hasn't finished.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		if (price == 0)
		{
			manager.ClearSaleListing();
			RL_MarketplaceManager marketplace = RL_MarketplaceManager.GetInstance();
			if (marketplace) marketplace.RemoveVehicleAd(manager.GetGarageId());
			Notify("Sale listing removed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.SUCCESS);
			return;
		}

		// The dialog only offers prices inside the floor and the cap of this same purchase price.
		if (!RL_VehicleSaleRules.IsPriceAllowed(manager.GetVehiclePrice(), price))
		{
			if (manager.GetVehiclePrice() > 0) LogVehicleSaleCheat("Vehicle sale listing price out of range: " + price);
			Notify("That price isn't allowed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (manager.IsOnTowTruck())
		{
			Notify("Take the vehicle off the tow truck first.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (RL_VehicleSaleRules.HasGovernmentPlate(vehicle))
		{
			Notify(RL_VehicleSaleRules.GovernmentPlateProblem(), RL_VehicleSaleRules.NotificationTitle(), 6, RL_NotificationType.ERROR);
			return;
		}

		// Cut to the limits whatever the client sent; the dialog runs the same filter first.
		RL_MarketplaceAdText adText = RL_MarketplaceAdText.Create(title, description, location);
		if (RL_MarketplaceRules.IsBlocked(adText))
		{
			Notify("Your Market-Bait ad has words that aren't allowed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		m_iVehicleSaleCheckTick = System.GetTickCount();
		RL_VehicleSaleHelper.GetInstance().CheckListing(GetCharacterId(), vehicleId, manager.GetGarageId(), price, adText, acceptFines);
	}

	//! Server: the backend answered the listing check.
	void OnVehicleSaleListingChecked()
	{
		m_iVehicleSaleCheckTick = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Clerk: the title office
	//------------------------------------------------------------------------------------------------
	//! Clerk client: asks for the listed vehicles in the lot, the listed houses and the people at the counter (opens or refreshes the office).
	void RequestTitleOffice()
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_TitleOffice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_TitleOffice()
	{
		RL_Utils.LogRpcAsk("RpcAsk_TitleOffice", this);
		if (IsDeleted() || !IsValidCharacter() || !TryVehicleSaleRequest()) return;

		// Signing out between opening the prompt and using it is legitimate, so these refusals stay quiet.
		if (!IsGovernment())
		{
			SendTitleOfficeNotice(false, "ACCESS DENIED", "Only on-duty government employees can use the title office.");
			return;
		}

		IEntity officeEntity;
		RL_VehicleTitleOfficeAction office;
		if (!RL_VehicleTitleOfficeAction.FindOffice(this, officeEntity, office))
		{
			SendTitleOfficeNotice(false, "NOT AT THE COUNTER", "Stand at the title office counter to use the title office.");
			return;
		}

		RL_VehicleSaleManager manager = RL_VehicleSaleManager.GetInstance();
		if (!manager) return;

		array<int> vehicleInts = {};
		array<string> vehicleTexts = {};
		array<string> peopleIds = {};
		array<string> peopleNames = {};
		manager.CollectOffice(this, officeEntity, office, vehicleInts, vehicleTexts, peopleIds, peopleNames);

		array<int> houseInts = {};
		array<string> houseTexts = {};
		RL_HouseSaleManager houseSales = RL_HouseSaleManager.GetInstance();
		if (houseSales) houseSales.CollectOffice(peopleIds, houseInts, houseTexts);
		Rpc(RpcDo_TitleOffice, vehicleInts, vehicleTexts, houseInts, houseTexts, peopleIds, peopleNames);
	}

	//! vehicleInts per vehicle: VID, asking price, purchase price, seller at the counter (1/0), seller's unpaid fines at listing.
	//! vehicleTexts per vehicle: prefab, plate, seller name, seller character ID.
	//! houseInts per house: asking price, purchase price, seller's unpaid fines at listing. houseTexts per house: house ID,
	//! prefab, seller name, seller character ID.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TitleOffice(array<int> vehicleInts, array<string> vehicleTexts, array<int> houseInts, array<string> houseTexts, array<string> peopleIds, array<string> peopleNames)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_VehicleTitleOfficeMenu.ShowOffice(vehicleInts, vehicleTexts, houseInts, houseTexts, peopleIds, peopleNames);
	}

	//! Server: a result or refusal for the clerk. Shown on the title office when it is open, otherwise as a notification.
	void SendTitleOfficeNotice(bool ok, string title, string message)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		Rpc(RpcDo_TitleOfficeNotice, ok, title, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TitleOfficeNotice(bool ok, string title, string message)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_VehicleTitleOfficeMenu.ShowServerNotice(ok, title, message)) return;

		int type = RL_NotificationType.ERROR;
		if (ok) type = RL_NotificationType.SUCCESS;
		RL_Utils.Notify(message, RL_VehicleSaleRules.NotificationTitle(), 8, type);
	}

	//------------------------------------------------------------------------------------------------
	//! Clerk client: offers the listed vehicle (by VID) in the lot to one person at the counter.
	void OfferVehicleSale(int vehicleId, string buyerId)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_OfferVehicleSale, vehicleId, buyerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OfferVehicleSale(int vehicleId, string buyerId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_OfferVehicleSale", this);
		if (IsDeleted() || !IsValidCharacter() || !TryVehicleSaleRequest()) return;
		if (buyerId.Length() > 16) return;

		if (!IsGovernment())
		{
			SendTitleOfficeNotice(false, "ACCESS DENIED", "Only on-duty government employees can use the title office.");
			return;
		}

		IEntity officeEntity;
		RL_VehicleTitleOfficeAction office;
		if (!RL_VehicleTitleOfficeAction.FindOffice(this, officeEntity, office))
		{
			SendTitleOfficeNotice(false, "NOT AT THE COUNTER", "Stand at the title office counter to send an offer.");
			return;
		}

		RL_VehicleSaleManager manager = RL_VehicleSaleManager.GetInstance();
		if (!manager) return;

		// A sent offer is confirmed by the manager (SendTitleOfficeNotice "OFFER SENT").
		string reason;
		if (!manager.TryCreateOffer(this, office, vehicleId, buyerId, reason) && !reason.IsEmpty())
			SendTitleOfficeNotice(false, "OFFER NOT SENT", reason);
	}

	//------------------------------------------------------------------------------------------------
	// Buyer: the offer
	//------------------------------------------------------------------------------------------------
	//! Server: shows the offer to this character, the buyer.
	void SendVehicleSaleOffer(int offerId, string sellerName, string prefab, string plate, int price, int fee, string clerkName, int expiresInSeconds)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		Rpc(RpcDo_VehicleSaleOffer, offerId, sellerName, prefab, plate, price, fee, clerkName, expiresInSeconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_VehicleSaleOffer(int offerId, string sellerName, string prefab, string plate, int price, int fee, string clerkName, int expiresInSeconds)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_VehicleSaleOfferMenu.ShowOffer(offerId, sellerName, prefab, plate, price, fee, clerkName, expiresInSeconds);
	}

	//! Server: the offer ended before the buyer answered.
	void SendVehicleSaleOfferClosed(int offerId)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		Rpc(RpcDo_VehicleSaleOfferClosed, offerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_VehicleSaleOfferClosed(int offerId)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_VehicleSaleOfferMenu.CloseOffer(offerId);
	}

	//! Buyer client: expectedPrice is the price the offer showed.
	void RespondVehicleSaleOffer(int offerId, bool accept, int expectedPrice)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_RespondVehicleSaleOffer, offerId, accept, expectedPrice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RespondVehicleSaleOffer(int offerId, bool accept, int expectedPrice)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RespondVehicleSaleOffer", this);
		if (IsDeleted() || !IsValidCharacter() || !TryVehicleSaleRequest()) return;

		RL_VehicleSaleManager manager = RL_VehicleSaleManager.GetInstance();
		if (manager) manager.Respond(this, offerId, accept, expectedPrice);
	}
}
