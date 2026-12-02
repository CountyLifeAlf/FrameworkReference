class RL_OpenBinaryBridgeMinigameAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Binary Bridge Minigame", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		
		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_BinaryBridgeMinigameMenu);
		if (!menuBase) return;
		
		RL_BinaryBridgeMinigameUI minigameUI = RL_BinaryBridgeMinigameUI.Cast(menuBase);
		if (minigameUI)
		{
			minigameUI.m_OnComplete.Insert(OnMinigameComplete);
			minigameUI.m_OnFail.Insert(OnMinigameFail);
			minigameUI.m_OnCancel.Insert(OnMinigameCancel);
		}
	}
	
	protected void OnMinigameComplete(RL_BinaryBridgeMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Decryption successful!", "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail(RL_BinaryBridgeMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Decryption failed!", "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	protected void OnMinigameCancel(RL_BinaryBridgeMinigameUI minigame)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.Notify("Decryption cancelled", "HEIST", 5, RL_NotificationType.ERROR);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test Binary Bridge Minigame";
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