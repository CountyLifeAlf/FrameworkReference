// Where the phone settings were kept until they moved to RL_PhoneSettingsFile. The vanilla game drops this module
// whenever it loads its settings without the mod (startup, the main menu) and saves them again, so the values never
// survived going back to the menu. It is only read once now, to carry anything still in it into the file.
class RL_PhoneSettings : ModuleGameSettings {
	[Attribute("100", UIWidgets.Slider, "Radio Volume", "1 100 1")]
	float RadioVolume;

	[Attribute("1", UIWidgets.CheckBox, "Show my department badge on Chatter-Bait posts")]
	bool ShowDepartmentBadge;

	[Attribute("", UIWidgets.EditBox, "Callsign prefix shown before my name on job-faction map markers")]
	string MapPrefix;

	[Attribute("0", UIWidgets.Slider, "Police ranks the MDT shows me below my whitelisted rank", "0 3 1")]
	int MdtRankDrop;

	static const int MAP_PREFIX_MAX = 5;
	protected static const string MAP_PREFIX_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";

	static void LoadPhoneSettings() {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_RadioUtils.SetRadioVolume(RL_PhoneSettingsFile.Get().m_fRadioVolume);
	}

	static void SavePhoneSettings() {
		if (RL_Utils.IsDedicatedServer()) return;
		RL_PhoneSettingsFile file = RL_PhoneSettingsFile.Get();
		file.m_fRadioVolume = RL_RadioUtils.GetRadioVolume();
		file.Save();
	}

	static bool GetShowDepartmentBadge() {
		if (RL_Utils.IsDedicatedServer()) return false;
		return RL_PhoneSettingsFile.Get().m_bShowDepartmentBadge;
	}

	//! Returns false when the file could not be written, so callers don't claim the choice was saved
	static bool SetShowDepartmentBadge(bool show) {
		if (RL_Utils.IsDedicatedServer()) return false;
		RL_PhoneSettingsFile file = RL_PhoneSettingsFile.Get();
		file.m_bShowDepartmentBadge = show;
		return file.Save();
	}

	//! Saved map callsign prefix, already formatted
	static string GetMapPrefix() {
		if (RL_Utils.IsDedicatedServer()) return string.Empty;
		return FormatMapPrefix(RL_PhoneSettingsFile.Get().m_sMapPrefix);
	}

	//! Formats, saves and sends the prefix to the server. Returns the saved value.
	//! stored is false when the file could not be written: the server still gets it, but it is lost when the game restarts.
	static string SetMapPrefix(string prefix, out bool stored) {
		stored = false;
		if (RL_Utils.IsDedicatedServer()) return string.Empty;
		prefix = FormatMapPrefix(prefix);

		RL_PhoneSettingsFile file = RL_PhoneSettingsFile.Get();
		file.m_sMapPrefix = prefix;
		stored = file.Save();

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.SendMapPrefix(prefix);
		return prefix;
	}

	//! Saved MDT rank drop, 0 to RL_MdtService.RANK_DROP_MAX
	static int GetMdtRankDrop() {
		if (RL_Utils.IsDedicatedServer()) return 0;
		return Math.ClampInt(RL_PhoneSettingsFile.Get().m_iMdtRankDrop, 0, RL_MdtService.RANK_DROP_MAX);
	}

	//! Saves the drop and sends it to the server. Returns the saved value.
	static int SetMdtRankDrop(int drop) {
		if (RL_Utils.IsDedicatedServer()) return 0;
		drop = Math.ClampInt(drop, 0, RL_MdtService.RANK_DROP_MAX);

		RL_PhoneSettingsFile file = RL_PhoneSettingsFile.Get();
		file.m_iMdtRankDrop = drop;
		file.Save();

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.SendMdtRankDrop(drop);
		return drop;
	}

	//! Uppercase A-Z, 0-9 and '-' only, at most MAP_PREFIX_MAX characters. Runs in the player's game.
	static string FormatMapPrefix(string prefix) {
		prefix.ToUpper();
		string result;
		for (int i = 0; i < prefix.Length() && result.Length() < MAP_PREFIX_MAX; i++) {
			string c = prefix.Get(i);
			if (MAP_PREFIX_CHARS.Contains(c)) result += c;
		}
		return result;
	}
}

// Client-only phone settings (callsign, radio volume, department badge, MDT rank) for the whole game profile, in
// $profile:NarcosLife/PhoneSettings.json. A file of its own, because the vanilla game rewrites its user settings
// without mod modules. Values are kept raw here; RL_PhoneSettings formats and clamps them.
class RL_PhoneSettingsFile
{
	protected static const int SCHEMA_VERSION = 1;
	protected static const int MAX_FILE_BYTES = 4096;

	protected static ref RL_PhoneSettingsFile s_Instance;

	string m_sMapPrefix;
	float m_fRadioVolume = 1.0;
	bool m_bShowDepartmentBadge = true;
	int m_iMdtRankDrop;

	//! Reads the file the first time it is needed
	static RL_PhoneSettingsFile Get()
	{
		if (!s_Instance)
		{
			s_Instance = new RL_PhoneSettingsFile();
			s_Instance.Load();
		}
		return s_Instance;
	}

	protected static string GetPath()
	{
		return "$profile:NarcosLife/PhoneSettings.json";
	}

	protected void Load()
	{
		string path = GetPath();
		if (FileIO.FileExists(path))
		{
			if (Read(path))
				return;

			// Kept for review; the file is written again below
			FileIO.CopyFile(path, path + ".invalid");
			Print("[RL_PhoneSettingsFile] Could not read " + path + ", starting from the game settings (original kept as .invalid)", LogLevel.WARNING);
		}

		// First run: carry over whatever the game settings still hold, then write the file
		ReadGameSettings();
		if (Save())
			Print("[RL_PhoneSettingsFile] Created " + path + " (callsign '" + m_sMapPrefix + "')", LogLevel.NORMAL);
	}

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

		// A missing value keeps its default
		string prefix;
		if (context.ReadValue("mapPrefix", prefix))
			m_sMapPrefix = prefix;

		float volume;
		if (context.ReadValue("radioVolume", volume))
			m_fRadioVolume = Math.Clamp(volume, 0, 1);

		bool showBadge;
		if (context.ReadValue("showDepartmentBadge", showBadge))
			m_bShowDepartmentBadge = showBadge;

		int rankDrop;
		if (context.ReadValue("mdtRankDrop", rankDrop))
			m_iMdtRankDrop = rankDrop;

		return true;
	}

	//! The old RL_PhoneSettings module, which only still has values if they were set in this game session
	protected void ReadGameSettings()
	{
		UserSettings userSettings = GetGame().GetGameUserSettings();
		if (!userSettings)
			return;

		BaseContainer settings = userSettings.GetModule("RL_PhoneSettings");
		if (!settings)
			return;

		string prefix;
		if (settings.Get("MapPrefix", prefix))
			m_sMapPrefix = prefix;

		// Stored 0-1; the attribute default is 100, which means full volume
		float volume;
		if (settings.Get("RadioVolume", volume) && volume >= 0 && volume <= 100)
			m_fRadioVolume = Math.Clamp(volume, 0, 1);

		bool showBadge;
		if (settings.Get("ShowDepartmentBadge", showBadge))
			m_bShowDepartmentBadge = showBadge;

		int rankDrop;
		if (settings.Get("MdtRankDrop", rankDrop))
			m_iMdtRankDrop = rankDrop;
	}

	//! Writes every setting right away. Returns false when the file could not be written.
	bool Save()
	{
		FileIO.MakeDirectory("$profile:NarcosLife");
		string path = GetPath();

		JsonSaveContext context = new JsonSaveContext();
		bool written = context.WriteValue("version", SCHEMA_VERSION)
			&& context.WriteValue("mapPrefix", m_sMapPrefix)
			&& context.WriteValue("radioVolume", m_fRadioVolume)
			&& context.WriteValue("showDepartmentBadge", m_bShowDepartmentBadge)
			&& context.WriteValue("mdtRankDrop", m_iMdtRankDrop)
			&& context.SaveToFile(path);

		if (!written || !FileIO.FileExists(path))
		{
			Print("[RL_PhoneSettingsFile] Failed to write " + path, LogLevel.ERROR);
			return false;
		}

		return true;
	}
}
