modded class SCR_ChimeraCharacter {
	protected static const int CITY_FEED_COOLDOWN_MS = 5000;
	protected static const string GOVERNMENT_FACTION = "Government";

	//! Local tick of the last Chatter-Bait post; separate from the shared IsSpamming gameplay timer
	protected int m_iLastCityFeedPostTick = -1;

	//! Signed into Government (courthouse sign-in uses this faction name) with a positive rank
	bool IsGovernment() { return (m_sCFaction == GOVERNMENT_FACTION && m_iCFactionRank > 0); }

	//! New-player status from the playtime loaded at join. Safe on the owner's game, unlike IsNewPlayer(),
	//! which subtracts the server's tick (m_iConnectedAt) from the local tick. Updates on relog/restart.
	bool IsNewPlayerAtJoin() { return m_iTotalPlayTime < NewPlayerPlayTime; }

	bool IsCityFeedOnCooldown() {
		if (m_iLastCityFeedPostTick < 0) return false;
		return (System.GetTickCount() - m_iLastCityFeedPostTick) < CITY_FEED_COOLDOWN_MS;
	}

	void MarkCityFeedPosted() { m_iLastCityFeedPostTick = System.GetTickCount(); }
}
