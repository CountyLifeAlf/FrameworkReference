//! The player's map legend choices (hidden categories, panel hidden) for the whole game profile, in
//! $profile:NarcosLife/MapLegend.json. A file of its own like RL_PhoneSettingsFile: the vanilla game rewrites its user
//! settings without mod modules, so a ModuleGameSettings module would be lost every session.
class RL_MapLegendSettings
{
	protected static const int SCHEMA_VERSION = 1;
	protected static const int MAX_FILE_BYTES = 4096;

	protected static ref RL_MapLegendSettings s_Instance;

	protected ref set<string> m_aHidden = new set<string>();
	protected bool m_bPanelHidden;
	protected bool m_bLastSaveFailed;

	//------------------------------------------------------------------------------------------------
	//! Reads the file the first time it is needed
	static RL_MapLegendSettings Get()
	{
		if (!s_Instance)
		{
			s_Instance = new RL_MapLegendSettings();
			s_Instance.Load();
		}
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetPath()
	{
		return "$profile:NarcosLife/MapLegend.json";
	}

	//------------------------------------------------------------------------------------------------
	protected void Load()
	{
		string path = GetPath();
		if (!FileIO.FileExists(path))
			return;

		if (Read(path))
			return;

		// Kept for review; the next change writes a fresh file
		FileIO.CopyFile(path, path + ".invalid");
		m_aHidden.Clear();
		m_bPanelHidden = false;
		Print("[RL_MapLegendSettings] Could not read " + path + ", using defaults (original kept as .invalid)", LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Read(string path)
	{
		FileHandle handle = FileIO.OpenFile(path, FileMode.READ);
		if (!handle)
			return false;
		int fileLength = handle.GetLength();
		handle.Close();
		if (fileLength > MAX_FILE_BYTES)
			return false;

		JsonLoadContext context = new JsonLoadContext();
		if (!context.LoadFromFile(path))
			return false;

		int version;
		if (!context.ReadValue("version", version) || version != SCHEMA_VERSION)
			return false;

		// Category IDs are lowercase words, so a comma list is enough
		string hidden;
		if (context.ReadValue("hidden", hidden))
		{
			array<string> ids = {};
			hidden.Split(",", ids, true);
			foreach (string id : ids)
			{
				m_aHidden.Insert(id);
			}
		}

		bool panelHidden;
		if (context.ReadValue("panelHidden", panelHidden))
			m_bPanelHidden = panelHidden;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes every setting right away. Returns false when the file could not be written.
	bool Save()
	{
		FileIO.MakeDirectory("$profile:NarcosLife");
		string path = GetPath();

		string hidden;
		foreach (string id : m_aHidden)
		{
			if (!hidden.IsEmpty())
				hidden += ",";
			hidden += id;
		}

		JsonSaveContext context = new JsonSaveContext();
		bool written = context.WriteValue("version", SCHEMA_VERSION)
			&& context.WriteValue("hidden", hidden)
			&& context.WriteValue("panelHidden", m_bPanelHidden)
			&& context.SaveToFile(path);

		m_bLastSaveFailed = !written || !FileIO.FileExists(path);
		if (m_bLastSaveFailed)
			Print("[RL_MapLegendSettings] Failed to write " + path, LogLevel.ERROR);

		return !m_bLastSaveFailed;
	}

	//------------------------------------------------------------------------------------------------
	bool IsHidden(string categoryId)
	{
		return m_aHidden.Contains(categoryId);
	}

	//------------------------------------------------------------------------------------------------
	//! Changes one category without saving; call Save once the change is complete
	void SetHidden(string categoryId, bool hidden)
	{
		if (hidden)
			m_aHidden.Insert(categoryId);
		else
			m_aHidden.RemoveItem(categoryId);
	}

	//------------------------------------------------------------------------------------------------
	void ShowAll()
	{
		m_aHidden.Clear();
	}

	//------------------------------------------------------------------------------------------------
	bool IsPanelHidden()
	{
		return m_bPanelHidden;
	}

	//------------------------------------------------------------------------------------------------
	void SetPanelHidden(bool hidden)
	{
		m_bPanelHidden = hidden;
	}

	//------------------------------------------------------------------------------------------------
	bool LastSaveFailed()
	{
		return m_bLastSaveFailed;
	}
}
