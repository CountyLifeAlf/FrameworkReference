// Kevin's route for the console trial: a mod settings module in the game settings (.save/settings), written the way
// the vanilla SCR_WorkshopAddonManagerPresetStorage / SCR_WorkshopSettings write theirs (fill an instance, then
// BaseContainerTools.ReadFromInstance), with the data built into one string. On PC the vanilla game drops unknown
// modules when it loads its settings without the mod; this shows whether a console keeps it.
class RL_StorageProbeSettings : ModuleGameSettings
{
	[Attribute(desc: "Console storage trial: time the probe last wrote this, as a string")]
	string m_sProbe;
}

// Console storage trial (2026-11-17): which places a console really keeps between game sessions.
// On Xbox and PlayStation RL_PhoneSettingsFile.Save fails (SaveToFile or FileExists, $profile:NarcosLife/...), so
// this checks five places side by side. Each one writes a tiny value and reads it back; a value already there at the
// start was written by an earlier session, which is the part that matters. The files are a few bytes and stay.
// Runs once per game session, only where RL_LocalContacts uses the console store; the result goes to the server in
// the contact storage report (SCR_ChimeraCharacter.ReportContactStorage) as 4 bits per place:
// 1 = found from an earlier session, 2 = saved, 4 = exists after the write, 8 = read back ok.
class RL_ConsoleStorageProbe
{
	protected static bool s_bRan;

	//! Result bits for the five places, or -1 when it already ran this session
	static int RunOnce()
	{
		if (s_bRan || RL_Utils.IsDedicatedServer())
			return -1;
		s_bRan = true;

		int stamp = System.GetUnixTime();
		int result;
		for (int i = 0; i < 4; i++)
		{
			result |= ProbeFile(i, stamp) << (4 * i);
		}
		result |= ProbeModule(stamp) << 16;

		Print("[RL_ConsoleStorageProbe] " + Describe(result), LogLevel.NORMAL);
		return result;
	}

	//! 0 = the current NarcosLife subfolder, 1 = profile root (Kevin's idea), 2 = $saves:, 3 = a file next to the game
	//! settings, 4 = a mod module inside the game settings (Kevin's original route, ReadFromInstance)
	static string LocationName(int index)
	{
		switch (index)
		{
			case 0: return "subfolder";
			case 1: return "root";
			case 2: return "saves";
			case 3: return "settings";
			case 4: return "module";
		}
		return "unknown";
	}

	//! "subfolder=-SER root=FSER ...": F found from an earlier session, S saved, E exists, R read back, - failed
	static string Describe(int result)
	{
		if (result < 0)
			return "not run";

		string text;
		for (int i = 0; i < 5; i++)
		{
			int bits = (result >> (4 * i)) & 15;
			if (i > 0)
				text += " ";
			text += LocationName(i) + "=" + Flag(bits, 1, "F") + Flag(bits, 2, "S") + Flag(bits, 4, "E") + Flag(bits, 8, "R");
		}
		return text;
	}

	protected static string Flag(int bits, int bit, string letter)
	{
		if ((bits & bit) != 0)
			return letter;
		return "-";
	}

	protected static string ProbePath(int index)
	{
		switch (index)
		{
			case 0: return "$profile:NarcosLife/StorageProbe.json";
			case 1: return "$profile:NarcosLife_StorageProbe.json";
			case 2: return "$saves:NarcosLife_StorageProbe.json";
			case 3: return "$profile:.save/settings/NarcosLife_StorageProbe.json";
		}
		return string.Empty;
	}

	protected static int ProbeFile(int index, int stamp)
	{
		string path = ProbePath(index);
		int bits;

		// LoadFromFile alone, in case FileExists is what fails on consoles
		int previous;
		JsonLoadContext before = new JsonLoadContext();
		if (before.LoadFromFile(path) && before.ReadValue("stamp", previous) && previous > 0)
			bits |= 1;

		if (index == 0)
			FileIO.MakeDirectory("$profile:NarcosLife");

		JsonSaveContext writer = new JsonSaveContext();
		if (writer.WriteValue("stamp", stamp) && writer.SaveToFile(path))
			bits |= 2;

		if (FileIO.FileExists(path))
			bits |= 4;

		int readBack;
		JsonLoadContext after = new JsonLoadContext();
		if (after.LoadFromFile(path) && after.ReadValue("stamp", readBack) && readBack == stamp)
			bits |= 8;

		return bits;
	}

	//! The module only changes in memory here; RL_LocalContacts saves the settings right after the probe
	protected static int ProbeModule(int stamp)
	{
		UserSettings userSettings = GetGame().GetGameUserSettings();
		if (!userSettings)
			return 0;

		BaseContainer container = userSettings.GetModule("RL_StorageProbeSettings");
		if (!container)
			return 0;

		int bits;
		RL_StorageProbeSettings before = new RL_StorageProbeSettings();
		BaseContainerTools.WriteToInstance(before, container);
		// ToInt() on an empty string is a VM exception ("Wrong parameter value")
		if (!before.m_sProbe.IsEmpty() && before.m_sProbe.ToInt() > 0)
			bits |= 1;

		RL_StorageProbeSettings data = new RL_StorageProbeSettings();
		data.m_sProbe = stamp.ToString();
		BaseContainerTools.ReadFromInstance(data, container);
		GetGame().UserSettingsChanged();
		bits |= 2;

		string stored;
		if (container.Get("m_sProbe", stored) && stored == data.m_sProbe)
			bits |= 4;

		RL_StorageProbeSettings after = new RL_StorageProbeSettings();
		BaseContainerTools.WriteToInstance(after, container);
		if (after.m_sProbe == data.m_sProbe)
			bits |= 8;

		return bits;
	}
}
