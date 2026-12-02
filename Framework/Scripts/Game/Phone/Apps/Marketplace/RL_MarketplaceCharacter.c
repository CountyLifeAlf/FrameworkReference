//! Market-Bait phone app RPCs. The phone asks for counts and a category's ads, posts and deletes free-text posts;
//! the server checks everything against the requesting character. House and vehicle ads are posted with the sale
//! listing itself (RpcAsk_HouseSaleListing / RpcAsk_VehicleSaleListing).
modded class SCR_ChimeraCharacter
{
	protected static const int MAX_OWN_MARKETPLACE_ADS = 8;

	// Server: last list and post/delete request. Die with the character.
	protected int m_iMarketplaceListTick;
	protected int m_iMarketplacePostTick;

	// Owner client: the last reply, and the house/vehicle ads this player listed this session (they prefill the
	// listing dialog). Die with the character; the own-ads map holds at most MAX_OWN_MARKETPLACE_ADS keys.
	protected int m_iMarketplaceCategory = RL_MarketplaceRules.LIST_COUNTS_ONLY;
	protected ref array<int> m_aMarketplaceCounts;
	protected ref array<int> m_aMarketplaceInts;
	protected ref array<string> m_aMarketplaceTexts;
	protected ref map<string, ref RL_MarketplaceAdText> m_mOwnMarketplaceAds;
	protected ref ScriptInvokerVoid m_OnMarketplaceList;
	protected ref ScriptInvoker m_OnMarketplaceNotice;
	protected bool m_bMarketplaceAppOpen;

	//------------------------------------------------------------------------------------------------
	//! Owner client: the app is showing, so notices go to it instead of the notification feed.
	void SetMarketplaceAppOpen(bool open)
	{
		m_bMarketplaceAppOpen = open;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: fires when a new reply arrives (GetMarketplace*).
	ScriptInvokerVoid GetOnMarketplaceList()
	{
		if (!m_OnMarketplaceList) m_OnMarketplaceList = new ScriptInvokerVoid();
		return m_OnMarketplaceList;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: (bool ok, string message) after a post or delete. Shown as a notification when nobody listens.
	ScriptInvoker GetOnMarketplaceNotice()
	{
		if (!m_OnMarketplaceNotice) m_OnMarketplaceNotice = new ScriptInvoker();
		return m_OnMarketplaceNotice;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: the last reply, or null before the first one arrived.
	int GetMarketplaceCategory() { return m_iMarketplaceCategory; }
	array<int> GetMarketplaceCounts() { return m_aMarketplaceCounts; }
	array<int> GetMarketplaceInts() { return m_aMarketplaceInts; }
	array<string> GetMarketplaceTexts() { return m_aMarketplaceTexts; }

	//------------------------------------------------------------------------------------------------
	protected void LogMarketplaceCheat(string what)
	{
		Print("[RL_MarketplaceCharacter] Cheater cid=" + GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("type", what);
		RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	// List
	//------------------------------------------------------------------------------------------------
	//! Owner client: the counts plus the ads of category (RL_MarketplaceRules.LIST_* for counts only / own ads).
	void RequestMarketplaceList(int category)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_MarketplaceList, category);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MarketplaceList(int category)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MarketplaceList", this);
		if (IsDeleted() || !IsValidCharacter()) return;

		// Quietly ignored: opening a category right after the app is normal.
		int now = System.GetTickCount();
		if (m_iMarketplaceListTick != 0 && now - m_iMarketplaceListTick < RL_MarketplaceRules.LIST_COOLDOWN_MS) return;
		m_iMarketplaceListTick = now;

		if (!RL_MarketplaceRules.IsCategory(category) && category != RL_MarketplaceRules.LIST_MINE && category != RL_MarketplaceRules.LIST_COUNTS_ONLY)
		{
			LogMarketplaceCheat("Market-Bait list category out of range: " + category);
			return;
		}
		SendMarketplaceList(category);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the reply to this character's owner.
	protected void SendMarketplaceList(int category)
	{
		RL_MarketplaceManager manager = RL_MarketplaceManager.GetInstance();
		if (!manager) return;

		array<int> counts = {};
		array<int> ints = {};
		array<string> texts = {};
		manager.Collect(category, GetCharacterId(), counts, ints, texts);
		Rpc(RpcDo_MarketplaceList, category, counts, ints, texts);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MarketplaceList(int category, array<int> counts, array<int> ints, array<string> texts)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (!counts || !ints || !texts) return;

		m_iMarketplaceCategory = category;
		m_aMarketplaceCounts = {};
		m_aMarketplaceCounts.Copy(counts);
		m_aMarketplaceInts = {};
		m_aMarketplaceInts.Copy(ints);
		m_aMarketplaceTexts = {};
		m_aMarketplaceTexts.Copy(texts);
		if (m_OnMarketplaceList) m_OnMarketplaceList.Invoke();
	}

	//------------------------------------------------------------------------------------------------
	// Free-text posts
	//------------------------------------------------------------------------------------------------
	//! Owner client: a new post. price 0 = make an offer. The reply is a notice plus the category's list.
	void RequestMarketplacePost(int category, string title, string description, string location, int price)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_MarketplacePost, category, title, description, location, price);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MarketplacePost(int category, string title, string description, string location, int price)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MarketplacePost", this);
		if (IsDeleted() || !IsValidCharacter()) return;

		int now = System.GetTickCount();
		if (m_iMarketplacePostTick != 0 && now - m_iMarketplacePostTick < RL_MarketplaceRules.POST_COOLDOWN_MS)
		{
			SendMarketplaceNotice(false, "Wait a few seconds before posting again.");
			return;
		}

		// The app only offers post categories and prices it parsed itself.
		if (!RL_MarketplaceRules.IsPostCategory(category))
		{
			LogMarketplaceCheat("Market-Bait post category not allowed: " + category);
			return;
		}
		if (price < 0 || price > RL_MarketplaceRules.MAX_PRICE)
		{
			LogMarketplaceCheat("Market-Bait post price out of range: " + price);
			return;
		}

		RL_MarketplaceManager manager = RL_MarketplaceManager.GetInstance();
		if (!manager) return;

		// Cut to the limits whatever the client sent; the app runs the same checks first.
		RL_MarketplaceAdText text = RL_MarketplaceAdText.Create(title, description, location);
		if (text.m_sTitle.Length() < RL_MarketplaceRules.MIN_TITLE)
		{
			SendMarketplaceNotice(false, "Give your post a title.");
			return;
		}
		if (RL_MarketplaceRules.IsBlocked(text))
		{
			SendMarketplaceNotice(false, "Your post has words that aren't allowed.");
			return;
		}

		m_iMarketplacePostTick = now;
		if (!manager.AddPost(GetCharacterId(), category, text, price))
		{
			SendMarketplaceNotice(false, "You already have " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts. Delete one first.");
			return;
		}

		SendMarketplaceNotice(true, "Posted in " + RL_MarketplaceRules.CategoryName(category) + ".");
		SendMarketplaceList(category);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: deletes one of this player's posts, then refreshes refreshCategory.
	void RequestMarketplaceDelete(string key, int refreshCategory)
	{
		if (IsDeleted()) return;
		Rpc(RpcAsk_MarketplaceDelete, key, refreshCategory);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MarketplaceDelete(string key, int refreshCategory)
	{
		RL_Utils.LogRpcAsk("RpcAsk_MarketplaceDelete", this);
		if (IsDeleted() || !IsValidCharacter()) return;
		if (key.IsEmpty() || key.Length() > RL_MarketplaceRules.MAX_KEY) return;

		int now = System.GetTickCount();
		if (m_iMarketplaceListTick != 0 && now - m_iMarketplaceListTick < RL_MarketplaceRules.LIST_COOLDOWN_MS) return;
		m_iMarketplaceListTick = now;

		RL_MarketplaceManager manager = RL_MarketplaceManager.GetInstance();
		if (!manager) return;

		// Quiet when it's gone already (deleted twice from two phones, or a stale list).
		if (manager.RemovePost(GetCharacterId(), key))
			SendMarketplaceNotice(true, "Post deleted.");
		else
			SendMarketplaceNotice(false, "That post is already gone.");

		if (!RL_MarketplaceRules.IsCategory(refreshCategory) && refreshCategory != RL_MarketplaceRules.LIST_MINE)
			refreshCategory = RL_MarketplaceRules.LIST_COUNTS_ONLY;
		SendMarketplaceList(refreshCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void SendMarketplaceNotice(bool ok, string message)
	{
		Rpc(RpcDo_MarketplaceNotice, ok, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MarketplaceNotice(bool ok, string message)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_bMarketplaceAppOpen && m_OnMarketplaceNotice)
		{
			m_OnMarketplaceNotice.Invoke(ok, message);
			return;
		}

		int type = RL_NotificationType.ERROR;
		if (ok) type = RL_NotificationType.SUCCESS;
		RL_Utils.Notify(message, "MARKET-BAIT", 5, type);
	}

	//------------------------------------------------------------------------------------------------
	// Listing dialog prefill (house / vehicle ads)
	//------------------------------------------------------------------------------------------------
	//! Owner client: remembers the words of an ad this player just sent with a listing.
	void RememberOwnMarketplaceAd(string key, notnull RL_MarketplaceAdText text)
	{
		if (!m_mOwnMarketplaceAds) m_mOwnMarketplaceAds = new map<string, ref RL_MarketplaceAdText>();
		if (!m_mOwnMarketplaceAds.Contains(key) && m_mOwnMarketplaceAds.Count() >= MAX_OWN_MARKETPLACE_ADS) m_mOwnMarketplaceAds.Clear();
		m_mOwnMarketplaceAds.Set(key, text);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: the current words of one of this player's ads, for the listing dialog; null when unknown.
	RL_MarketplaceAdText FindOwnMarketplaceAd(string key)
	{
		if (m_mOwnMarketplaceAds && m_mOwnMarketplaceAds.Contains(key)) return m_mOwnMarketplaceAds.Get(key);
		if (!m_aMarketplaceTexts) return null;

		int count = m_aMarketplaceTexts.Count() / RL_MarketplaceRules.TEXTS_PER_AD;
		for (int i = 0; i < count; i++)
		{
			int t = i * RL_MarketplaceRules.TEXTS_PER_AD;
			if (m_aMarketplaceTexts[t] != key || m_aMarketplaceTexts[t + 5] != GetCharacterId()) continue;

			// The server sends the item name as the title when the seller left it blank.
			string title = m_aMarketplaceTexts[t + 1];
			if (title == m_aMarketplaceTexts[t + 4]) title = string.Empty;
			return RL_MarketplaceAdText.Create(title, m_aMarketplaceTexts[t + 2], m_aMarketplaceTexts[t + 3]);
		}
		return null;
	}
}
