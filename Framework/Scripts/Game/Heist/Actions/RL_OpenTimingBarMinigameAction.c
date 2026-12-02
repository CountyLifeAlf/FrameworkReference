// Test action to open the Timing Bar Minigame
class RL_OpenTimingBarMinigameAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Timing Bar Minigame", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_TimingBarMinigameMenu);
		if (!menuBase) return;
		
		RL_TimingBarMinigameUI minigameUI = RL_TimingBarMinigameUI.Cast(menuBase);
		if (minigameUI)
		{
			// Register callbacks for testing
			minigameUI.m_OnComplete.Insert(OnMinigameComplete);
			minigameUI.m_OnFail.Insert(OnMinigameFail);
			minigameUI.m_OnCancel.Insert(OnMinigameCancel);
		}
	}
	
	protected void OnMinigameComplete(RL_TimingBarMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Minigame completed successfully!", "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail(RL_TimingBarMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Minigame failed!", "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	protected void OnMinigameCancel(RL_TimingBarMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Minigame cancelled", "HEIST", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test Timing Bar Minigame";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		// Only show for testing - could add admin check here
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
