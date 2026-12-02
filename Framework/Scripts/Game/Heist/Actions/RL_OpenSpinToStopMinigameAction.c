class RL_OpenSpinToStopMinigameAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Spin-to-Stop Minigame", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_SpinToStopMinigameMenu);
		if (!menuBase) return;
		
		RL_SpinToStopMinigameUI minigameUI = RL_SpinToStopMinigameUI.Cast(menuBase);
		if (minigameUI)
		{
			minigameUI.m_OnComplete.Insert(OnMinigameComplete);
			minigameUI.m_OnFail.Insert(OnMinigameFail);
			minigameUI.m_OnCancel.Insert(OnMinigameCancel);
		}
	}
	
	protected void OnMinigameComplete(RL_SpinToStopMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Frequency alignment successful!", "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail(RL_SpinToStopMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Frequency alignment failed!", "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	protected void OnMinigameCancel(RL_SpinToStopMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Frequency alignment cancelled", "HEIST", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test Spin-to-Stop Minigame";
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
