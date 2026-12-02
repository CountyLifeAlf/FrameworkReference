[EntityEditorProps(category: "GameScripted/Heist", description: "Component for entities that can be targeted by heist items (doors, safes, etc.)")]
class RL_HeistTargetComponentClass : ScriptComponentClass
{
	[Attribute("", UIWidgets.EditBox, "Target name for display purposes")]
	string m_sTargetName;
	
	[Attribute("1", UIWidgets.CheckBox, "Whether this target accepts drill heist items")]
	bool m_bAcceptsDrill;
	
	[Attribute("1", UIWidgets.CheckBox, "Whether this target accepts hacker heist items")]
	bool m_bAcceptsHacker;
	
	[Attribute("0", UIWidgets.CheckBox, "If true, requires ALL accepted heist types to complete")]
	bool m_bRequireAllTypes;
}

class RL_HeistTargetComponent : ScriptComponent
{
	[RplProp(onRplName: "OnUnlockedChanged")]
	protected bool m_bIsUnlocked = false;
	
	[RplProp()]
	protected bool m_bDrillCompleted = false;
	
	[RplProp()]
	protected bool m_bHackerCompleted = false;
	
	ref ScriptInvoker m_OnTargetUnlocked = new ScriptInvoker();
	ref ScriptInvoker m_OnHeistItemCompleted = new ScriptInvoker();
	protected RL_HeistTargetComponentClass m_CachedSettings;
	
	protected RL_HeistTargetComponentClass GetSettings()
	{
		if (!GetOwner()) return null;
		if (!m_CachedSettings)
			m_CachedSettings = RL_HeistTargetComponentClass.Cast(GetComponentData(GetOwner()));
		return m_CachedSettings;
	}
	
	void OnHeistItemCompleted(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		if (!heistItem) return;
	
		RL_HeistItemType itemType = heistItem.GetHeistItemType();
		if (!CanAcceptHeistItem(heistItem)) return;
		
		switch (itemType)
		{
			case RL_HeistItemType.DRILL:
				m_bDrillCompleted = true;
				break;
			case RL_HeistItemType.HACKER:
				m_bHackerCompleted = true;
				break;
		}
		
		if (m_OnHeistItemCompleted) m_OnHeistItemCompleted.Invoke(this, heistItem, userEntity);
		CheckUnlockConditions(userEntity);
		Replication.BumpMe();
	}
	
	void OnHeistItemFailed(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
	}
	
	bool CanAcceptHeistItem(RL_HeistItemComponent heistItem)
	{
		if (!heistItem) return false;
		
		RL_HeistTargetComponentClass settings = GetSettings();
		if (!settings) return true;
		
		RL_HeistItemType itemType = heistItem.GetHeistItemType();
		
		switch (itemType)
		{
			case RL_HeistItemType.DRILL:
				return settings.m_bAcceptsDrill;
			case RL_HeistItemType.HACKER:
				return settings.m_bAcceptsHacker;
		}
		
		return false;
	}
	
	protected void CheckUnlockConditions(IEntity userEntity)
	{
		RL_HeistTargetComponentClass settings = GetSettings();
		
		bool shouldUnlock = false;
		
		if (settings && settings.m_bRequireAllTypes)
		{
			bool allCompleted = true;
			if (settings.m_bAcceptsDrill && !m_bDrillCompleted)
				allCompleted = false;
			if (settings.m_bAcceptsHacker && !m_bHackerCompleted)
				allCompleted = false;
			
			shouldUnlock = allCompleted;
		}
		else
		{
			shouldUnlock = m_bDrillCompleted || m_bHackerCompleted;
		}
		
		if (shouldUnlock && !m_bIsUnlocked)
		{
			UnlockTarget(userEntity);
		}
	}
	
	protected void UnlockTarget(IEntity userEntity)
	{
		if (m_bIsUnlocked) return;
		m_bIsUnlocked = true;
		if (m_OnTargetUnlocked) m_OnTargetUnlocked.Invoke(this, userEntity);
		
		Replication.BumpMe();
	}
	
	bool IsUnlocked()
	{
		return m_bIsUnlocked;
	}
	
	bool IsDrillCompleted()
	{
		return m_bDrillCompleted;
	}
	
	bool IsHackerCompleted()
	{
		return m_bHackerCompleted;
	}
	
	string GetTargetName()
	{
		RL_HeistTargetComponentClass settings = GetSettings();
		if (settings && !settings.m_sTargetName.IsEmpty())
			return settings.m_sTargetName;
		return "Target";
	}
	
	bool NeedsHeistType(RL_HeistItemType itemType)
	{
		if (m_bIsUnlocked) return false;
		
		RL_HeistTargetComponentClass settings = GetSettings();
		if (!settings) return false;
		
		switch (itemType)
		{
			case RL_HeistItemType.DRILL:
				return settings.m_bAcceptsDrill && !m_bDrillCompleted;
			case RL_HeistItemType.HACKER:
				return settings.m_bAcceptsHacker && !m_bHackerCompleted;
		}
		
		return false;
	}
	
	string GetStatusText()
	{
		if (m_bIsUnlocked)
			return "Unlocked";
		
		RL_HeistTargetComponentClass settings = GetSettings();
		if (!settings)
			return "Locked";
		
		array<string> needed = {};
		
		if (settings.m_bAcceptsDrill && !m_bDrillCompleted)
			needed.Insert("Drill");
		if (settings.m_bAcceptsHacker && !m_bHackerCompleted)
			needed.Insert("Hack");
		
		if (needed.Count() == 0)
			return "Ready";
		
		string conjunction;
		if (settings.m_bRequireAllTypes)
			conjunction = " and ";
		else
			conjunction = " or ";
		string neededText = "";
		for (int i = 0; i < needed.Count(); i++)
		{
			if (i > 0)
				neededText += conjunction;
			neededText += needed[i];
		}
		
		return string.Format("Needs: %1", neededText);
	}
	
	void Reset()
	{
		if (!Replication.IsServer()) return;
		m_bIsUnlocked = false;
		m_bDrillCompleted = false;
		m_bHackerCompleted = false;
		
		Replication.BumpMe();
	}
	
	protected override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteBool(m_bIsUnlocked);
		writer.WriteBool(m_bDrillCompleted);
		writer.WriteBool(m_bHackerCompleted);
		return true;
	}
	
	protected override bool RplLoad(ScriptBitReader reader)
	{
		reader.ReadBool(m_bIsUnlocked);
		reader.ReadBool(m_bDrillCompleted);
		reader.ReadBool(m_bHackerCompleted);
		return true;
	}
	
	// Called when unlocked state changes on client
	protected void OnUnlockedChanged()
	{
	}
}