modded class SCR_ChimeraCharacter {
	protected RL_GatherAction m_gatherAction;

	void AskGather(RL_GatherAction gatherAction, int gatherEntityId) {
		m_gatherAction = gatherAction;
		Rpc(RpcAsk_Gather, gatherEntityId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Gather(int gatherEntityId) {
		RL_Utils.LogRpcAsk("RpcAsk_Gather", this);
		if (IsDeleted() || IsSpamming(true)) return;
		IEntity gatherEntity = EPF_NetworkUtils.FindEntityByRplId(gatherEntityId);
		if (!gatherEntity) {
			Print("[RL_GatherCharacter] RpcAsk_Gather no entity");
			return;
		}

		Managed comp = gatherEntity.FindComponent(ActionsManagerComponent);
		if(!comp) return;
		ActionsManagerComponent actionManager = ActionsManagerComponent.Cast(comp);
		if (!actionManager) {
			Print("[RL_GatherCharacter] RpcAsk_Gather no actionManager");
			return;
		}

		float distance = RL_Utils.GetDistance(this, gatherEntity);
		if (distance > 5 || distance < 0) {
			Print("[RL_GatherCharacter] RpcAsk_Gather too far from entity");
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("type", "Gather failed distance");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		RL_GatherAction gatherAction;
		array<UserActionContext> contexts = {};
		actionManager.GetContextList(contexts);

		foreach (UserActionContext context : contexts) {
			//Print("[RpcAsk_Gather] GetContextName foreach loop");
			array<BaseUserAction> actions = {};
			context.GetActionsList(actions);

			foreach (BaseUserAction action : actions) {
				//Print("[RpcAsk_Gather] GetContextName foreach loop 2");
				if (RL_GatherAction.Cast(action)) {
					gatherAction = RL_GatherAction.Cast(action);
					break;
				}
			}
		}

		if(!gatherAction) {
			Print("[RL_GatherCharacter] RpcAsk_Gather No gather action found");
			return;
		}

		if(!IsValidCharacter()) return;
		int gatherAmount = gatherAction.GetGatherAmount();
		if (gatherAction.GetSkillCategory() == RL_SkillsCategory.MINING && RL_PerksUtils.RollPerkChance(this, "LUCKY_MINER", {0.10})) {
			gatherAmount += 1;
			Notify("Lucky Strike! Extra ore", "MINING", 5, RL_NotificationType.SUCCESS);
		}

		int amountAdded = RL_InventoryUtils.AddAmount(this, gatherAction.GetPrefab(), gatherAmount, false, "gather", GetCharacterId().ToInt());
		if(amountAdded > 0) {
			int xpPerItem = gatherAction.GetXpAmountPerItem();
			int totalXp = (xpPerItem*amountAdded);
			int characterXpPerItem = gatherAction.GetCharacterXpAmountPerItem();
			int totalCharacterXp = (characterXpPerItem*amountAdded);
			int xpCategory = gatherAction.GetSkillCategory();
			if(xpCategory && (totalXp > 0 || totalCharacterXp > 0)) {
				ServerAddSkillXpWithCharacterXp(xpCategory, totalXp, totalCharacterXp);
			}
		}

		Rpc(RpcDo_GatherCallback, amountAdded);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GatherCallback(int amountAdded) {
		if(RL_Utils.IsDedicatedServer()) return;
		if(m_gatherAction) m_gatherAction.AddAmountCallback(amountAdded);
	}
}
