class RL_BaseAction : ScriptedUserAction
{
	protected const int CHECK_INTERVAL_MS = 750.0;
	protected int m_iLastCanBeShownCheck = 0.0;
	protected int m_iLastCanBePerformedCheck = 0.0;
	protected bool m_bCachedCanBeShown = false;
	protected bool m_bCachedCanBePerformed = false;
	
	override event bool CanBeShownScript(IEntity user)
	{
		int currentTime = System.GetTickCount();
		if (currentTime - m_iLastCanBeShownCheck >= CHECK_INTERVAL_MS)
		{
			m_iLastCanBeShownCheck = currentTime;
			m_bCachedCanBeShown = CanShowAction(user);
		}
		
		return m_bCachedCanBeShown;
	}
	
	override event bool CanBePerformedScript(IEntity user)
	{
		int currentTime = System.GetTickCount();
		if (currentTime - m_iLastCanBePerformedCheck >= CHECK_INTERVAL_MS)
		{
			m_iLastCanBePerformedCheck = currentTime;
			m_bCachedCanBePerformed = CanPerformAction(user);

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
			if (character) {
				SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
				if (characterController && characterController.IsLoitering()) return false;
			}
		}
		
		return m_bCachedCanBePerformed;
	}
	
	// idk we prefer to just use super on the original method but i prefer this
	protected bool CanShowAction(IEntity user)
	{
		return true;
	}
	
	protected bool CanPerformAction(IEntity user)
	{
		return true;
	}
}
