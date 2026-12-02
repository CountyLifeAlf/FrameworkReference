class RL_MinigameHelper
{
	ref ScriptInvoker m_OnSuccess = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();
	
	static const ref array<RL_MinigameType> DEFAULT_POOL = {
		RL_MinigameType.SPIN_TO_STOP,
		RL_MinigameType.TEMPERATURE_BALANCE,
		RL_MinigameType.TIMING_BAR
	};
	
	void OpenRandomMinigame(array<RL_MinigameType> pool = null)
	{
		if (!pool || pool.IsEmpty())
			pool = DEFAULT_POOL;
		
		int index = Math.RandomInt(0, pool.Count());
		RL_MinigameType chosen = pool[index];
		
		OpenMinigame(chosen);
	}
	
	protected void OpenMinigame(RL_MinigameType type)
	{
		MenuBase menuBase;
		
		switch (type)
		{
			case RL_MinigameType.SPIN_TO_STOP:
				menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_SpinToStopMinigameMenu);
				if (menuBase)
				{
					RL_SpinToStopMinigameUI minigame = RL_SpinToStopMinigameUI.Cast(menuBase);
					if (minigame)
					{
						minigame.m_OnComplete.Insert(OnSpinToStopComplete);
						minigame.m_OnFail.Insert(OnSpinToStopFail);
						minigame.m_OnCancel.Insert(OnSpinToStopCancel);
					}
				}
				break;
			case RL_MinigameType.TEMPERATURE_BALANCE:
				menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_TemperatureBalanceMinigameMenu);
				if (menuBase)
				{
					RL_TemperatureBalanceMinigameUI minigame = RL_TemperatureBalanceMinigameUI.Cast(menuBase);
					if (minigame)
					{
						minigame.m_OnComplete.Insert(OnTemperatureBalanceComplete);
						minigame.m_OnFail.Insert(OnTemperatureBalanceFail);
						minigame.m_OnCancel.Insert(OnTemperatureBalanceCancel);
					}
				}
				break;
			case RL_MinigameType.TIMING_BAR:
				menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_TimingBarMinigameMenu);
				if (menuBase)
				{
					RL_TimingBarMinigameUI minigame = RL_TimingBarMinigameUI.Cast(menuBase);
					if (minigame)
					{
						minigame.m_OnComplete.Insert(OnTimingBarComplete);
						minigame.m_OnFail.Insert(OnTimingBarFail);
						minigame.m_OnCancel.Insert(OnTimingBarCancel);
					}
				}
				break;
			case RL_MinigameType.BINARY_BRIDGE:
				menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_BinaryBridgeMinigameMenu);
				if (menuBase)
				{
					RL_BinaryBridgeMinigameUI minigame = RL_BinaryBridgeMinigameUI.Cast(menuBase);
					if (minigame)
					{
						minigame.m_OnComplete.Insert(OnBinaryBridgeComplete);
						minigame.m_OnFail.Insert(OnBinaryBridgeFail);
						minigame.m_OnCancel.Insert(OnBinaryBridgeCancel);
					}
				}
				break;
		}
	}
	
	// Routes a failed minigame attempt through the MINIGAME_BYPASS perk before firing m_OnFail.
	protected void HandleMinigameFail()
	{
		SCR_ChimeraCharacter localChar = RL_Utils.GetLocalCharacter();
		if (RL_PerksUtils.RollPerkChance(localChar, "MINIGAME_BYPASS", {0.15, 0.30}))
		{
			if (localChar)
				localChar.Notify("Practiced Cracker - failed attempt ignored", "PERK", 5, RL_NotificationType.SUCCESS);
			if (m_OnSuccess) m_OnSuccess.Invoke();
			return;
		}
		if (m_OnFail) m_OnFail.Invoke();
	}

	protected void OnSpinToStopComplete(RL_SpinToStopMinigameUI minigame) { if (m_OnSuccess) m_OnSuccess.Invoke(); }
	protected void OnSpinToStopFail(RL_SpinToStopMinigameUI minigame) { HandleMinigameFail(); }
	protected void OnSpinToStopCancel(RL_SpinToStopMinigameUI minigame) { if (m_OnFail) m_OnFail.Invoke(); }
	
	protected void OnTemperatureBalanceComplete(RL_TemperatureBalanceMinigameUI minigame) { if (m_OnSuccess) m_OnSuccess.Invoke(); }
	protected void OnTemperatureBalanceFail(RL_TemperatureBalanceMinigameUI minigame) { HandleMinigameFail(); }
	protected void OnTemperatureBalanceCancel(RL_TemperatureBalanceMinigameUI minigame) { if (m_OnFail) m_OnFail.Invoke(); }
	
	protected void OnTimingBarComplete(RL_TimingBarMinigameUI minigame) { if (m_OnSuccess) m_OnSuccess.Invoke(); }
	protected void OnTimingBarFail(RL_TimingBarMinigameUI minigame) { HandleMinigameFail(); }
	protected void OnTimingBarCancel(RL_TimingBarMinigameUI minigame) { if (m_OnFail) m_OnFail.Invoke(); }
	
	protected void OnBinaryBridgeComplete(RL_BinaryBridgeMinigameUI minigame) { if (m_OnSuccess) m_OnSuccess.Invoke(); }
	protected void OnBinaryBridgeFail(RL_BinaryBridgeMinigameUI minigame) { HandleMinigameFail(); }
	protected void OnBinaryBridgeCancel(RL_BinaryBridgeMinigameUI minigame) { if (m_OnFail) m_OnFail.Invoke(); }
	
}
