modded class SCR_ChimeraCharacter
{
	protected int m_iAlertLevelLastUseTime = -1;
	protected int m_iAlertLevelServerTick;   // server
	protected const int m_iAlertLevelCooldown = 30000;
	protected const int m_iAlertLevelMinRank = 6;
	
	bool IsAlertLevelOnCooldown()
	{
		int currentTime = System.GetTickCount();
		if (m_iAlertLevelLastUseTime == -1) return false;
		
		int diff = currentTime - m_iAlertLevelLastUseTime;
		if (diff < m_iAlertLevelCooldown)
		{
			int remainingSeconds = (m_iAlertLevelCooldown - diff) / 1000;
			RL_Utils.Notify(string.Format("Alert level on cooldown. Wait %1 seconds.", remainingSeconds), "ALERT LEVEL", 5, RL_NotificationType.WARNING);
			return true;
		}
		
		return false;
	}
	
	void SetAlertLevelUsed()
	{
		m_iAlertLevelLastUseTime = System.GetTickCount();
	}
	
	void RequestSetAlertLevel(int level)
	{
		if (IsAlertLevelOnCooldown()) return;
		if (RL_MdtService.OfficerRank(this) < m_iAlertLevelMinRank)
		{
			RL_Utils.Notify("You must be LT or above to change the alert level.", "ALERT LEVEL", 5, RL_NotificationType.ERROR);
			return;
		}
		
		SetAlertLevelUsed();
		Rpc(RpcAsk_SetAlertLevel, level);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetAlertLevel(int level)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SetAlertLevel", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		if (!IsPolice()) return;
		// The MDT rank: an officer who lowered it on their phone is held to the lower rank
		if (RL_MdtService.OfficerRank(this) < m_iAlertLevelMinRank) return;

		// The client cooldown is UX only; this is the one that counts (each change notifies every player).
		int now = System.GetTickCount();
		if (m_iAlertLevelServerTick != 0 && now - m_iAlertLevelServerTick >= 0 && now - m_iAlertLevelServerTick < m_iAlertLevelCooldown)
		{
			Notify(string.Format("Alert level on cooldown. Wait %1 seconds.", Math.Ceil((m_iAlertLevelCooldown - (now - m_iAlertLevelServerTick)) / 1000.0)), "ALERT LEVEL", 5, RL_NotificationType.WARNING);
			return;
		}
		m_iAlertLevelServerTick = now;
		
		RL_AlertLevelManagerComponent manager = RL_AlertLevelManagerComponent.GetInstance();
		if (!manager) return;
		
		string officerName = GetCharacterName();
		manager.SetAlertLevel(level, officerName);
	}
}
