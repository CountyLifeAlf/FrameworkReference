modded class SCR_ChimeraCharacter {
	protected int m_spinDuration = 3500;
	protected static const float SLOTS_MAX_DISTANCE = 5;

	void SpinSlotsSvr(int betAmount, RplId slotMacheRplId) {
		Rpc(RpcAsk_SpinSlotsSvr, betAmount, slotMacheRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SpinSlotsSvr(int betAmount, RplId slotMacheRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_SpinSlotsSvr", this);
		if (IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || !character.IsValidCharacter()) return;

		if (!slotMacheRplId || !slotMacheRplId.IsValid()) return;
		IEntity eSlotMachine = EPF_NetworkUtils.FindEntityByRplId(slotMacheRplId);
		if (!eSlotMachine || eSlotMachine.IsDeleted()) return;

		// Never trust the client's bet: it must fall inside this machine's configured range.
		RL_SlotMachineComponent machine = RL_Comp<RL_SlotMachineComponent>.Find(eSlotMachine);
		if (!machine) return;
		if (!machine.IsValidBet(betAmount)) {
			Rpc(RpcDo_SpinValidationFailed, string.Format("Bets on this machine are %1 to %2.", RL_Utils.FormatMoney(machine.GetMinBet()), RL_Utils.FormatMoney(machine.GetMaxBet())));
			return;
		}
		if (!RL_Utils.WithinDistance(this, eSlotMachine, SLOTS_MAX_DISTANCE)) {
			Rpc(RpcDo_SpinValidationFailed, "You are too far from the slot machine.");
			return;
		}
		Tuple1<int> context(betAmount);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(character.GetCharacterId(), (-betAmount), 0, this, "SpinSlotsCallback", context);

		RL_RonaSpreadComponent ronaComp = RL_Comp<RL_RonaSpreadComponent>.Find(eSlotMachine);
		if (!ronaComp) return;

		ronaComp.ChanceToInfectThem(this);
		ronaComp.ChanceToInfectThis(this);
	}

	void SpinSlotsCallback(bool success, Managed context) {
		Print("SpinSlotsCallback");
		if(!context) return;
		Tuple1<int> typedContext = Tuple1<int>.Cast(context);
		if(!typedContext) return;
		if (success) {
			array<int> targetSlots = new array<int>();
			int winnings = 0;
			if (!Spin(typedContext.param1, targetSlots, winnings)) {
				Print("RL_SlotsCharacter: Spin failed", LogLevel.ERROR);
				Rpc(RpcDo_SpinValidationFailed, "Slot machine configuration error");
				return;
			}
			GetGame().GetCallqueue().CallLater(SlotsWin, m_spinDuration, false, winnings, targetSlots);
			Rpc(RpcDo_SpinValidated, typedContext.param1, targetSlots, winnings);
		} else {
			Rpc(RpcDo_SpinValidationFailed, "Not enough cash. Need $" + typedContext.param1.ToString());
		}
	}

	protected bool Spin(int bet, out array<int> targetSlots, out int winnings) {
		targetSlots = {0, 0, 0};
		winnings = 0;

		RL_SlotsConfig config = SCR_ConfigHelperT<RL_SlotsConfig>.GetConfigObject("{019695DEAB8F7E4E}Configs/Casino/RL_SlotsConfig.conf");
		if (!config) {
			Print("RL_SlotsCharacter: Failed to load slots config", LogLevel.ERROR);
			return false;
		}

		array<ref RL_SlotSymbol> m_slotSymbols = config.m_aSlotSymbols;
		if (!m_slotSymbols || m_slotSymbols.Count() == 0) {
			Print("RL_SlotsCharacter: Slot symbols not configured", LogLevel.ERROR);
			return false;
		}

		array<ref RL_SlotReel> m_slotReels = RL_SlotsUtils.GetReels();
		if (!m_slotReels) {
			Print("RL_SlotsCharacter: Failed to get slot reels", LogLevel.ERROR);
			return false;
		}

		for (int i = 0; i < 3; i++) {
			if (i < m_slotReels.Count())
				targetSlots[i] = m_slotReels[i].GetRandomSymbol();
			else
				targetSlots[i] = Math.RandomInt(0, m_slotSymbols.Count());
		}
		winnings = RL_SlotsUtils.GetWinnings(bet, m_slotSymbols, targetSlots);
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SpinValidated(int betAmount, array<int> targetSlots, int winnings) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		if (IsDeleted()) return;

		MenuBase currentMenu = GetGame().GetMenuManager().GetTopMenu();
		if (!currentMenu) return;
		RL_SlotsUI slotsUI = RL_SlotsUI.Cast(currentMenu);
		if (slotsUI) slotsUI.OnSpinValidated(betAmount, targetSlots, winnings);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SpinValidationFailed(string reason) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		if (IsDeleted()) return;

		MenuBase currentMenu = GetGame().GetMenuManager().GetTopMenu();
		if (!currentMenu) return;
		RL_SlotsUI slotsUI = RL_SlotsUI.Cast(currentMenu);
		if (slotsUI) slotsUI.OnSpinValidationFailed(reason);
	}

	private void SlotsWin(int winnings, array<int> slots) {
		//Print("SlotsWin");
		Tuple2<int, array<int>> context(winnings, slots);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || !character.IsValidCharacter()) return;

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(character.GetCharacterId(), winnings, 0, this, "SlotsWinCallback", context);
	}

	void SlotsWinCallback(bool success, Managed context) {
		if (IsDeleted() || !context) return;
		Tuple2<int, array<int>> typedContext = Tuple2<int, array<int>>.Cast(context);
		if(!typedContext) return;

		if (success) {
			Rpc(RpcDo_SlotsWinValidated, typedContext.param1);
		} else {
			Rpc(RpcDo_SlotsWinValidationFailed, "Failed to process winnings");
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SlotsWinValidated(int winnings) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		if (IsDeleted()) return;

		MenuBase currentMenu = GetGame().GetMenuManager().GetTopMenu();
		RL_SlotsUI slotsUI = RL_SlotsUI.Cast(currentMenu);
		if (slotsUI) slotsUI.OnSpinWin(winnings);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SlotsWinValidationFailed(string reason) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;

		MenuBase currentMenu = GetGame().GetMenuManager().GetTopMenu();
		RL_SlotsUI slotsUI = RL_SlotsUI.Cast(currentMenu);
		if (slotsUI) slotsUI.OnSpinValidationFailed(reason);
	}

	void UpdateSlotsStats(int sessionSpent, int sessionNetProfit, int sessionBiggestWin, int sessionTotalSpins, int sessionTotalWins, int sessionTotalLosses, int sessionTimeSpent, int sessionAverageBet) {
		JsonSaveContext jsonCtx = new JsonSaveContext();
		jsonCtx.WriteValue("session_spent", sessionSpent);
		jsonCtx.WriteValue("session_net_profit", sessionNetProfit);
		jsonCtx.WriteValue("session_biggest_win", sessionBiggestWin);
		jsonCtx.WriteValue("session_total_spins", sessionTotalSpins);
		jsonCtx.WriteValue("session_total_wins", sessionTotalWins);
		jsonCtx.WriteValue("session_total_losses", sessionTotalLosses);
		jsonCtx.WriteValue("session_time_spent", sessionTimeSpent);
		jsonCtx.WriteValue("session_average_bet", sessionAverageBet);

		Rpc(RpcAsk_UpdateSlotsStats, jsonCtx.SaveToString());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_UpdateSlotsStats(string sessionStatsJson) {
		RL_Utils.LogRpcAsk("RpcAsk_UpdateSlotsStats", this);
		if (IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || !character.IsValidCharacter()) return;

		// Parse the JSON to extract individual values
		JsonLoadContext jsonCtx = new JsonLoadContext();
		if (!jsonCtx.LoadFromString(sessionStatsJson)) {
			Print("RL_SlotsCharacter: Failed to parse session stats JSON", LogLevel.ERROR);
			return;
		}

		int sessionSpent, sessionNetProfit, sessionBiggestWin, sessionTotalSpins;
		int sessionTotalWins, sessionTotalLosses, sessionTimeSpent, sessionAverageBet;

		jsonCtx.ReadValue("session_spent", sessionSpent);
		jsonCtx.ReadValue("session_net_profit", sessionNetProfit);
		jsonCtx.ReadValue("session_biggest_win", sessionBiggestWin);
		jsonCtx.ReadValue("session_total_spins", sessionTotalSpins);
		jsonCtx.ReadValue("session_total_wins", sessionTotalWins);
		jsonCtx.ReadValue("session_total_losses", sessionTotalLosses);
		jsonCtx.ReadValue("session_time_spent", sessionTimeSpent);
		jsonCtx.ReadValue("session_average_bet", sessionAverageBet);

		RL_GamblingDbHelper gamblingHelper = RL_GamblingDbHelper.GetInstance();
		gamblingHelper.UpdateSlotsStats(
			character.GetCharacterId(), 
			sessionSpent, 
			sessionNetProfit, 
			sessionBiggestWin, 
			sessionTotalSpins, 
			sessionTotalWins, 
			sessionTotalLosses, 
			sessionTimeSpent, 
			sessionAverageBet,
			this,
			"OnSlotsStatsUpdated"
		);
 	}

	void OnSlotsStatsUpdated(bool success, Managed context = null) {
		if (success) {
			//Print(string.Format("Slots stats updated successfully for character %1", GetCharacterName()));
		} else {
			//Print(string.Format("Failed to update slots stats for character %1", GetCharacterName()), LogLevel.ERROR);
		}
	}
}
