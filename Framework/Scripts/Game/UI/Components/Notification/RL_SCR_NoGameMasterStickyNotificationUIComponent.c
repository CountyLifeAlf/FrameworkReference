modded class SCR_NoGameMasterStickyNotificationUIComponent
{
	override void OnInit(SCR_NotificationsLogComponent notificationLog)
	{			
		SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		if (m_character) {
			m_character.PlayerLog("GM Opened", "");
			m_character.SetInGM(true);
		}
		
		super.OnInit(notificationLog);
	}
	
	protected override void OnDestroy()
	{
		SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		if (m_character) {
			m_character.PlayerLog("GM Closed", "");
			m_character.SetInGM(false);
		}
		
		super.OnDestroy();
	}
}
