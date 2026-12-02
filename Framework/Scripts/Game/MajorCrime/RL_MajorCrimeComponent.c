//! One loot point (a UserActionContext with an RL_BankGrabCashAction) whose settings differ from the site's.
//! Loot points that are not listed use the site settings.
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sContextName")]
sealed class RL_MajorCrimeLootPoint
{
	[Attribute("", UIWidgets.EditBox, "ContextName of the loot point on the building's ActionsManagerComponent (grabCash1, grabCash2, ...)")]
	string m_sContextName;

	[Attribute("1", UIWidgets.CheckBox, "Robbers can loot this point. Off: the prompt is hidden and it gives nothing")]
	bool m_bEnabled;

	[Attribute("", UIWidgets.EditBox, "Prompt text for this point (empty = the site's Grab Text)")]
	string m_sGrabText;
}

[ComponentEditorProps(category: "RL/MajorCrime", description: "Major crime site: on/off switch, texts, start requirements and loot for a robbable building")]
sealed class RL_MajorCrimeComponentClass : ScriptComponentClass
{
	// Site
	[Attribute("1", UIWidgets.CheckBox, "Robbers can start this major crime. Off: the drill prompt shows Disabled Text and nothing starts", category: "Site")]
	bool m_bEnabled;

	[Attribute("0", UIWidgets.ComboBox, "Major crime this site starts (NONE = the vault door's Major Crime Type)", category: "Site", enums: ParamEnumArray.FromEnum(RL_MajorCrimeType))]
	RL_MajorCrimeType m_eCrimeType;

	[Attribute("", UIWidgets.EditBox, "Site name on the alarm, map marker, report form and logs (empty = the vault door's Bank Name)", category: "Site")]
	string m_sSiteName;

	// Start requirements
	[Attribute("7", UIWidgets.Slider, "Police online needed to start (a dev server skips this)", "0 40 1", category: "Requirements")]
	int m_iMinPolice;

	[Attribute("{829D838AC53C484E}Prefabs/Items/Equipment/BankRobbery/VaultDrill.et", UIWidgets.ResourceNamePicker, "Item the robber must carry to start (empty = none). It is not used up", "et", category: "Requirements")]
	ResourceName m_sRequiredItem;

	[Attribute("You need a Vault Drill", UIWidgets.EditBox, "Shown when the robber does not carry the required item", category: "Requirements")]
	string m_sRequiredItemText;

	// Text. {name} is replaced with the site name
	[Attribute("This vault cannot be robbed right now", UIWidgets.EditBox, "Shown on the drill prompt while the site is off", category: "Text")]
	string m_sDisabledText;

	[Attribute("", UIWidgets.EditBox, "Crime name on the report form, police dispatch and logs (empty = Bank Robbery, Capitol Heist, ...)", category: "Text")]
	string m_sCrimeName;

	[Attribute("", UIWidgets.EditBox, "Police alarm message, {name} = site name (empty = BANK ALARM TRIGGERED at {name}; VAULT ALARM for the Capitol and Fort Knox)", category: "Text")]
	string m_sAlarmText;

	[Attribute("", UIWidgets.EditBox, "Map marker text, {name} = site name (empty = BANK ROBBERY IN PROGRESS - {name}, CAPITOL HEIST ..., FORT KNOX HEIST ...)", category: "Text")]
	string m_sMarkerText;

	[Attribute("", UIWidgets.EditBox, "Breaking news headline when the alarm goes off, {name} = site name (empty = the crime type's headline)", category: "Text")]
	string m_sBreakingNews;

	[Attribute("Grab Cash", UIWidgets.EditBox, "Loot point prompt", category: "Text")]
	string m_sGrabText;

	[Attribute("Already Emptied", UIWidgets.EditBox, "Loot point prompt once it has been looted, or once the vault's Bag Count is used up", category: "Text")]
	string m_sEmptiedText;

	[Attribute("Bag is still in the safe", UIWidgets.EditBox, "What police see on a loot point that has not been looted", category: "Text")]
	string m_sPoliceFullText;

	[Attribute("Bag was stolen", UIWidgets.EditBox, "What police see on a looted loot point", category: "Text")]
	string m_sPoliceEmptiedText;

	// Loot. Each grab gives one bag: on the robber's back, or at their feet when that fails
	[Attribute("{037D97220B59391A}Prefabs/Bergen/DuffleBag_w_money.et", UIWidgets.ResourceNamePicker, "Bag a grab spawns. It needs RL_BankMoneyComponent: that stamp is what shops check when the bag is sold", "et", category: "Loot")]
	ResourceName m_sBagPrefab;

	[Attribute("0", UIWidgets.Slider, "Bags in the vault per heist. Each grab takes one; once this many loot points are emptied the rest show Emptied Text until the police reset. 0 = a bag at every loot point", "0 50 1", category: "Loot")]
	int m_iBagCount;

	[Attribute("1", UIWidgets.CheckBox, "The Heist Planner perk can add one extra bag to a grab (it lands at the robber's feet)", category: "Loot")]
	bool m_bHeistPlannerBonus;

	[Attribute(desc: "Loot points with their own settings, matched by context name. Loot points not listed use the settings above", category: "Loot")]
	ref array<ref RL_MajorCrimeLootPoint> m_aLootPoints;

	// Rewards
	[Attribute("800", UIWidgets.Slider, "Robbery skill XP per grab", "0 10000 50", category: "Rewards")]
	int m_iRobberyXp;

	[Attribute("150", UIWidgets.Slider, "Character XP per grab", "0 10000 50", category: "Rewards")]
	int m_iCharacterXp;

	//! The listed settings for a loot point, or null when it uses the site settings
	RL_MajorCrimeLootPoint FindLootPoint(string contextName)
	{
		if (!m_aLootPoints || contextName.IsEmpty())
			return null;

		foreach (RL_MajorCrimeLootPoint point : m_aLootPoints)
		{
			if (point && point.m_sContextName == contextName)
				return point;
		}

		return null;
	}
}

//! Major crime site on a robbable building (bank, casino, Capitol treasury, Fort Knox). Sits on the building's root entity
//! next to the ActionsManagerComponent that holds the loot point contexts; the vault door (SCR_BankDoorComponent on a
//! child entity) registers itself here and reads its crime type, names and texts from it.
sealed class RL_MajorCrimeComponent : ScriptComponent
{
	// No string constants here: every const string adds to one module-wide init function that the game client caps
	// ("Too many instructions per function", 2026-11-15), so strings stay inline literals
	static const int DEFAULT_MIN_POLICE = 7;
	protected static const int MAX_SYNCED_LOOT_POINTS = 256;
	// Used only when the component has no prefab data (same values as the attribute defaults)
	protected static const int DEFAULT_ROBBERY_XP = 800;
	protected static const int DEFAULT_CHARACTER_XP = 150;

	//! Bag prefabs a site hands out that carry RL_BankMoneyComponent; a shop sale of one is checked (ValidateMajorItem).
	//! One entry per distinct prefab, so it is bounded by the sites in the world.
	protected static ref array<ResourceName> s_aLootBagPrefabs;

	//! Loot points looted in the current heist. Bounded by the building's loot point contexts; cleared on reset
	protected ref array<string> m_aRobbedLootPoints = {};
	protected SCR_BankDoorComponent m_VaultDoor;
	protected RL_MajorCrimeComponentClass m_Settings;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		m_Settings = RL_MajorCrimeComponentClass.Cast(GetComponentData(owner));
		if (Replication.IsServer())
			CheckSettings(owner);
	}

	//! Server: warns about settings that would break looting, and registers the bag prefab for the shop sale check
	protected void CheckSettings(IEntity owner)
	{
		if (!m_Settings)
			return;

		ResourceName bagPrefab = GetBagPrefab();
		Resource bagResource = Resource.Load(bagPrefab);
		if (!bagResource || !bagResource.IsValid())
			Print("[RL_MajorCrimeComponent] Bag prefab does not load: " + bagPrefab + " site=" + GetSiteName() + " at " + owner.GetOrigin(), LogLevel.WARNING);
		else if (!SCR_BaseContainerTools.FindComponentSource(bagResource, RL_BankMoneyComponent))
			Print("[RL_MajorCrimeComponent] Bag prefab has no RL_BankMoneyComponent, its bags are not stamped: " + bagPrefab, LogLevel.WARNING);
		else
			RegisterLootBagPrefab(bagPrefab);

		if (!m_Settings.m_aLootPoints || m_Settings.m_aLootPoints.IsEmpty())
			return;

		ActionsManagerComponent actionsManager = RL_Comp<ActionsManagerComponent>.Find(owner);
		if (!actionsManager)
			return;

		array<UserActionContext> contexts = {};
		actionsManager.GetContextList(contexts);
		array<string> contextNames = {};
		foreach (UserActionContext context : contexts)
		{
			contextNames.Insert(context.GetContextName());
		}

		foreach (RL_MajorCrimeLootPoint point : m_Settings.m_aLootPoints)
		{
			if (point && !contextNames.Contains(point.m_sContextName))
				Print("[RL_MajorCrimeComponent] Loot point " + point.m_sContextName + " matches no action context, site=" + GetSiteName() + " at " + owner.GetOrigin(), LogLevel.WARNING);
		}
	}

	protected static void RegisterLootBagPrefab(ResourceName prefab)
	{
		if (!s_aLootBagPrefabs)
			s_aLootBagPrefabs = {};

		if (!s_aLootBagPrefabs.Contains(prefab))
			s_aLootBagPrefabs.Insert(prefab);
	}

	//! True for a bag prefab a major crime site hands out (the bank duffle bag always counts)
	static bool IsLootBagPrefab(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return false;

		if (prefab.Contains(RL_BankGrabCashAction.DUFFLE_BAG_PREFAB))
			return true;

		if (!s_aLootBagPrefabs)
			return false;

		foreach (ResourceName lootBag : s_aLootBagPrefabs)
		{
			if (prefab.Contains(lootBag))
				return true;
		}

		return false;
	}

	// ---- Site settings ----

	bool IsEnabled()
	{
		return !m_Settings || m_Settings.m_bEnabled;
	}

	string GetDisabledText()
	{
		if (m_Settings && !m_Settings.m_sDisabledText.IsEmpty())
			return m_Settings.m_sDisabledText;
		return "This vault cannot be robbed right now";
	}

	//! NONE when the site leaves it to the vault door
	RL_MajorCrimeType GetCrimeType()
	{
		if (m_Settings)
			return m_Settings.m_eCrimeType;
		return RL_MajorCrimeType.NONE;
	}

	//! Empty when the site leaves it to the vault door
	string GetSiteName()
	{
		if (m_Settings)
			return m_Settings.m_sSiteName;
		return string.Empty;
	}

	int GetMinPolice()
	{
		if (m_Settings)
			return Math.Max(0, m_Settings.m_iMinPolice);
		return DEFAULT_MIN_POLICE;
	}

	//! Empty when no item is needed
	ResourceName GetRequiredItem()
	{
		if (m_Settings)
			return m_Settings.m_sRequiredItem;
		return GetDefaultRequiredItem();
	}

	//! The Vault Drill, needed when a door has no site settings
	static ResourceName GetDefaultRequiredItem()
	{
		return "{829D838AC53C484E}Prefabs/Items/Equipment/BankRobbery/VaultDrill.et";
	}

	string GetRequiredItemText()
	{
		if (m_Settings && !m_Settings.m_sRequiredItemText.IsEmpty())
			return m_Settings.m_sRequiredItemText;
		return "You need a Vault Drill";
	}

	//! Configured crime name; empty = the crime type's name
	string GetCrimeNameText()
	{
		if (m_Settings)
			return m_Settings.m_sCrimeName;
		return string.Empty;
	}

	//! Configured alarm text; empty = the crime type's default
	string GetAlarmText()
	{
		if (m_Settings)
			return m_Settings.m_sAlarmText;
		return string.Empty;
	}

	//! Configured map marker text; empty = the crime type's default
	string GetMarkerText()
	{
		if (m_Settings)
			return m_Settings.m_sMarkerText;
		return string.Empty;
	}

	//! Configured breaking news headline; empty = the crime type's headline
	string GetBreakingNewsText()
	{
		if (m_Settings)
			return m_Settings.m_sBreakingNews;
		return string.Empty;
	}

	//! Replaces {name} with the site name
	static string FillSiteName(string text, string siteName)
	{
		string result = text;
		result.Replace("{name}", siteName);
		return result;
	}

	// ---- Loot points ----

	RL_MajorCrimeLootPoint FindLootPoint(string contextName)
	{
		if (!m_Settings)
			return null;
		return m_Settings.FindLootPoint(contextName);
	}

	bool IsLootPointEnabled(RL_MajorCrimeLootPoint point)
	{
		return !point || point.m_bEnabled;
	}

	string GetGrabText(RL_MajorCrimeLootPoint point)
	{
		if (point && !point.m_sGrabText.IsEmpty())
			return point.m_sGrabText;
		if (m_Settings && !m_Settings.m_sGrabText.IsEmpty())
			return m_Settings.m_sGrabText;
		return "Grab Cash";
	}

	string GetEmptiedText()
	{
		if (m_Settings && !m_Settings.m_sEmptiedText.IsEmpty())
			return m_Settings.m_sEmptiedText;
		return "Already Emptied";
	}

	string GetPoliceFullText()
	{
		if (m_Settings && !m_Settings.m_sPoliceFullText.IsEmpty())
			return m_Settings.m_sPoliceFullText;
		return "Bag is still in the safe";
	}

	string GetPoliceEmptiedText()
	{
		if (m_Settings && !m_Settings.m_sPoliceEmptiedText.IsEmpty())
			return m_Settings.m_sPoliceEmptiedText;
		return "Bag was stolen";
	}

	ResourceName GetBagPrefab()
	{
		if (m_Settings && !m_Settings.m_sBagPrefab.IsEmpty())
			return m_Settings.m_sBagPrefab;
		return RL_BankGrabCashAction.DUFFLE_BAG_PREFAB;
	}

	//! Bags the vault holds per heist; 0 = a bag at every loot point
	int GetBagCount()
	{
		if (m_Settings)
			return Math.Max(0, m_Settings.m_iBagCount);
		return 0;
	}

	//! True once the vault's Bag Count has been grabbed (each grab takes one). Works on clients too: the looted
	//! loot points replicate
	bool IsVaultEmptied()
	{
		int bagCount = GetBagCount();
		return bagCount > 0 && m_aRobbedLootPoints.Count() >= bagCount;
	}

	bool IsLootPointRobbed(string contextName)
	{
		return m_aRobbedLootPoints.Contains(contextName);
	}

	int GetRobbedLootPointCount()
	{
		return m_aRobbedLootPoints.Count();
	}

	//! Server: loots one loot point for the robber: one bag (two with Heist Planner), each put on the robber's back or,
	//! when that fails, left at their feet. The caller has checked that the vault is open and the robber is in reach.
	//! Returns the bags spawned, 0 when nothing happened.
	int GrabLoot(notnull SCR_ChimeraCharacter character, string contextName)
	{
		if (!Replication.IsServer() || contextName.IsEmpty())
			return 0;

		if (IsLootPointRobbed(contextName))
		{
			Print("[RL_MajorCrimeComponent] Loot point " + contextName + " already looted");
			return 0;
		}

		if (IsVaultEmptied())
		{
			Print("[RL_MajorCrimeComponent] Vault emptied (" + GetBagCount() + " bags taken), loot point " + contextName + " gives nothing");
			return 0;
		}

		RL_MajorCrimeLootPoint point = FindLootPoint(contextName);
		if (!IsLootPointEnabled(point))
			return 0;

		ResourceName bagPrefab = GetBagPrefab();
		Resource bagResource = Resource.Load(bagPrefab);
		if (!bagResource || !bagResource.IsValid())
		{
			Print("[RL_MajorCrimeComponent] Bag prefab does not load: " + bagPrefab, LogLevel.WARNING);
			return 0;
		}

		RobLootPoint(contextName);

		int bagCount = 1;
		bool bonusBag = false;
		if ((!m_Settings || m_Settings.m_bHeistPlannerBonus) && RL_PerksUtils.RollPerkChance(character, "HEIST_PLANNER", {0.25}))
		{
			bonusBag = true;
			bagCount++;
		}

		vector characterOrigin = character.GetOrigin();
		string scid = character.GetCharacterId();
		int cid = scid.ToInt();
		int timeStamp = System.GetUnixTime();
		int gangId = character.GetGangId();

		int spawned = 0;
		for (int i = 0; i < bagCount; i++)
		{
			// At the robber's feet, as before; EquipBag then moves it onto their back when the slot is free
			EntitySpawnParams spawnParams = new EntitySpawnParams();
			spawnParams.Transform[3] = characterOrigin;

			// Spawn through RL_Utils: RL_BankMoneyComponent deletes bags that appear any other way
			IEntity bag = RL_Utils.SpawnEntityPrefab(bagResource, spawnParams);
			if (!bag)
				continue;

			// Spawn source and log type below stay as they were: the admin panel's money bag checks read them
			EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(bag);
			if (persistence)
				persistence.SetSpawnSource("major_grabcash", cid);

			RL_BankMoneyComponent moneyComp = RL_Comp<RL_BankMoneyComponent>.Find(bag);
			if (moneyComp)
				moneyComp.SetProps(timeStamp, cid, characterOrigin, contextName, gangId);

			EquipBag(character, bag);
			spawned++;
		}

		if (bonusBag && spawned > 1)
			character.Notify("Heist Planner - extra money bag spawned", "PERK", 5, RL_NotificationType.SUCCESS);

		string siteName = string.Empty;
		string crimeName = string.Empty;
		if (m_VaultDoor)
		{
			siteName = m_VaultDoor.GetBankName();
			crimeName = m_VaultDoor.GetCrimeName();
		}

		// Same keys as before plus bagCount/bagPrefab/site/crime; MoneyBags.php matches sold bags to this log
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("bonusBag", bonusBag);
		jsonData.WriteValue("timeStamp", timeStamp);
		jsonData.WriteValue("type", "BankGrabCashAction");
		jsonData.WriteValue("uid", character.GetIdentityId());
		jsonData.WriteValue("location", characterOrigin.ToString());
		jsonData.WriteValue("gangId", gangId);
		jsonData.WriteValue("drawerContext", contextName);
		jsonData.WriteValue("bagCount", spawned);
		jsonData.WriteValue("bagPrefab", bagPrefab);
		jsonData.WriteValue("site", siteName);
		jsonData.WriteValue("crime", crimeName);
		if (characterHelper)
			characterHelper.PlayerLog(scid, "MajorAction", jsonData.SaveToString());

		int robberyXp = DEFAULT_ROBBERY_XP;
		int characterXp = DEFAULT_CHARACTER_XP;
		if (m_Settings)
		{
			robberyXp = m_Settings.m_iRobberyXp;
			characterXp = m_Settings.m_iCharacterXp;
		}
		if (robberyXp > 0 || characterXp > 0)
			character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.ROBBERY, robberyXp, characterXp);

		Print("[RL_MajorCrimeComponent] Loot point " + contextName + " looted cid=" + scid + " bags=" + spawned + " site=" + siteName);
		return spawned;
	}

	//! Puts the bag on the robber's back when the backpack slot is free; otherwise it stays at their feet
	protected void EquipBag(SCR_ChimeraCharacter character, IEntity bag)
	{
		EquipedLoadoutStorageComponent loadoutStorage = RL_Comp<EquipedLoadoutStorageComponent>.Find(character);
		if (!loadoutStorage)
			return;

		InventoryStorageSlot backpackSlot = loadoutStorage.GetSlotFromArea(LoadoutBackpackArea);
		if (!backpackSlot || backpackSlot.GetAttachedEntity())
			return;

		SCR_InventoryStorageManagerComponent inventoryManager = RL_Comp<SCR_InventoryStorageManagerComponent>.Find(character);
		if (inventoryManager)
			inventoryManager.TryInsertItem(bag, EStoragePurpose.PURPOSE_LOADOUT_PROXY);
	}

	protected void RobLootPoint(string contextName)
	{
		if (m_aRobbedLootPoints.Contains(contextName))
			return;

		m_aRobbedLootPoints.Insert(contextName);
		Rpc(RpcDo_SetLootPointRobbed, contextName);
	}

	//! Server: refills every loot point (police reset of the vault door)
	void ResetLoot()
	{
		if (!Replication.IsServer())
			return;

		m_aRobbedLootPoints.Clear();
		Rpc(RpcDo_ResetLoot);
		Print("[RL_MajorCrimeComponent] All loot points reset, site=" + GetSiteName());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetLootPointRobbed(string contextName)
	{
		if (!m_aRobbedLootPoints.Contains(contextName) && m_aRobbedLootPoints.Count() < MAX_SYNCED_LOOT_POINTS)
			m_aRobbedLootPoints.Insert(contextName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ResetLoot()
	{
		m_aRobbedLootPoints.Clear();
	}

	//! Late joiners get the looted points with the building
	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		int count = Math.Min(m_aRobbedLootPoints.Count(), MAX_SYNCED_LOOT_POINTS);
		writer.WriteInt(count);
		for (int i = 0; i < count; i++)
		{
			writer.WriteString(m_aRobbedLootPoints[i]);
		}
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		int count;
		if (!reader.ReadInt(count))
			return false;

		m_aRobbedLootPoints.Clear();
		for (int i = 0; i < count; i++)
		{
			string contextName;
			if (!reader.ReadString(contextName))
				return false;
			if (i < MAX_SYNCED_LOOT_POINTS)
				m_aRobbedLootPoints.Insert(contextName);
		}
		return result;
	}

	// ---- Vault door ----

	void RegisterVaultDoor(SCR_BankDoorComponent doorComponent)
	{
		m_VaultDoor = doorComponent;
	}

	SCR_BankDoorComponent GetVaultDoor()
	{
		return m_VaultDoor;
	}

#ifdef WORKBENCH
	override int _WB_GetAfterWorldUpdateSpecs(IEntity owner, IEntitySource src)
	{
		return EEntityFrameUpdateSpecs.CALL_WHEN_ENTITY_SELECTED;
	}

	//! With the building selected in the World Editor: green = loot point, red = loot point switched off
	override void _WB_AfterWorldUpdate(IEntity owner, float timeSlice)
	{
		super._WB_AfterWorldUpdate(owner, timeSlice);

		RL_MajorCrimeComponentClass settings = RL_MajorCrimeComponentClass.Cast(GetComponentData(owner));
		ActionsManagerComponent actionsManager = RL_Comp<ActionsManagerComponent>.Find(owner);
		if (!settings || !actionsManager)
			return;

		array<UserActionContext> contexts = {};
		actionsManager.GetContextList(contexts);
		array<BaseUserAction> actions = {};
		foreach (UserActionContext context : contexts)
		{
			actions.Clear();
			context.GetActionsList(actions);
			bool isLootPoint = false;
			foreach (BaseUserAction action : actions)
			{
				if (RL_BankGrabCashAction.Cast(action))
				{
					isLootPoint = true;
					break;
				}
			}

			if (!isLootPoint)
				continue;

			RL_MajorCrimeLootPoint point = settings.FindLootPoint(context.GetContextName());
			int color = Color.GREEN;
			if (point && !point.m_bEnabled)
				color = Color.RED;
			Shape.CreateSphere(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER | ShapeFlags.WIREFRAME, context.GetOrigin(), 0.15);
		}
	}
#endif
}
