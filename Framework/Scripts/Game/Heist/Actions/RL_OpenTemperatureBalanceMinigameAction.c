class RL_OpenTemperatureBalanceMinigameAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Temperature Balance Minigame", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_TemperatureBalanceMinigameMenu);
		if (!menuBase) return;
		
		RL_TemperatureBalanceMinigameUI minigameUI = RL_TemperatureBalanceMinigameUI.Cast(menuBase);
		if (minigameUI)
		{
			minigameUI.m_OnComplete.Insert(OnMinigameComplete);
			minigameUI.m_OnFail.Insert(OnMinigameFail);
			minigameUI.m_OnCancel.Insert(OnMinigameCancel);
		}
	}
	
	protected void OnMinigameComplete(RL_TemperatureBalanceMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Coolant system stabilized!", "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail(RL_TemperatureBalanceMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Coolant system failed!", "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	protected void OnMinigameCancel(RL_TemperatureBalanceMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Coolant management cancelled", "HEIST", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test Temperature Balance Minigame";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return true;
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
