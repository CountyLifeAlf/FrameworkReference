[ComponentEditorProps(category: "RL/AlertLevel", description: "Alert Level Manager Component")]
class RL_AlertLevelManagerComponentClass : ScriptComponentClass
{
}

class RL_AlertLevelManagerComponent : ScriptComponent
{
	[RplProp(onRplName: "OnAlertLevelChanged")]
	protected int m_iAlertLevel = 0;
	
	[RplProp()]
	protected string m_sChangedBy = "---";
	
	[RplProp()]
	protected int m_iLastUpdatedAt = 0;

	// Corrections OPEN on the MDT, replicated for the charge menu's hint. The rule itself is server side
	// (RL_MdtService.IsCorrectionsOpen).
	[RplProp()]
	protected bool m_bCorrectionsOpen = false;

	protected static const int CORRECTIONS_REFRESH_MS = 60000;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;
		GetGame().GetCallqueue().CallLater(RefreshCorrections, CORRECTIONS_REFRESH_MS, true);
	}

	override protected void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(RefreshCorrections);
		super.OnDelete(owner);
	}

	// Catches a Corrections commander who logged off: the watch, and with it OPEN, clears on validation.
	protected void RefreshCorrections()
	{
		SetCorrectionsOpen(RL_MdtService.IsCorrectionsOpen());
	}

	bool IsCorrectionsOpen()
	{
		return m_bCorrectionsOpen;
	}

	// Server, from RL_MdtService whenever it validates the watches.
	void SetCorrectionsOpen(bool open)
	{
		if (!Replication.IsServer() || open == m_bCorrectionsOpen) return;
		m_bCorrectionsOpen = open;
		Replication.BumpMe();
	}

	static RL_AlertLevelManagerComponent GetInstance()
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return null;
		return RL_Comp<RL_AlertLevelManagerComponent>.Find(gameMode);
	}
	
	int GetAlertLevel()
	{
		return m_iAlertLevel;
	}
	
	string GetChangedBy()
	{
		return m_sChangedBy;
	}
	
	string GetTimeAgo()
	{
		if (m_iLastUpdatedAt <= 0)
			return "---";
		
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int deltaSeconds = currentTime - m_iLastUpdatedAt;
		
		if (deltaSeconds < 60)
			return "Just now";
		
		int deltaMinutes = deltaSeconds / 60;
		if (deltaMinutes < 60)
			return string.Format("%1m ago", deltaMinutes);
		
		int deltaHours = deltaMinutes / 60;
		if (deltaHours < 24)
			return string.Format("%1h ago", deltaHours);
		
		int deltaDays = deltaHours / 24;
		return string.Format("%1d ago", deltaDays);
	}
	
	void SetAlertLevel(int level, string changedByName)
	{
		if (!Replication.IsServer()) return;
		if (level < 0 || level > 3) return;
		
		int previousLevel = m_iAlertLevel;
		m_iAlertLevel = level;
		m_sChangedBy = changedByName;
		m_iLastUpdatedAt = System.GetUnixTime();
		
		Replication.BumpMe();
		
		string levelName = GetAlertLevelName(level);
		string message = string.Format("Alert level changed to %1", levelName);
		NotifyAllCharacters(message, "ALERT LEVEL", 10);

		if (level == 3 && previousLevel != 3)
			RL_Utils.BroadcastBreakingNews("MARTIAL LAW HAS BEEN DECLARED SEEK SHELTER", "REMAIN INDOORS, CITIZENS OUTSIDE WITH WEAPONS MAY BE SHOT");
	}
	
	protected void NotifyAllCharacters(string content, string title, int duration = 5)
	{
		if (!Replication.IsServer()) return;
		
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters)
		{
			if (!character || character.IsDeleted() || !character.GetCharacterId() || character.GetCharacterId() == "-1")
				continue;
			character.Notify(content, title, duration, RL_NotificationType.PRIMARY);
		}
	}
	
	void OnAlertLevelChanged()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;
		
		hud.UpdateAlertLevel(m_iAlertLevel);
	}
	
	static string GetAlertLevelName(int level)
	{
		switch (level)
		{
			case 0: return "CODE GREEN";
			case 1: return "CODE AMBER";
			case 2: return "CODE RED";
			case 3: return "MARTIAL LAW";
		}
		return "CODE GREEN";
	}
	
	static int GetAlertLevelColor(int level)
	{
		switch (level)
		{
			case 0: return ARGBF(1, 0.2, 0.8, 0.2);
			case 1: return ARGBF(1, 1, 0.75, 0);
			case 2: return ARGBF(1, 1, 0.2, 0.2);
			case 3: return ARGBF(1, 1, 0, 0);
		}
		return ARGBF(1, 0.2, 0.8, 0.2);
	}
}
