class RL_PracticeMinigameAction : ScriptedUserAction
{
	protected static const int PRACTICE_COST = 250;
	protected ref RL_MinigameHelper m_MinigameHelper;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		
		if (Replication.IsServer())
		{
			string characterId = character.GetCharacterId();
			if (!characterId || characterId.IsEmpty()) return;
			character.ServerTransactMoney(characterId, -PRACTICE_COST, 0);
		}
		
		if (!RL_Utils.IsDedicatedServer())
		{
			m_MinigameHelper = new RL_MinigameHelper();
			m_MinigameHelper.m_OnSuccess.Insert(OnMinigameSuccess);
			m_MinigameHelper.m_OnFail.Insert(OnMinigameFail);
			m_MinigameHelper.OpenRandomMinigame();
		}
	}
	
	protected void OnMinigameSuccess()
	{
		RL_Utils.Notify("Practice complete!", "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail()
	{
		RL_Utils.Notify("Practice failed! Try again.", "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = string.Format("Practice Minigame ($%1)", PRACTICE_COST);
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		return true;
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		
		if (character.GetCash() < PRACTICE_COST)
		{
			SetCannotPerformReason(string.Format("Need $%1 cash", PRACTICE_COST));
			return false;
		}
		
		return true;
	}
	
	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}
