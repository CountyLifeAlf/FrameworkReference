class RL_LocalContact
{
	string m_sId;
	string m_sName;
	int m_iSource;
	int m_iAddedAt;
}

// Where PC keeps contacts, in the game's own user settings (ReforgerGameSettings.conf).
// Xbox and PlayStation use the base game's loading-tips list instead (RL_LocalContacts.UseTipsStore): the console
// game drops this mod module whenever it loads its settings without the mod, so contacts never survived a restart.
class RL_ContactSettings : ModuleGameSettings
{
	[Attribute(desc: "Phone contacts of every character on this profile, one per entry: owner|number|name|source|addedAt")]
	ref array<string> m_aContacts;

	[Attribute(desc: "Characters whose old $profile:NarcosLife/Contacts file was already imported")]
	ref array<string> m_aImportedOwners;
}

// Client-only contact book stored in RL_ContactSettings. Each character has its own book, and one game profile holds
// the books of every character played on it.
// Display-only: nothing on the server reads it, and contact names are never sent over the network.
// Each entry keeps the character ID beside the name so staff can audit a player's book.
class RL_LocalContacts
{
	static const int MAX_CONTACTS = 200;
	//! Every character on the profile together
	protected static const int MAX_STORED_CONTACTS = 1000;
	protected static const int MAX_IMPORTED_OWNERS = 50;
	protected static const int LEGACY_SCHEMA_VERSION = 1;
	protected static const int LEGACY_MAX_FILE_BYTES = 65536;

	protected static ref RL_LocalContacts s_Instance;

	protected string m_sOwnerId;
	//! True once m_sOwnerId's book was read from the settings; nothing is written before that
	protected bool m_bLoaded;
	//! Console store: the book lives in SCR_LoadingHints.m_aReadHints (set on every Load)
	protected bool m_bTipsStore;
	//! Entries of the profile's other characters, for MAX_STORED_CONTACTS
	protected int m_iOtherStoredCount;
	protected ref map<string, ref RL_LocalContact> m_mContacts = new map<string, ref RL_LocalContact>();
	protected ref ScriptInvokerVoid m_OnChanged;
	protected int m_iVersion;

	static RL_LocalContacts Get()
	{
		if (!s_Instance)
			s_Instance = new RL_LocalContacts();
		s_Instance.EnsureOwner();
		return s_Instance;
	}

	//! Contact name for a character, or empty if they are not a contact
	static string FindName(string characterId)
	{
		if (RL_Utils.IsDedicatedServer())
			return string.Empty;

		RL_LocalContact contact = Get().GetContact(characterId);
		if (!contact)
			return string.Empty;
		return contact.m_sName;
	}

	//! Contact name for a character, or their character ID if they are not a contact
	static string GetDisplayName(string characterId)
	{
		string name = FindName(characterId);
		if (name.IsEmpty())
			return characterId;
		return name;
	}

	ScriptInvokerVoid GetOnChanged()
	{
		if (!m_OnChanged)
			m_OnChanged = new ScriptInvokerVoid();
		return m_OnChanged;
	}

	//! Increments on every change; lets per-frame code (nametags) notice updates without subscribing
	int GetVersion()
	{
		return m_iVersion;
	}

	RL_LocalContact GetContact(string characterId)
	{
		if (characterId.IsEmpty())
			return null;
		return m_mContacts.Get(characterId);
	}

	bool HasContact(string characterId)
	{
		return GetContact(characterId) != null;
	}

	int GetCount()
	{
		return m_mContacts.Count();
	}

	//! All contacts sorted by name
	void GetAll(notnull array<RL_LocalContact> contacts)
	{
		contacts.Clear();
		array<string> sortKeys = {};
		map<string, RL_LocalContact> byKey = new map<string, RL_LocalContact>();
		foreach (string id, RL_LocalContact contact : m_mContacts)
		{
			string key = contact.m_sName;
			key.ToLower();
			key = key + "|" + id;
			sortKeys.Insert(key);
			byKey.Insert(key, contact);
		}
		sortKeys.Sort();
		foreach (string key : sortKeys)
		{
			contacts.Insert(byKey.Get(key));
		}
	}

	bool SetContact(string characterId, string name, int source, out string reason)
	{
		reason = string.Empty;
		if (!m_bLoaded)
		{
			reason = "Contacts are not ready yet";
			return false;
		}

		if (!RL_ContactNameUtils.IsValidCharacterId(characterId) || characterId == m_sOwnerId)
		{
			reason = "Invalid number";
			return false;
		}

		string validName;
		if (!RL_ContactNameUtils.Validate(name, validName, reason))
			return false;

		RL_LocalContact contact = m_mContacts.Get(characterId);
		if (!contact)
		{
			if (m_mContacts.Count() >= MAX_CONTACTS)
			{
				reason = string.Format("Contact list is full (%1)", MAX_CONTACTS);
				return false;
			}

			if (m_mContacts.Count() + m_iOtherStoredCount >= GetMaxStored())
			{
				reason = "Contact storage is full. Delete contacts on your other characters.";
				return false;
			}

			contact = new RL_LocalContact();
			contact.m_sId = characterId;
			contact.m_iSource = source;
			contact.m_iAddedAt = System.GetUnixTime();
			m_mContacts.Insert(characterId, contact);
		}

		contact.m_sName = validName;
		OnContactsChanged();
		return true;
	}

	bool RemoveContact(string characterId)
	{
		if (!m_bLoaded || !m_mContacts.Contains(characterId))
			return false;

		m_mContacts.Remove(characterId);
		OnContactsChanged();
		return true;
	}

	protected void EnsureOwner()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		SCR_ChimeraCharacter localCharacter = RL_Utils.GetLocalCharacter();
		if (!localCharacter)
			return;

		string ownerId = localCharacter.GetCharacterId();
		if ((m_bLoaded && ownerId == m_sOwnerId) || !RL_ContactNameUtils.IsValidCharacterId(ownerId))
			return;

		// The previous character's changes were saved when they were made
		Load(ownerId);
	}

	protected static BaseContainer GetSettings()
	{
		UserSettings userSettings = GetGame().GetGameUserSettings();
		if (!userSettings)
			return null;
		return userSettings.GetModule("RL_ContactSettings");
	}

	//! Trial 2026-11-17: Xbox and PlayStation keep contacts in the base game's loading-tips list, which the game keeps
	//! when it resaves its settings without the mod (tested on PC). PC stays on RL_ContactSettings.
	//! The -rlContactsTipsStore launch option uses the console store on PC, for testing only.
	protected static bool UseTipsStore()
	{
		if (System.IsCLIParam("rlContactsTipsStore"))
			return true;

		switch (System.GetPlatform())
		{
			case EPlatform.XBOX_ONE:
			case EPlatform.XBOX_ONE_S:
			case EPlatform.XBOX_ONE_X:
			case EPlatform.XBOX_SERIES_S:
			case EPlatform.XBOX_SERIES_X:
			case EPlatform.PS4:
			case EPlatform.PS5:
			case EPlatform.PS5_PRO:
				return true;
		}
		return false;
	}

	//! Vanilla SCR_LoadingHints: m_aReadHints lists the loading-screen tips already shown. The vanilla loading screen
	//! reads the whole list, adds tips and writes it back, so entries it doesn't know are kept and never shown.
	protected static BaseContainer GetTipsModule()
	{
		UserSettings userSettings = GetGame().GetGameUserSettings();
		if (!userSettings)
			return null;
		return userSettings.GetModule("SCR_LoadingHints");
	}

	//! Marks contact entries in the tips list; anything without it is a real tip and is left alone
	protected static string TipsPrefix()
	{
		return "NLRC1|";
	}

	//! Contact entries of every character in the tips list, without the prefix: owner|number|name|source|addedAt
	protected static array<string> ReadTipsEntries(notnull BaseContainer tipsModule)
	{
		array<string> tips;
		tipsModule.Get("m_aReadHints", tips);

		array<string> entries = {};
		if (!tips)
			return entries;

		string prefix = TipsPrefix();
		int prefixLength = prefix.Length();
		foreach (string tip : tips)
		{
			if (tip.StartsWith(prefix))
				entries.Insert(tip.Substring(prefixLength, tip.Length() - prefixLength));
		}
		return entries;
	}

	//! Contacts of every character on the profile together. Lower on consoles while their settings size limit is unknown.
	protected int GetMaxStored()
	{
		if (m_bTipsStore)
			return 250;
		return MAX_STORED_CONTACTS;
	}

	//! Owner character ID of a stored entry, or empty when it is malformed
	protected static string GetEntryOwner(string entry)
	{
		int separator = entry.IndexOf("|");
		if (separator < 1)
			return string.Empty;
		return entry.Substring(0, separator);
	}

	protected void Load(string ownerId)
	{
		bool wasLoaded = m_bLoaded;
		m_sOwnerId = ownerId;
		m_bLoaded = false;
		m_iOtherStoredCount = 0;
		m_mContacts.Clear();
		m_bTipsStore = UseTipsStore();

		BaseContainer settings;
		if (m_bTipsStore)
			settings = GetTipsModule();
		else
			settings = GetSettings();

		if (!settings)
		{
			// Retried on the next Get()
			if (wasLoaded)
				NotifyChanged();
			return;
		}

		array<string> stored;
		if (m_bTipsStore)
			stored = ReadTipsEntries(settings);
		else
			settings.Get("m_aContacts", stored);

		int dropped;
		if (stored)
		{
			foreach (string entry : stored)
			{
				string entryOwner = GetEntryOwner(entry);
				if (entryOwner.IsEmpty())
				{
					dropped++;
					continue;
				}

				if (entryOwner != ownerId)
				{
					m_iOtherStoredCount++;
					continue;
				}

				// owner|id|name|source|addedAt
				array<string> parts = {};
				entry.Split("|", parts, false);
				if (parts.Count() != 5 || !AddLoadedContact(m_mContacts, ownerId, parts[1], parts[2], parts[3].ToInt(), parts[4].ToInt()))
					dropped++;
			}
		}

		m_bLoaded = true;

		// The old contacts file and its import marker are PC only: consoles cannot write $profile files
		bool imported;
		if (!m_bTipsStore)
			imported = ImportLegacyFile(settings, ownerId);
		if (dropped > 0)
			Print("[RL_LocalContacts] Dropped " + dropped.ToString() + " invalid saved contacts for " + ownerId, LogLevel.WARNING);

		// Rewrites without the dropped entries and stores the import marker
		if (dropped > 0 || imported)
			Save();

		if (m_bTipsStore)
		{
			Print("[RL_LocalContacts] Loaded " + m_mContacts.Count().ToString() + " contacts for " + ownerId + " from the console store", LogLevel.NORMAL);
			int probe = RL_ConsoleStorageProbe.RunOnce();
			// The probe's settings module only changed in memory
			if (probe >= 0)
				QueueTipsSave();
			SCR_ChimeraCharacter localCharacter = RL_Utils.GetLocalCharacter();
			if (localCharacter)
				localCharacter.ReportContactStorage(m_mContacts.Count(), m_mContacts.Count() + m_iOtherStoredCount, probe);
		}

		NotifyChanged();
	}

	//! Validates one saved contact and adds it; false when it is dropped
	protected bool AddLoadedContact(notnull map<string, ref RL_LocalContact> contacts, string ownerId, string id, string name, int source, int addedAt)
	{
		if (contacts.Count() >= MAX_CONTACTS)
			return false;

		string validName, reason;
		if (!RL_ContactNameUtils.IsValidCharacterId(id) || id == ownerId || contacts.Contains(id)
			|| !RL_ContactNameUtils.IsValidSource(source) || !RL_ContactNameUtils.Validate(name, validName, reason))
			return false;

		RL_LocalContact contact = new RL_LocalContact();
		contact.m_sId = id;
		contact.m_sName = validName;
		contact.m_iSource = source;
		contact.m_iAddedAt = addedAt;
		contacts.Insert(id, contact);
		return true;
	}

	//! Imports $profile:NarcosLife/Contacts/<owner>.json, where contacts were kept before they moved to the settings.
	//! Runs once per character; the file is left in place. Returns true when the settings changed.
	protected bool ImportLegacyFile(notnull BaseContainer settings, string ownerId)
	{
		array<string> importedOwners;
		settings.Get("m_aImportedOwners", importedOwners);
		if (!importedOwners)
			importedOwners = {};
		if (importedOwners.Contains(ownerId))
			return false;

		string path = "$profile:NarcosLife/Contacts/" + ownerId + ".json";
		if (FileIO.FileExists(path))
		{
			map<string, ref RL_LocalContact> legacy = new map<string, ref RL_LocalContact>();
			if (ReadLegacyFile(path, ownerId, legacy))
			{
				int added;
				foreach (string id, RL_LocalContact contact : legacy)
				{
					if (m_mContacts.Contains(id) || m_mContacts.Count() >= MAX_CONTACTS || m_mContacts.Count() + m_iOtherStoredCount >= MAX_STORED_CONTACTS)
						continue;

					m_mContacts.Insert(id, contact);
					added++;
				}
				Print("[RL_LocalContacts] Imported " + added.ToString() + " contacts from " + path, LogLevel.NORMAL);
			}
			else
			{
				Print("[RL_LocalContacts] Could not read " + path + ", nothing imported (file left in place)", LogLevel.WARNING);
			}
		}

		importedOwners.Insert(ownerId);
		while (importedOwners.Count() > MAX_IMPORTED_OWNERS)
			importedOwners.RemoveOrdered(0);
		settings.Set("m_aImportedOwners", importedOwners);
		return true;
	}

	//! Parses the old JSON file into `loaded` only
	protected bool ReadLegacyFile(string path, string ownerId, notnull map<string, ref RL_LocalContact> loaded)
	{
		FileHandle handle = FileIO.OpenFile(path, FileMode.READ);
		if (!handle)
			return false;
		int fileLength = handle.GetLength();
		handle.Close();
		if (fileLength > LEGACY_MAX_FILE_BYTES)
			return false;

		JsonLoadContext context = new JsonLoadContext();
		if (!context.LoadFromFile(path))
			return false;

		int version;
		if (!context.ReadValue("version", version) || version != LEGACY_SCHEMA_VERSION)
			return false;

		string fileOwner;
		if (!context.ReadValue("owner", fileOwner) || fileOwner != ownerId)
			return false;

		array<string> entries = {};
		if (!context.ReadValue("contacts", entries))
			return false;

		foreach (string entry : entries)
		{
			// id|name|source|addedAt
			array<string> parts = {};
			entry.Split("|", parts, false);
			if (parts.Count() == 4)
				AddLoadedContact(loaded, ownerId, parts[0], parts[1], parts[2].ToInt(), parts[3].ToInt());
		}

		return true;
	}

	protected void OnContactsChanged()
	{
		Save();
		NotifyChanged();
	}

	protected void NotifyChanged()
	{
		m_iVersion++;
		if (m_OnChanged)
			m_OnChanged.Invoke();
	}

	//! Replaces this character's entries in the settings and saves them right away, like the callsign
	protected void Save()
	{
		if (!m_bLoaded)
			return;

		if (m_bTipsStore)
		{
			SaveToTips();
			return;
		}

		BaseContainer settings = GetSettings();
		if (!settings)
		{
			Print("[RL_LocalContacts] Contact settings are unavailable, changes for " + m_sOwnerId + " were not saved", LogLevel.ERROR);
			return;
		}

		array<string> stored;
		settings.Get("m_aContacts", stored);

		array<string> entries = {};
		if (stored)
		{
			// Keeps the profile's other characters; drops this character's old entries and malformed ones
			foreach (string entry : stored)
			{
				string entryOwner = GetEntryOwner(entry);
				if (!entryOwner.IsEmpty() && entryOwner != m_sOwnerId)
					entries.Insert(entry);
			}
		}

		foreach (string id, RL_LocalContact contact : m_mContacts)
		{
			entries.Insert(m_sOwnerId + "|" + contact.m_sId + "|" + contact.m_sName + "|" + contact.m_iSource.ToString() + "|" + contact.m_iAddedAt.ToString());
		}

		settings.Set("m_aContacts", entries);
		GetGame().UserSettingsChanged();
		GetGame().SaveUserSettings();
	}

	//! Console store: replaces this character's entries in the loading-tips list and saves right away (a suspended or
	//! closed console app may never reach the exit save). Real tips and the profile's other characters are kept.
	protected void SaveToTips()
	{
		BaseContainer tipsModule = GetTipsModule();
		if (!tipsModule)
		{
			Print("[RL_LocalContacts] Loading-tips settings are unavailable, changes for " + m_sOwnerId + " were not saved", LogLevel.ERROR);
			return;
		}

		string prefix = TipsPrefix();
		int prefixLength = prefix.Length();
		string ownPrefix = prefix + m_sOwnerId + "|";

		array<string> tips;
		tipsModule.Get("m_aReadHints", tips);

		array<string> entries = {};
		if (tips)
		{
			foreach (string tip : tips)
			{
				if (tip.StartsWith(ownPrefix))
					continue;

				// Malformed contact entries are dropped
				if (tip.StartsWith(prefix) && GetEntryOwner(tip.Substring(prefixLength, tip.Length() - prefixLength)).IsEmpty())
					continue;

				entries.Insert(tip);
			}
		}

		foreach (string id, RL_LocalContact contact : m_mContacts)
		{
			entries.Insert(ownPrefix + contact.m_sId + "|" + contact.m_sName + "|" + contact.m_iSource.ToString() + "|" + contact.m_iAddedAt.ToString());
		}

		tipsModule.Set("m_aReadHints", entries);
		GetGame().UserSettingsChanged();
		QueueTipsSave();
	}

	//! The platform drops a settings save that starts while another one is still running ("Save data transaction to
	//! 'settings' failed. Another transaction in progress.") and script is never told. The tips list above is already
	//! updated, so the exit save has it too; the save itself waits a second to group changes made together, and is
	//! repeated once 10 s later in case it met another save.
	protected void QueueTipsSave()
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(SaveSettingsNow);
		queue.Remove(SaveSettingsAgain);
		queue.CallLater(SaveSettingsNow, 1000, false);
	}

	protected void SaveSettingsNow()
	{
		GetGame().SaveUserSettings();
		GetGame().GetCallqueue().CallLater(SaveSettingsAgain, 10000, false);
	}

	protected void SaveSettingsAgain()
	{
		GetGame().SaveUserSettings();
	}
}
