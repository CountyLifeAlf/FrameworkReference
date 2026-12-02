class RL_PerksRegistry
{
	protected static const string PERK_CONFIG_PATH = "{5AFE299F7D419846}Configs/Perks/PerkList.conf";
	protected static ref RL_PerksRegistry s_instance;

	protected ref RL_PerksConfig m_config;
	protected bool m_loaded;

	static RL_PerksRegistry GetInstance()
	{
		if (!s_instance)
			s_instance = new RL_PerksRegistry();
		return s_instance;
	}

	array<ref RL_PerkDefinition> GetAll()
	{
		EnsureLoaded();
		if (!m_config) return null;
		return m_config.Perks;
	}

	RL_PerkDefinition GetById(string perkId)
	{
		if (perkId.IsEmpty()) return null;
		array<ref RL_PerkDefinition> all = GetAll();
		if (!all) return null;

		foreach (RL_PerkDefinition def : all)
		{
			if (def && def.perkId == perkId)
				return def;
		}
		return null;
	}

	RL_PerkTier GetTier(string perkId, int tierLevel)
	{
		RL_PerkDefinition def = GetById(perkId);
		if (!def) return null;
		return def.GetTier(tierLevel);
	}

	protected void EnsureLoaded()
	{
		if (m_loaded) return;
		m_loaded = true;

		Resource res = BaseContainerTools.LoadContainer(PERK_CONFIG_PATH);
		if (!res)
		{
			Print("[RL_PerksRegistry] Failed to load perk config: " + PERK_CONFIG_PATH, LogLevel.ERROR);
			return;
		}

		m_config = RL_PerksConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(res.GetResource().ToBaseContainer()));
		if (!m_config)
			Print("[RL_PerksRegistry] Failed to instantiate RL_PerksConfig from " + PERK_CONFIG_PATH, LogLevel.ERROR);
	}
}
