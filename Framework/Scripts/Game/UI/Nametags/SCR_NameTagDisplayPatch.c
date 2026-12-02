modded class SCR_NameTagDisplay 
{																		
	protected int m_iRLContactsVersion = -1;

	override protected void ProcessFiltered()
	{
		if (!s_NametagCfg) return;
		
		super.ProcessFiltered();
		RefreshContactNames();
	}

	//! Re-reads names on every tag after the local contact book changes
	protected void RefreshContactNames()
	{
		int version = RL_LocalContacts.Get().GetVersion();
		if (version == m_iRLContactsVersion)
			return;
		m_iRLContactsVersion = version;

		foreach (SCR_NameTagData tag : m_aNameTags)
		{
			if (tag)
				tag.m_Flags |= ENameTagFlags.NAME_UPDATE;
		}
	}
	
	override protected bool CheckFilters(notnull IEntity entity)
	{
		// Show all name tags
		return true;
	}
}
