modded class SCR_ChimeraCharacter
{
	protected const int NOTIFICATION_MIN_INTERVAL = 2000;

	protected int m_iLastActionTime = -1;
	protected int m_iLastNotificationTime = -1;
	
	bool IsSpamming(bool silent = false, int timeBetweenActions = 1250)
	{
		int currentTime = System.GetTickCount();
		int diff;

		if (m_iLastActionTime == -1)
			diff = timeBetweenActions + 1; // Ensure first action isn't blocked
		else
			diff = currentTime - m_iLastActionTime;


		if (diff < timeBetweenActions)
		{
			if (silent) return true;
			if(Replication.IsServer())
			{
				int notificationTime = System.GetTickCount();
				if (m_iLastNotificationTime != -1 && (notificationTime - m_iLastNotificationTime) < NOTIFICATION_MIN_INTERVAL)
					return true;
				
				m_iLastNotificationTime = notificationTime;
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
				character.Notify("Canceled, slow down", "ACTION", 5, RL_NotificationType.ERROR);
			}
			else
			{
				RL_Utils.Notify("Canceled, slow down", "ACTION", 5, RL_NotificationType.ERROR);
			}
			return true;
		}

		m_iLastActionTime = currentTime;

		return false;
    }
}