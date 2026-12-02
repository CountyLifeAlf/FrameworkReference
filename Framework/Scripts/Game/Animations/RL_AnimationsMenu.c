[BaseContainerProps()]
class RL_AnimationsMenu {
	[Attribute()]
	protected ref SCR_RadialMenuController m_RadialController;

	protected ref SCR_RadialMenu m_RadialMenu;
	protected ref RL_AnimCategoryConfigList m_AnimationConfigList;
	protected RL_AnimationsRadialDisplay m_Display;

	protected static const string m_sAnimationConfig = "{AC3229316D4F430E}Scripts/Game/Animations/RL_AnimationsConfig.conf";
	static const string m_sCigarPrefab = "{6FF7D8061BDB3A8E}Prefabs/Items/Smokable/Cigar.et";
	static const string m_sCubanCigarPrefab = "{D1487E441F67F03F}Prefabs/Items/Smokable/CubanCigar.et";
	static const string m_sCigarettePrefab = "{5ED939A7A1968648}Prefabs/Items/Smokable/Cigarette.et";
	static const string m_sJointPrefab = "{921549E4B6007083}Prefabs/Items/Smokable/Joint.et";
	static const string m_sBluntPrefab = "{48587CCA33D24BCA}Prefabs/Items/Smokable/Blunt.et";

	protected void OnInputOpenMenu(SCR_RadialMenuController controller, bool hasControl) {
		Print("[RL_AnimationsMenu] OnInputOpenMenu");
		if (RL_Utils.IsDedicatedServer()) return;

		if (!m_RadialMenu) m_RadialMenu = SCR_RadialMenu.GlobalRadialMenu();
		if (!m_RadialMenu) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsInVehicle() || character.IsRestrained() || !RL_Utils.CanPerformAction(character)) {
			if (m_RadialMenu) m_RadialMenu.Close();
			if (m_RadialController) m_RadialController.SetEnableControl(false);
			return;
		}

		SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if ((!characterController || characterController.IsLoitering() || character.IsRestrained()) && m_RadialMenu) {
			m_RadialMenu.Close();
			m_RadialController.SetEnableControl(false);
			return;
		}

		if (!controller.HasControl()) {
			if (!m_RadialController) return;
			m_RadialController.Control(GetGame().GetPlayerController(), m_RadialMenu);

			SCR_HUDManagerComponent hud = GetGame().GetHUDManager();
			if (!hud) return;
			m_Display = RL_AnimationsRadialDisplay.Cast(hud.FindInfoDisplay(RL_AnimationsRadialDisplay));
			LoadAnimationsFromConfig(character);
			m_RadialMenu.SetMenuDisplay(m_Display);
		} else if (m_RadialMenu.IsOpened()) {
			m_RadialMenu.Close();
			m_RadialController.SetEnableControl(false);
			return;
		}

		// Check if we can open the menu
		if (m_RadialMenu.GetEntryCount() == 0) {
			m_RadialController.SetEnableControl(false);
		} else {
			Print("AnimationsMenu Enable Control");
			m_RadialController.SetEnableControl(true);
		}
	}

	protected void OnControllerTakeControl(SCR_RadialMenuController controller) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_RadialMenu) m_RadialMenu = SCR_RadialMenu.GlobalRadialMenu();
		if (!m_RadialMenu) return;
		m_RadialMenu.GetOnPerform().Insert(OnEntryPerformed);
		m_RadialMenu.GetOnSelect().Insert(OnEntrySelected);
		m_RadialMenu.GetOnOpen().Insert(OnOpenMenu);
		m_RadialMenu.GetOnClose().Insert(OnCloseMenu);
	}

	protected void OnControllerChanged(SCR_RadialMenuController controller, bool hasControl) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_RadialMenu) m_RadialMenu = SCR_RadialMenu.GlobalRadialMenu();
		if (!m_RadialMenu) return;
		m_RadialMenu.GetOnPerform().Remove(OnEntryPerformed);
		m_RadialMenu.GetOnSelect().Remove(OnEntrySelected);
		m_RadialMenu.GetOnOpen().Remove(OnOpenMenu);
		m_RadialMenu.GetOnClose().Remove(OnCloseMenu);
	}

	protected void OnEntrySelected(SCR_SelectionMenu menu, SCR_SelectionMenuEntry entry, int entryID) { }
	protected void OnOpenMenu(SCR_SelectionMenu menu) { }
	protected void OnCloseMenu(SCR_SelectionMenu menu) { }

	protected void OnEntryPerformed(SCR_SelectionMenu menu, SCR_SelectionMenuEntry entry) {
		if (!entry) return;
		PrintFormat("[RL_AnimationsMenu] OnEntryPerformed %1", entry.GetName(), entry.GetId());
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsInVehicle() || character.IsRestrained()) return;
		SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!RL_Utils.CanPerformAction(character)) return;

		int animationId = entry.GetId().ToInt();
		if (animationId == -1) {
			if (character.IsSpamming()) return;
			character.RpcDo_CancelGestures(true, false);
			if (characterController.IsLoitering()) characterController.StopLoitering(false);
			return;
		}

		if (entry.GetName() == "Surrender") {
			character.OnSurrender();
			return;
		}

		if (character.IsSurendering()) return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (compartmentAccess && (compartmentAccess.IsGettingIn() || compartmentAccess.IsGettingOut())) return;

		if (entry.GetName() == "PushUps") {
			if (character.IsSpamming()) return;
			GetGame().GetCallqueue().Remove(DelayedStopLoitering);

			vector vAnimationTransform[4];
			character.GetTransform(vAnimationTransform);
			if (characterController) characterController.StartLoitering(null, ELoiteringType.PUSHUPS, true, true, true, vAnimationTransform);

			int fitnessLevel = RL_SkillsUtils.GetPlayerSkillLevel(character, RL_SkillsCategory.FITNESS);
			if (fitnessLevel < 1) fitnessLevel = 1;
			GetGame().GetCallqueue().CallLater(DelayedStopLoitering, (fitnessLevel * 1200) + 4666, false);
			return;
		}

		if (entry.GetName() == "Sit") {
			if (character.IsSpamming()) return;
			// Furniture in reach takes priority; otherwise sit on the ground as before.
			if (character.TrySitOnFurniture()) return;
			GetGame().GetCallqueue().Remove(DelayedStopLoitering);

			vector vAnimationTransform[4];
			character.GetTransform(vAnimationTransform);
			if (characterController) characterController.StartLoitering(null, ELoiteringType.SIT, true, true, true, vAnimationTransform);
			return;
		}

		if (entry.GetName().Contains("Smoke") && (animationId <= -100 && animationId >= -104)) {
			if (character.IsSpamming()) return;
			int cubanCigarCount = RL_InventoryUtils.GetAmount(character, m_sCubanCigarPrefab, true);
			int cigarCount = RL_InventoryUtils.GetAmount(character, m_sCigarPrefab, true);
			int cigaretteCount = RL_InventoryUtils.GetAmount(character, m_sCigarettePrefab, true);
			int jointCount = RL_InventoryUtils.GetAmount(character, m_sJointPrefab, true);
			int bluntCount = RL_InventoryUtils.GetAmount(character, m_sBluntPrefab, true);

			SCR_EAnimationItemID smokeType = SCR_EAnimationItemID.NONE;
			switch (animationId) {
				case -100:
					smokeType = SCR_EAnimationItemID.CIGAR;
					if (cigarCount < 1) return;
					break;
				case -101:
					smokeType = SCR_EAnimationItemID.CUBANCIGAR;
					if (cubanCigarCount < 1) return;
					break;
				case -102:
					smokeType = SCR_EAnimationItemID.CIGARETTE;
					if (cigaretteCount < 1) return;
					break;
				case -103:
					smokeType = SCR_EAnimationItemID.JOINT;
					if (jointCount < 1) return;
					break;
				case -104:
					smokeType = SCR_EAnimationItemID.BLUNT;
					if (bluntCount < 1) return;
					break;
				default:
					return;
			}
			GetGame().GetCallqueue().Remove(DelayedStopLoitering);

			vector vAnimationTransform[4];
			character.GetTransform(vAnimationTransform);
			SCR_LoiterCustomAnimData loiterData = SCR_LoiterCustomAnimData.CreateInstance(-1, ELoiteringType.SMOKING, SCR_CustomAnimData_Properties.BINDING_COMMAND_NAME, SCR_CustomAnimData_Properties.BINDING_NAME_NPC, ResourceName.Empty, ResourceName.Empty, -1, -1, string.Empty, smokeType);
			if (characterController) characterController.StartLoitering(null, ELoiteringType.SMOKING, true, true, true, vAnimationTransform, false, loiterData);
			GetGame().GetCallqueue().CallLater(DelayedStopLoitering, 66000, false);
			return;
		}

		if (character.IsSpamming()) return;
		character.PreformGesture(entry.GetId().ToInt(), 3500);
	}

	protected void AddCatagoryEntry(string entryName, string entryID, SCR_SelectionMenuCategoryEntry category) {
		if (!category) return;
		RL_SelectionMenuEntryAnimation animEntry = new RL_SelectionMenuEntryAnimation();
		animEntry.SetName(entryName);
		animEntry.SetId(entryID);
		animEntry.Enable(true);
		category.AddEntry(animEntry);
	}

	protected void DelayedStopLoitering() {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		SCR_CharacterControllerComponent characterController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!characterController || !characterController.IsLoitering()) return;
		characterController.StopLoitering(false);
	}

	protected void LoadAnimationsFromConfig(SCR_ChimeraCharacter character) {
		m_AnimationConfigList = SCR_ConfigHelperT<RL_AnimCategoryConfigList>.GetConfigObject(m_sAnimationConfig);
		if (!m_AnimationConfigList) {
			Print("RL_AnimationsMenu: Failed to load animation config!", LogLevel.ERROR);
			return;
		}

		array<ref RL_AnimCategoryConfig> categories = m_AnimationConfigList.GetCategories();
		if (!categories) return;
		if (!m_RadialMenu) m_RadialMenu = SCR_RadialMenu.GlobalRadialMenu();
		if (!m_RadialMenu) return;
		m_RadialMenu.ClearEntries();
		array<ref SCR_SelectionMenuEntry> radialMenuEntries = {};

		foreach (RL_AnimCategoryConfig categoryConfig : categories) {
			if (!categoryConfig) continue;

			array<ref RL_AnimConfig> animConfigs = categoryConfig.GetConfigs();
			if (animConfigs) {
				foreach (RL_AnimConfig animConfig : animConfigs) {
					if (!animConfig) continue;
					if (animConfig.GetName() == "Smoke") {
						int cubanCigarCount = RL_InventoryUtils.GetAmount(character, m_sCubanCigarPrefab, true);
						int cigarCount = RL_InventoryUtils.GetAmount(character, m_sCigarPrefab, true);
						int cigaretteCount = RL_InventoryUtils.GetAmount(character, m_sCigarettePrefab, true);
						int jointCount = RL_InventoryUtils.GetAmount(character, m_sJointPrefab, true);
						int bluntCount = RL_InventoryUtils.GetAmount(character, m_sBluntPrefab, true);
						if (cubanCigarCount < 1 && cigarCount < 1 && cigaretteCount < 1 && jointCount < 1 && bluntCount < 1) return;

						RL_SelectionMenuCategoryEntryAnimation category = new RL_SelectionMenuCategoryEntryAnimation();
						category.SetName(animConfig.GetName());
						category.SetDescription(animConfig.GetName());
						category.SetId(animConfig.GetNumber().ToString());
						category.Enable(true);
						category.SetIcon("{5E8F77F38C2B9B9F}UI/Imagesets/MilitarySymbol/ICO.imageset", "2-2"); // empty icon

						if (cigarCount > 0) AddCatagoryEntry("Smoke Cigar", "-100", category);
						if (cubanCigarCount > 0) AddCatagoryEntry("Smoke Cuban Cigar", "-101", category);
						if (cigaretteCount > 0) AddCatagoryEntry("Smoke Cigarette", "-102", category);
						if (jointCount > 0) AddCatagoryEntry("Smoke Joint", "-103", category);
						if (bluntCount > 0) AddCatagoryEntry("Smoke Blunt", "-104", category);

						m_RadialMenu.AddCategoryEntry(category);
						continue;
					}

					// Create animation entry
					RL_SelectionMenuEntryAnimation animEntry = new RL_SelectionMenuEntryAnimation();
					animEntry.SetName(animConfig.GetName());
					animEntry.SetId(animConfig.GetNumber().ToString());
					animEntry.Enable(true);
					animEntry.SetIcon("{5E8F77F38C2B9B9F}UI/Imagesets/MilitarySymbol/ICO.imageset", "2-2"); // empty icon
					m_RadialMenu.AddEntry(animEntry);
				}
			}
		}
	}

	void Init() {
		if (RL_Utils.IsDedicatedServer()) return;
		Print("[RL_AnimationsMenu] Init");
		if (!m_RadialController) return;
		m_RadialController.GetOnInputOpen().Insert(OnInputOpenMenu);
		m_RadialController.GetOnTakeControl().Insert(OnControllerTakeControl);
		m_RadialController.GetOnControllerChanged().Insert(OnControllerChanged);
	}
}

modded enum SCR_EAnimationItemID {
	CUBANCIGAR,
	CIGARETTE,
	JOINT,
	BLUNT,
	CITATION_CLIPBOARD // RL_CitationLoiter, ticket/jail menu
}
