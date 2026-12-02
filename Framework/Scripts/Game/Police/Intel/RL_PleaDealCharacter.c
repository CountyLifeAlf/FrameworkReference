//! Plea deals and the intelligence they give (see RL_IntelRegistry). Per-player state lives here, so it ends with the
//! character: the suspect's pending offer, the officer's offer cooldown, the intel list request throttle.
modded class SCR_ChimeraCharacter
{
	// Suspect (server): the open offer
	protected int m_iPleaOfficerPlayerId = -1;
	protected string m_sPleaOfficerName;
	protected string m_sPleaOfficerCid;
	protected WorldTimestamp m_PleaOfferedAt;
	// Officer (server)
	protected WorldTimestamp m_PleaLastOffer;
	// Any police (server)
	protected WorldTimestamp m_IntelLastSync;

	//------------------------------------------------------------------------------------------------
	// Officer: offer the deal
	//------------------------------------------------------------------------------------------------
	//! Officer client (RL_OfferPleaDealAction)
	void OfferPleaDeal(SCR_ChimeraCharacter suspect)
	{
		if (!suspect || IsDeleted())
			return;
		Rpc(RpcAsk_OfferPleaDeal, EPF_NetworkUtils.GetRplId(suspect));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OfferPleaDeal(int suspectRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_OfferPleaDeal", this);
		if (IsDeleted() || !IsValidCharacter())
			return;

		WorldTimestamp now = PleaNow();
		if (!now || (m_PleaLastOffer && now.DiffMilliseconds(m_PleaLastOffer) < RL_IntelRules.OFFER_COOLDOWN_MS))
			return;
		m_PleaLastOffer = now;

		if (!RL_IntelRules.CanUseIntel(this))
		{
			Notify("Only on-duty CID, Marshals and Command can offer plea deals.", "PLEA DEAL", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(EPF_NetworkUtils.FindEntityByRplId(suspectRplId));
		if (!suspect || suspect == this || suspect.IsDeleted() || !suspect.IsValidCharacter())
			return;
		// Handcuffed suspects only, never an officer (Blake)
		if (!suspect.IsHandcuffed() || suspect.IsPolice() || !RL_MedicalUtils.IsAlive(suspect))
		{
			Notify("The suspect has to be in handcuffs.", "PLEA DEAL", 5, RL_NotificationType.ERROR);
			return;
		}
		if (vector.Distance(GetOrigin(), suspect.GetOrigin()) > RL_IntelRules.OFFER_RANGE)
			return;
		if (suspect.HasOpenPleaOffer())
		{
			Notify(suspect.GetCharacterName() + " already has a plea deal in front of them.", "PLEA DEAL", 5, RL_NotificationType.WARNING);
			return;
		}
		if (RL_IntelRegistry.SuspectHasDeal(suspect.GetCharacterId()))
		{
			Notify(suspect.GetCharacterName() + " already took a plea deal this session.", "PLEA DEAL", 5, RL_NotificationType.WARNING);
			return;
		}
		if (RL_IntelRegistry.OfficerDealCount(GetCharacterId()) >= RL_IntelRules.MAX_DEALS_PER_OFFICER)
		{
			Notify("You have reached " + RL_IntelRules.MAX_DEALS_PER_OFFICER + " plea deals this session.", "PLEA DEAL", 5, RL_NotificationType.WARNING);
			return;
		}

		if (!RL_IntelRegistry.HasHiddenPlaces())
		{
			Notify("There are no hidden locations on this map.", "PLEA DEAL", 5, RL_NotificationType.WARNING);
			return;
		}
		array<string> keys = {};
		array<string> names = {};
		array<string> categoryIds = {};
		RL_IntelRegistry.GetRevealable(keys, names, categoryIds);
		if (keys.IsEmpty())
		{
			Notify("Every hidden location has already been given up this session.", "PLEA DEAL", 5, RL_NotificationType.WARNING);
			return;
		}

		int officerPlayerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(this);
		suspect.OpenPleaOffer(officerPlayerId, GetCharacterName(), GetCharacterId(), now, keys, names, categoryIds);
		Notify("Plea deal offered to " + suspect.GetCharacterName() + ". Waiting for an answer.", "PLEA DEAL", 6, RL_NotificationType.PRIMARY);
	}

	//------------------------------------------------------------------------------------------------
	// Suspect: the offer
	//------------------------------------------------------------------------------------------------
	protected WorldTimestamp PleaNow()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return null;
		return world.GetServerTimestamp();
	}

	//------------------------------------------------------------------------------------------------
	//! Server
	bool HasOpenPleaOffer()
	{
		if (m_iPleaOfficerPlayerId < 0 || !m_PleaOfferedAt)
			return false;
		WorldTimestamp now = PleaNow();
		if (now && now.DiffMilliseconds(m_PleaOfferedAt) > RL_IntelRules.OFFER_SECONDS * 1000)
		{
			ClearPleaOffer();
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearPleaOffer()
	{
		m_iPleaOfficerPlayerId = -1;
		m_sPleaOfficerName = "";
		m_sPleaOfficerCid = "";
		m_PleaOfferedAt = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: shows the offer to this character, the suspect
	void OpenPleaOffer(int officerPlayerId, string officerName, string officerCid, WorldTimestamp now, array<string> keys, array<string> names, array<string> categoryIds)
	{
		if (!Replication.IsServer() || IsDeleted())
			return;
		m_iPleaOfficerPlayerId = officerPlayerId;
		m_sPleaOfficerName = officerName;
		m_sPleaOfficerCid = officerCid;
		m_PleaOfferedAt = now;
		Rpc(RpcDo_PleaOffer, officerName, keys, names, categoryIds, RL_IntelRules.OFFER_SECONDS);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PleaOffer(string officerName, array<string> keys, array<string> names, array<string> categoryIds, int expiresInSeconds)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_PleaDealMenu.ShowOffer(officerName, keys, names, categoryIds, expiresInSeconds);
	}

	//------------------------------------------------------------------------------------------------
	//! Suspect client: accept with the chosen place, or decline (key empty)
	void RespondPleaDeal(bool accept, string key)
	{
		if (IsDeleted())
			return;
		Rpc(RpcAsk_RespondPleaDeal, accept, key);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RespondPleaDeal(bool accept, string key)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RespondPleaDeal", this);
		if (IsDeleted() || !IsValidCharacter() || !HasOpenPleaOffer())
			return;

		int officerPlayerId = m_iPleaOfficerPlayerId;
		string officerName = m_sPleaOfficerName;
		string officerCid = m_sPleaOfficerCid;
		ClearPleaOffer();
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(GetGame().GetPlayerManager().GetPlayerControlledEntity(officerPlayerId));

		if (!accept)
		{
			if (officer)
				officer.Notify(GetCharacterName() + " declined the plea deal.", "PLEA DEAL", 6, RL_NotificationType.WARNING);
			return;
		}

		if (key.Length() > 32)
			return;
		// Limits again: another deal may have landed while this one was open
		if (RL_IntelRegistry.SuspectHasDeal(GetCharacterId()) || RL_IntelRegistry.OfficerDealCount(officerCid) >= RL_IntelRules.MAX_DEALS_PER_OFFICER)
		{
			Notify("The deal can no longer be recorded.", "PLEA DEAL", 6, RL_NotificationType.WARNING);
			if (officer)
				officer.Notify("The plea deal with " + GetCharacterName() + " hit the session limit and was not recorded.", "PLEA DEAL", 6, RL_NotificationType.WARNING);
			return;
		}
		RL_IntelEntry entry = RL_IntelRegistry.Reveal(key, officerName, officerCid, GetCharacterName(), GetCharacterId());
		if (!entry)
		{
			// Someone else gave the same place up a moment earlier
			Notify("That location was already given up. The deal was not recorded.", "PLEA DEAL", 6, RL_NotificationType.WARNING);
			if (officer)
				officer.Notify(GetCharacterName() + " accepted, but named a location that was already known.", "PLEA DEAL", 6, RL_NotificationType.WARNING);
			return;
		}

		Notify("Your plea deal was recorded.", "PLEA DEAL", 6, RL_NotificationType.PRIMARY);
		LogPleaDeal(entry, officer);
		BroadcastIntel(entry);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: player_logs on the suspect ("Plea Deal") and the officer ("Plea Deal Offered"), plus the server log
	protected void LogPleaDeal(RL_IntelEntry entry, SCR_ChimeraCharacter officer)
	{
		string officerId = "";
		if (officer)
			officerId = officer.GetCharacterId();

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", entry.m_sName);
		jsonData.WriteValue("category", entry.m_sCategoryId);
		jsonData.WriteValue("position", entry.m_vPos.ToString());
		jsonData.WriteValue("officer", entry.m_sOfficer);
		jsonData.WriteValue("officerCid", officerId);
		jsonData.WriteValue("suspect", entry.m_sSuspect);
		jsonData.WriteValue("suspectCid", GetCharacterId());
		string data = jsonData.SaveToString();

		RL_CharacterDbHelper helper = RL_CharacterDbHelper.GetInstance();
		if (helper)
		{
			helper.PlayerLog(GetCharacterId(), "Plea Deal", data);
			if (!officerId.IsEmpty())
				helper.PlayerLog(officerId, "Plea Deal Offered", data);
		}
		Print("[RL_Intel] Plea deal: " + entry.m_sSuspect + " (" + GetCharacterId() + ") gave up " + entry.m_sName + " to " + entry.m_sOfficer);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every officer's map gets the place; CID, Marshals and Command are told to check the MDT
	protected static void BroadcastIntel(RL_IntelEntry entry)
	{
		array<ref RL_IntelEntry> one = {};
		one.Insert(entry);
		foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters())
		{
			if (!character || character.IsDeleted() || !character.IsPolice())
				continue;
			character.SendIntel(false, one);
			if (RL_IntelRules.CanUseIntel(character))
				character.Notify("New intel from a plea deal: " + entry.m_sName + ". It is on your map and in the MDT Intelligence app.", "INTELLIGENCE", 8, RL_NotificationType.PRIMARY);
			else
				character.Notify("New intel: " + entry.m_sName + " is now on your map.", "INTELLIGENCE", 6, RL_NotificationType.PRIMARY);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Intel list to police clients
	//------------------------------------------------------------------------------------------------
	//! Police client: asks for the whole list (map open, MDT)
	void RequestIntelSync()
	{
		if (IsDeleted() || !IsPolice())
			return;
		Rpc(RpcAsk_IntelSync);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_IntelSync()
	{
		RL_Utils.LogRpcAsk("RpcAsk_IntelSync", this);
		if (IsDeleted() || !IsPolice())
			return;
		WorldTimestamp now = PleaNow();
		if (!now || (m_IntelLastSync && now.DiffMilliseconds(m_IntelLastSync) < RL_IntelRules.SYNC_COOLDOWN_MS))
			return;
		m_IntelLastSync = now;
		SendIntel(true, RL_IntelRegistry.GetServerEntries());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: replace the client's list, or add to it
	void SendIntel(bool replace, array<ref RL_IntelEntry> entries)
	{
		if (!Replication.IsServer() || IsDeleted())
			return;
		array<string> keys = {};
		array<string> names = {};
		array<string> categoryIds = {};
		array<string> times = {};
		array<int> unixTimes = {};
		array<string> officers = {};
		array<string> suspects = {};
		foreach (RL_IntelEntry entry : entries)
		{
			keys.Insert(entry.m_sKey);
			names.Insert(entry.m_sName);
			categoryIds.Insert(entry.m_sCategoryId);
			times.Insert(entry.m_sTime);
			unixTimes.Insert(entry.m_iUnixTime);
			officers.Insert(entry.m_sOfficer);
			suspects.Insert(entry.m_sSuspect);
		}
		Rpc(RpcDo_IntelList, replace, keys, names, categoryIds, times, unixTimes, officers, suspects);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_IntelList(bool replace, array<string> keys, array<string> names, array<string> categoryIds, array<string> times,
		array<int> unixTimes, array<string> officers, array<string> suspects)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		RL_IntelRegistry.ClientApply(replace, keys, names, categoryIds, times, unixTimes, officers, suspects);
	}
}
