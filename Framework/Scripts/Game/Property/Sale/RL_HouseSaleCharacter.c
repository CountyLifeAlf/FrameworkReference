//! Player-to-player house sale RPCs (RL_HouseSaleRules). Every request is checked on the server against the requesting
//! character; the client never names who acts or what anything costs. The title office itself (RpcAsk_TitleOffice) is in
//! RL_VehicleSaleCharacter and lists the houses too; that layer compiles after this one.
modded class SCR_ChimeraCharacter
{
	protected static const int HOUSE_SALE_COOLDOWN_MS = 1000;
	protected static const int HOUSE_SALE_CHECK_TIMEOUT_MS = 15000;

	// Server: last house sale request and the listing check still waiting on the backend. Die with the character.
	protected int m_iHouseSaleRequestTick;
	protected int m_iHouseSaleCheckTick;

	//------------------------------------------------------------------------------------------------
	//! Server: at most one house sale request per second per character.
	protected bool TryHouseSaleRequest()
	{
		int now = System.GetTickCount();
		if (m_iHouseSaleRequestTick != 0 && now - m_iHouseSaleRequestTick < HOUSE_SALE_COOLDOWN_MS) return false;
		m_iHouseSaleRequestTick = now;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogHouseSaleCheat(string what)
	{
		Print("[RL_HouseSaleCharacter] Cheater cid=" + GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("type", what);
		RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	// Owner: list or unlist the house
	//------------------------------------------------------------------------------------------------
	//! Owner client: price > 0 lists the house (or changes the price), 0 removes the listing. rackId is the house's key rack.
	//! title, description and location are the Marketplace ad (RL_MarketplaceRules); the server cleans them again.
	void RequestHouseSaleListing(RplId rackId, int price, string title = "", string description = "", string location = "", bool acceptFines = false)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_HouseSaleListing, rackId, price, title, description, location, acceptFines);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_HouseSaleListing(RplId rackId, int price, string title, string description, string location, bool acceptFines)
	{
		RL_Utils.LogRpcAsk("RpcAsk_HouseSaleListing", this);
		if (IsDeleted() || !IsValidCharacter() || !TryHouseSaleRequest()) return;
		if (m_iHouseSaleCheckTick != 0 && System.GetTickCount() - m_iHouseSaleCheckTick < HOUSE_SALE_CHECK_TIMEOUT_MS) return;

		IEntity rack = EPF_NetworkUtils.FindEntityByRplId(rackId);
		RL_HouseComponent house = RL_HouseSaleRules.FindHouse(rack);
		if (!house || house.GetHouseId().IsEmpty() || !house.IsPlayerOwner(GetCharacterId().ToInt()))
		{
			Notify("You don't own that house.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (!RL_Utils.WithinDistance(this, rack, RL_HouseSaleRules.LIST_REACH) || !RL_MedicalUtils.IsAlive(this))
		{
			Notify("You're too far from the house's key rack.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}
		if (house.IsSalePending())
		{
			Notify("Your house is in a sale that hasn't finished.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		if (price == 0)
		{
			house.ClearSaleListing();
			RL_MarketplaceManager marketplace = RL_MarketplaceManager.GetInstance();
			if (marketplace) marketplace.RemoveHouseAd(house.GetHouseId());
			Notify("House sale listing removed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.SUCCESS);
			return;
		}

		// The dialog only offers prices inside the floor and the cap of this same purchase price.
		if (!RL_HouseSaleRules.IsPriceAllowed(house.GetBuyPrice(), price))
		{
			if (RL_HouseSaleRules.IsResellable(house.GetBuyPrice())) LogHouseSaleCheat("House sale listing price out of range: " + price);
			Notify("That price isn't allowed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		// Cut to the limits whatever the client sent; the dialog runs the same filter first.
		RL_MarketplaceAdText adText = RL_MarketplaceAdText.Create(title, description, location);
		if (RL_MarketplaceRules.IsBlocked(adText))
		{
			Notify("Your Market-Bait ad has words that aren't allowed.", RL_VehicleSaleRules.NotificationTitle(), 5, RL_NotificationType.ERROR);
			return;
		}

		m_iHouseSaleCheckTick = System.GetTickCount();
		RL_HouseSaleHelper.GetInstance().CheckListing(GetCharacterId(), house.GetHouseId(), price, adText, acceptFines);
	}

	//! Server: the backend answered the listing check.
	void OnHouseSaleListingChecked()
	{
		m_iHouseSaleCheckTick = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Clerk: offer a listed house
	//------------------------------------------------------------------------------------------------
	//! Clerk client: offers the listed house of someone at the counter to another person at the counter.
	void OfferHouseSale(string houseId, string buyerId)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_OfferHouseSale, houseId, buyerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OfferHouseSale(string houseId, string buyerId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_OfferHouseSale", this);
		if (IsDeleted() || !IsValidCharacter() || !TryHouseSaleRequest()) return;
		if (houseId.Length() > 64 || buyerId.Length() > 16) return;

		// Signing out between opening the office and sending is legitimate, so these refusals stay quiet.
		if (!IsGovernment())
		{
			RL_VehicleTitleOfficeAction.NotifyClerk(this, false, "ACCESS DENIED", "Only on-duty government employees can use the title office.");
			return;
		}

		IEntity officeEntity;
		RL_VehicleTitleOfficeAction office;
		if (!RL_VehicleTitleOfficeAction.FindOffice(this, officeEntity, office))
		{
			RL_VehicleTitleOfficeAction.NotifyClerk(this, false, "NOT AT THE COUNTER", "Stand at the title office counter to send an offer.");
			return;
		}

		RL_HouseSaleManager manager = RL_HouseSaleManager.GetInstance();
		if (!manager) return;

		// A sent offer is confirmed by the manager ("OFFER SENT").
		string reason;
		if (!manager.TryCreateOffer(this, houseId, buyerId, reason) && !reason.IsEmpty())
			RL_VehicleTitleOfficeAction.NotifyClerk(this, false, "OFFER NOT SENT", reason);
	}

	//------------------------------------------------------------------------------------------------
	// Buyer: the offer
	//------------------------------------------------------------------------------------------------
	//! Server: shows the offer to this character, the buyer.
	void SendHouseSaleOffer(int offerId, string sellerName, string prefab, string houseId, int price, int fee, string clerkName, int expiresInSeconds)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		Rpc(RpcDo_HouseSaleOffer, offerId, sellerName, prefab, houseId, price, fee, clerkName, expiresInSeconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HouseSaleOffer(int offerId, string sellerName, string prefab, string houseId, int price, int fee, string clerkName, int expiresInSeconds)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_VehicleSaleOfferMenu.ShowHouseOffer(offerId, sellerName, prefab, houseId, price, fee, clerkName, expiresInSeconds);
	}

	//! Server: the offer ended before the buyer answered.
	void SendHouseSaleOfferClosed(int offerId)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		Rpc(RpcDo_HouseSaleOfferClosed, offerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HouseSaleOfferClosed(int offerId)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_VehicleSaleOfferMenu.CloseOffer(offerId);
	}

	//! Buyer client: expectedPrice is the price the offer showed.
	void RespondHouseSaleOffer(int offerId, bool accept, int expectedPrice)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_RespondHouseSaleOffer, offerId, accept, expectedPrice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RespondHouseSaleOffer(int offerId, bool accept, int expectedPrice)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RespondHouseSaleOffer", this);
		if (IsDeleted() || !IsValidCharacter() || !TryHouseSaleRequest()) return;

		RL_HouseSaleManager manager = RL_HouseSaleManager.GetInstance();
		if (manager) manager.Respond(this, offerId, accept, expectedPrice);
	}

	//------------------------------------------------------------------------------------------------
	// Completed sale: the seller's and the buyer's house state, as after a bank sale and a bank purchase
	//------------------------------------------------------------------------------------------------
	//! Server: this character's house was sold to another player.
	void OnHouseSoldToPlayer(string houseId)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		if (GetOwnedHouseId() == houseId)
		{
			ClearHouseBounds();
			ClearOwnedHouseId();
		}
		Rpc(RpcDo_HouseSoldToPlayer);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HouseSoldToPlayer()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		ClearHouseBounds();
		ClearOwnedHouseId();
	}

	//! Server: this character bought a house from another player.
	void OnHouseBoughtFromPlayer(string houseId, vector origin, vector boundsMin, vector boundsMax)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		SetOwnedHouseId(houseId);
		SetHouseBounds(boundsMin, boundsMax);
		Rpc(RpcDo_HouseBoughtFromPlayer, houseId, origin, boundsMin, boundsMax);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HouseBoughtFromPlayer(string houseId, vector origin, vector boundsMin, vector boundsMax)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		SetHouseBounds(boundsMin, boundsMax);
		CreateHouseMarker(origin, houseId, boundsMin, boundsMax);
	}
}
