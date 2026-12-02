modded class SCR_ChimeraCharacter
{
	protected ref ScriptInvoker m_OnPerkPointsLoaded;

	protected ref ScriptInvoker m_OnPerkPurchased;

	ScriptInvoker GetOnPerkPointsLoaded()
	{
		if (!m_OnPerkPointsLoaded) m_OnPerkPointsLoaded = new ScriptInvoker();
		return m_OnPerkPointsLoaded;
	}

	ScriptInvoker GetOnPerkPurchased()
	{
		if (!m_OnPerkPurchased) m_OnPerkPurchased = new ScriptInvoker();
		return m_OnPerkPurchased;
	}

	int GetPerkTier(string perkId)
	{
		if (perkId.IsEmpty() || !m_aPerkChainIds || !m_aPerkTierLevels)
			return 0;

		int idx = m_aPerkChainIds.Find(perkId);
		if (idx < 0 || idx >= m_aPerkTierLevels.Count())
			return 0;

		return m_aPerkTierLevels[idx];
	}

	bool HasPerk(string perkId)
	{
		return GetPerkTier(perkId) >= 1;
	}

	bool HasPerkTier(string perkId, int minTier)
	{
		return GetPerkTier(perkId) >= minTier;
	}

	int GetActivePerkTier(string perkId)
	{
		int tier = GetPerkTier(perkId);
		if (tier < 1) return 0;

		RL_PerkDefinition def = RL_PerksRegistry.GetInstance().GetById(perkId);
		if (!def) return 0;
		if (!RL_PerksUtils.IsAccessibleByFaction(def, this)) return 0;

		return tier;
	}

	protected void SetPerkTier(string perkId, int tierLevel)
	{
		if (perkId.IsEmpty()) return;
		if (!m_aPerkChainIds) m_aPerkChainIds = new array<string>();
		if (!m_aPerkTierLevels) m_aPerkTierLevels = new array<int>();

		int idx = m_aPerkChainIds.Find(perkId);
		if (idx < 0)
		{
			m_aPerkChainIds.Insert(perkId);
			m_aPerkTierLevels.Insert(tierLevel);
		}
		else
		{
			m_aPerkTierLevels[idx] = tierLevel;
		}
	}

	void LoadPerkTiersFromAccount(RL_CharacterAccount account)
	{
		m_aPerkChainIds = new array<string>();
		m_aPerkTierLevels = new array<int>();
		if (!account) return;

		array<ref RL_PerkOwnedEntry> entries = account.GetPerkTiers();
		if (!entries) return;

		foreach (RL_PerkOwnedEntry entry : entries)
		{
			if (!entry || entry.perkId.IsEmpty() || entry.tier <= 0) continue;
			m_aPerkChainIds.Insert(entry.perkId);
			m_aPerkTierLevels.Insert(entry.tier);
		}
	}

	void GetAvailablePerkPoints()
	{
		Rpc(RpcAsk_GetAvailablePerkPoints);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GetAvailablePerkPoints()
	{
		RL_Utils.LogRpcAsk("RpcAsk_GetAvailablePerkPoints", this);
		if (IsDeleted()) return;
		RL_PerksDbHelper perksHelper = RL_PerksDbHelper.GetInstance();
		perksHelper.GetCharacterPerkPoints(GetCharacterId(), this, "GetAvailablePerkPointsCallback");
	}

	void GetAvailablePerkPointsCallback(bool success, string results)
	{
		if (IsDeleted()) return;
		Rpc(RpcDo_GetAvailablePerkPointsCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetAvailablePerkPointsCallback(bool success, string results)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (!success) return;

		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(results)) return;

		int total;
		int spent;
		int available;
		jsonCtx.ReadValue("perkPointsTotal", total);
		jsonCtx.ReadValue("perkPointsSpent", spent);
		jsonCtx.ReadValue("perkPointsAvailable", available);

		if (m_OnPerkPointsLoaded)
			m_OnPerkPointsLoaded.Invoke(total, spent, available);
	}

	void PurchasePerk(string perkId, int tierLevel)
	{
		Rpc(RpcAsk_PurchasePerk, perkId, tierLevel);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PurchasePerk(string perkId, int tierLevel)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PurchasePerk", this);
		if (IsDeleted()) return;

		RL_PerkDefinition perkDef = RL_PerksRegistry.GetInstance().GetById(perkId);
		if (!perkDef || !CanPurchaseTier(perkDef, tierLevel))
		{
			Rpc(RpcDo_PurchasePerkCallback, false, perkId, tierLevel, 0);
			return;
		}

		RL_PerkTier tier = perkDef.GetTier(tierLevel);
		if (!tier)
		{
			Rpc(RpcDo_PurchasePerkCallback, false, perkId, tierLevel, 0);
			return;
		}

		RL_PerksDbHelper perksHelper = RL_PerksDbHelper.GetInstance();
		RL_PurchasePerkContext context = new RL_PurchasePerkContext(perkId, tierLevel);
		perksHelper.PurchasePerkTier(GetCharacterId(), perkId, tierLevel, tier.perkPointCost, this, "PurchasePerkCallback", context);
	}

	void PurchasePerkCallback(bool success, string results, Managed context)
	{
		if (IsDeleted()) return;
		RL_PurchasePerkContext typedContext = RL_PurchasePerkContext.Cast(context);
		if (!typedContext) return;

		string perkId = typedContext.perkId;
		int tierLevel = typedContext.tierLevel;

		int perkCost = 0;
		if (success)
		{
			SetPerkTier(perkId, tierLevel);
			Replication.BumpMe();

			RL_PerkTier tier = RL_PerksRegistry.GetInstance().GetTier(perkId, tierLevel);
			if (tier) perkCost = tier.perkPointCost;

			// A claimed skill rank (Level Up): tell the player and play the level-up chime for them alone
			RL_PerkDefinition rankDef = RL_PerksRegistry.GetInstance().GetById(perkId);
			if (rankDef && rankDef.IsRankChain())
			{
				Notify(rankDef.name + ": you are now " + rankDef.GetRankName(tierLevel), "LEVEL UP", 10, RL_NotificationType.SUCCESS);
				PlayCommonSoundOwner("SOUND_LEVELUP");
			}
		}

		Rpc(RpcDo_PurchasePerkCallback, success, perkId, tierLevel, perkCost);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PurchasePerkCallback(bool success, string perkId, int tierLevel, int perkCost)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;

		if (m_OnPerkPurchased)
			m_OnPerkPurchased.Invoke(success, perkId, tierLevel, perkCost);
	}

	private bool CanPurchaseTier(RL_PerkDefinition perkDef, int tierLevel)
	{
		if (!perkDef) return false;
		if (tierLevel < 1 || tierLevel > perkDef.TierCount()) return false;
		if (GetPerkTier(perkDef.perkId) != tierLevel - 1) return false;
		return RL_PerksUtils.AreRequirementsMet(perkDef, this, tierLevel);
	}
}
