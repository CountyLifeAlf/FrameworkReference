class RL_OpenRhythmLanesMinigameAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Rhythm Lanes Minigame", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_RhythmLanesMinigameMenu);
		if (!menuBase) return;
		
		RL_RhythmLanesMinigameUI minigameUI = RL_RhythmLanesMinigameUI.Cast(menuBase);
		if (minigameUI)
		{
			minigameUI.m_OnComplete.Insert(OnMinigameComplete);
			minigameUI.m_OnCancel.Insert(OnMinigameCancel);
		}
	}
	
	protected void OnMinigameComplete(RL_RhythmLanesMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			string message = string.Format("Groovy! Score: %1 | Max Combo: %2x", minigame.GetScore(), minigame.GetMaxCombo());
			character.Notify(message, "DANCE", 5, RL_NotificationType.SUCCESS);
		}
	}
	
	protected void OnMinigameCancel(RL_RhythmLanesMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Dance cancelled", "DANCE", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test Dance Dance Minigame";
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
