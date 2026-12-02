//! Server: one Marketplace ad. A house or vehicle ad holds IDs only and every read re-resolves the house or vehicle
//! and checks its listing still stands, so it never outlives the listing; a free-text post stands until it's deleted.
class RL_MarketplaceAd
{
	string m_sKey;
	int m_iCategory;
	bool m_bPost;				// free-text post (the categories from Guns on)
	string m_sHouseId;			// house ads
	RplId m_VehicleRplId;		// vehicle ads: finds the live entity
	int m_iVehicleId;			// vehicle ads: the VID, its identity
	int m_iPrice;				// posts: 0 = make an offer (house/vehicle ads read the live asking price)
	string m_sSellerId;
	string m_sItemName;
	ref RL_MarketplaceAdText m_Text;
}

//! Server only. Ads are kept oldest first. Bounded: one ad per key, at most RL_MarketplaceRules.MAX_POSTS_PER_PLAYER
//! posts per seller and RL_MarketplaceRules.MAX_ADS in all (the oldest goes when full). House and vehicle ads go with
//! their listing (removed on unlist, pruned on the next read once the house or vehicle is gone, sold, stored or no
//! longer listed by the seller); posts go when their seller deletes them. Nothing persists: empty after a restart.
class RL_MarketplaceManager
{
	protected static ref RL_MarketplaceManager s_Instance;

	protected ref array<ref RL_MarketplaceAd> m_aAds = {};
	protected int m_iNextPostId = 1;

	//------------------------------------------------------------------------------------------------
	static RL_MarketplaceManager GetInstance()
	{
		if (!Replication.IsServer()) return null;
		if (!s_Instance) s_Instance = new RL_MarketplaceManager();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! The house was just listed (or its listing changed) by sellerId.
	void PostHouseAd(notnull RL_HouseComponent house, string sellerId, notnull RL_MarketplaceAdText text)
	{
		RL_MarketplaceAd ad = new RL_MarketplaceAd();
		ad.m_sKey = RL_MarketplaceRules.HouseKey(house.GetHouseId());
		ad.m_iCategory = RL_MarketplaceRules.CATEGORY_HOUSES;
		ad.m_sHouseId = house.GetHouseId();
		ad.m_sSellerId = sellerId;
		ad.m_sItemName = RL_HouseSaleRules.HouseName(EPF_Utils.GetPrefabName(house.GetOwner()));
		ad.m_Text = text;
		Insert(ad);
	}

	//------------------------------------------------------------------------------------------------
	//! The vehicle was just listed (or its listing changed) by sellerId.
	void PostVehicleAd(notnull RL_VehicleManagerComponent manager, RplId vehicleRplId, string sellerId, notnull RL_MarketplaceAdText text)
	{
		IEntity vehicle = manager.GetOwner();
		if (!vehicle) return;

		RL_MarketplaceAd ad = new RL_MarketplaceAd();
		ad.m_sKey = RL_MarketplaceRules.VehicleKey(manager.GetGarageId());
		ad.m_iCategory = RL_MarketplaceRules.CATEGORY_VEHICLES;
		ad.m_VehicleRplId = vehicleRplId;
		ad.m_iVehicleId = manager.GetGarageId();
		ad.m_sSellerId = sellerId;
		ad.m_sItemName = RL_VehicleSaleRules.VehicleName(RL_ShopUtils.ExtractEntityPrefabName(vehicle));
		ad.m_Text = text;
		Insert(ad);
	}

	//------------------------------------------------------------------------------------------------
	void RemoveHouseAd(string houseId)
	{
		Remove(RL_MarketplaceRules.HouseKey(houseId));
	}

	//------------------------------------------------------------------------------------------------
	void RemoveVehicleAd(int vehicleId)
	{
		Remove(RL_MarketplaceRules.VehicleKey(vehicleId));
	}

	//------------------------------------------------------------------------------------------------
	//! The seller's free-text posts (online or not).
	int CountPosts(string sellerId)
	{
		int count;
		foreach (RL_MarketplaceAd ad : m_aAds)
		{
			if (ad && ad.m_bPost && ad.m_sSellerId == sellerId) count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! A free-text post; the caller checked the category, text and price. False when the seller is at the limit.
	bool AddPost(string sellerId, int category, notnull RL_MarketplaceAdText text, int price)
	{
		if (CountPosts(sellerId) >= RL_MarketplaceRules.MAX_POSTS_PER_PLAYER) return false;

		RL_MarketplaceAd ad = new RL_MarketplaceAd();
		ad.m_sKey = RL_MarketplaceRules.PostKey(m_iNextPostId);
		m_iNextPostId++;
		ad.m_iCategory = category;
		ad.m_bPost = true;
		ad.m_iPrice = price;
		ad.m_sSellerId = sellerId;
		ad.m_sItemName = RL_MarketplaceRules.CategoryName(category);
		ad.m_Text = text;
		Insert(ad);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes one of the seller's own free-text posts; false when there is no such post.
	bool RemovePost(string sellerId, string key)
	{
		for (int i = m_aAds.Count() - 1; i >= 0; i--)
		{
			RL_MarketplaceAd ad = m_aAds[i];
			if (!ad || ad.m_sKey != key) continue;
			if (!ad.m_bPost || ad.m_sSellerId != sellerId) return false;
			m_aAds.RemoveOrdered(i);
			Print("[RL_MarketplaceManager] Post removed key=" + key + " cid=" + sellerId + " ads=" + m_aAds.Count());
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! counts: RL_MarketplaceRules.CATEGORY_COUNT visible ads per category, then the viewer's own post count.
	//! ints/texts: newest first, at most MAX_LIST ads of category (or the viewer's own for LIST_MINE, none for
	//! LIST_COUNTS_ONLY); layout in RL_MarketplaceRules (INTS_PER_AD, TEXTS_PER_AD). Only listings that stand and
	//! sellers who are in the server are shown; stale house/vehicle ads are removed on the way.
	void Collect(int category, string viewerId, notnull array<int> counts, notnull array<int> ints, notnull array<string> texts)
	{
		counts.Clear();
		for (int c = 0; c <= RL_MarketplaceRules.CATEGORY_COUNT; c++)
			counts.Insert(0);

		EPF_PersistenceManager persistence = EPF_PersistenceManager.GetInstance();
		if (!persistence) return;

		int shown;
		for (int i = m_aAds.Count() - 1; i >= 0; i--)
		{
			RL_MarketplaceAd ad = m_aAds[i];
			int price;
			bool hidden;
			if (!ad || !ResolveListing(ad, price, hidden))
			{
				m_aAds.RemoveOrdered(i);
				continue;
			}

			bool mine = ad.m_sSellerId == viewerId;
			if (mine && ad.m_bPost) counts[RL_MarketplaceRules.CATEGORY_COUNT] = counts[RL_MarketplaceRules.CATEGORY_COUNT] + 1;
			if (hidden) continue;

			// Offline sellers are hidden (Blake, 2026-11-06); the ad stays and shows again when they're back.
			if (!mine)
			{
				SCR_ChimeraCharacter seller = SCR_ChimeraCharacter.Cast(persistence.FindEntityByPersistentId(ad.m_sSellerId));
				if (!seller || seller.IsDeleted()) continue;
			}
			counts[ad.m_iCategory] = counts[ad.m_iCategory] + 1;

			bool wanted = ad.m_iCategory == category || (category == RL_MarketplaceRules.LIST_MINE && mine);
			if (!wanted || shown >= RL_MarketplaceRules.MAX_LIST) continue;

			string title = ad.m_Text.m_sTitle;
			if (title.IsEmpty()) title = ad.m_sItemName;
			int isPost;
			if (ad.m_bPost) isPost = 1;

			ints.Insert(ad.m_iCategory);
			ints.Insert(price);
			ints.Insert(isPost);
			texts.Insert(ad.m_sKey);
			texts.Insert(title);
			texts.Insert(ad.m_Text.m_sDescription);
			texts.Insert(ad.m_Text.m_sLocation);
			texts.Insert(ad.m_sItemName);
			texts.Insert(ad.m_sSellerId);
			shown++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! False when the ad is stale: the house or vehicle is gone or its listing is no longer the seller's.
	//! hidden: the listing stands but is in a sale that hasn't finished.
	protected bool ResolveListing(notnull RL_MarketplaceAd ad, out int price, out bool hidden)
	{
		if (ad.m_bPost)
		{
			price = ad.m_iPrice;
			return true;
		}

		if (ad.m_iCategory == RL_MarketplaceRules.CATEGORY_HOUSES)
		{
			RL_HouseManager houseManager = RL_HouseManager.GetInstance();
			if (!houseManager) return false;
			RL_HouseComponent house = houseManager.GetHouseCompByUniqueId(ad.m_sHouseId);
			if (!house || !house.HasValidSaleListing() || !house.IsPlayerOwner(ad.m_sSellerId.ToInt())) return false;
			price = house.GetSaleAskingPrice();
			hidden = house.IsSalePending();
			return true;
		}

		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(ad.m_VehicleRplId);
		if (!vehicle || vehicle.IsDeleted()) return false;
		RL_VehicleManagerComponent manager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!manager || manager.GetGarageId() != ad.m_iVehicleId || !manager.HasValidSaleListing() || manager.GetOwnerId() != ad.m_sSellerId) return false;
		price = manager.GetSaleAskingPrice();
		hidden = manager.IsSalePending();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Insert(notnull RL_MarketplaceAd ad)
	{
		Remove(ad.m_sKey);
		while (m_aAds.Count() >= RL_MarketplaceRules.MAX_ADS)
			m_aAds.RemoveOrdered(0);
		m_aAds.Insert(ad);
		Print("[RL_MarketplaceManager] Ad posted key=" + ad.m_sKey + " category=" + ad.m_iCategory + " cid=" + ad.m_sSellerId + " ads=" + m_aAds.Count());
	}

	//------------------------------------------------------------------------------------------------
	protected void Remove(string key)
	{
		for (int i = m_aAds.Count() - 1; i >= 0; i--)
		{
			if (m_aAds[i] && m_aAds[i].m_sKey == key) m_aAds.RemoveOrdered(i);
		}
	}
}
