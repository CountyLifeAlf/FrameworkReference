modded class SCR_InventoryMenuUI
{
	// Header strip (name, cash, bank, weight) added in the InventoryMain.layout override
	protected static const float RL_HEADER_REFRESH_INTERVAL = 0.5;
	protected TextWidget m_wRL_HeaderName;
	protected TextWidget m_wRL_HeaderCash;
	protected TextWidget m_wRL_HeaderBank;
	protected TextWidget m_wRL_HeaderWeight;
	protected float m_fRL_HeaderRefreshTimer;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		Widget root = GetRootWidget();
		if (!root)
			return;

		m_wRL_HeaderName = TextWidget.Cast(root.FindAnyWidget("NLR_HeaderName"));
		m_wRL_HeaderCash = TextWidget.Cast(root.FindAnyWidget("NLR_HeaderCash"));
		m_wRL_HeaderBank = TextWidget.Cast(root.FindAnyWidget("NLR_HeaderBank"));
		m_wRL_HeaderWeight = TextWidget.Cast(root.FindAnyWidget("NLR_HeaderWeight"));
		m_fRL_HeaderRefreshTimer = 0;
		RL_UpdateHeaderStats();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		m_fRL_HeaderRefreshTimer += tDelta;
		if (m_fRL_HeaderRefreshTimer < RL_HEADER_REFRESH_INTERVAL)
			return;

		m_fRL_HeaderRefreshTimer = 0;
		RL_UpdateHeaderStats();
	}

	protected void RL_UpdateHeaderStats()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;

		if (m_wRL_HeaderName)
			m_wRL_HeaderName.SetText(character.GetCharacterName());
		if (m_wRL_HeaderCash)
			m_wRL_HeaderCash.SetText(RL_Utils.FormatMoney(character.GetCash()));
		if (m_wRL_HeaderBank)
			m_wRL_HeaderBank.SetText(RL_Utils.FormatMoney(character.GetBank()));

		if (m_wRL_HeaderWeight)
		{
			SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
			if (storageManager)
			{
				float totalWeight = storageManager.GetTotalWeightOfAllStorages();
				m_wRL_HeaderWeight.SetText(totalWeight.ToString(1, 1) + " kg");
			}
		}
	}

	// Equipment ring and weapon bar (InventoryMain.layout override): the equipment grid is built in
	// NLR_EquipmentRing around the character and the equipped weapons in NLR_WeaponBarSlots beneath it.
	// Quick slots stay in the vanilla column under the storages. Each falls back to the vanilla parent
	// when its NLR widget is missing.
	protected const string RL_EQUIPMENT_RING = "NLR_EquipmentRing";
	protected const string RL_WEAPON_BAR_SLOTS = "NLR_WeaponBarSlots";
	// Slot alignment values (0 left/top, 1 centre, 2 right/bottom, 3 stretch)
	protected const int RL_ALIGN_LEFT = 0;
	protected const int RL_ALIGN_CENTER = 1;
	protected const int RL_ALIGN_STRETCH = 3;
	// The ring spans the character; InventoryCharacterGrid.layout (override) sets its root and grid to
	// "Ignore Cursor" so the character render still gets the cursor (rotate, drop to equip, hit zones)
	// between the two slot columns. Slot buttons still take the cursor.

	override void ShowStoragesList()
	{
		Widget ring = m_widget.FindAnyWidget(RL_EQUIPMENT_RING);
		if (!ring)
		{
			super.ShowStoragesList();
			return;
		}

		if (m_wStorageList)
		{
			m_wStorageList.RemoveHandler(m_wStorageList.FindHandler(SCR_InventoryStoragesListUI));
			m_wStorageList.RemoveFromHierarchy();
		}

		m_wStorageList = GetGame().GetWorkspace().CreateWidgets(STORAGES_LIST_LAYOUT, ring);
		if (!m_wStorageList)
			return;

		OverlaySlot.SetHorizontalAlign(m_wStorageList, RL_ALIGN_STRETCH);
		OverlaySlot.SetVerticalAlign(m_wStorageList, RL_ALIGN_CENTER);

		m_wStorageList.AddHandler(new SCR_InventoryStoragesListUI(m_StorageManager, null, this));
		m_pStorageListUI = SCR_InventoryStoragesListUI.Cast(m_wStorageList.FindHandler(SCR_InventoryStoragesListUI));

		// Perceived-faction badge sits top-centre of the grid; keep it off the character
		Widget perceivedFaction = m_wStorageList.FindAnyWidget("LocalPerceivedFaction");
		if (perceivedFaction)
			OverlaySlot.SetHorizontalAlign(perceivedFaction, RL_ALIGN_LEFT);

		// Collapse the now-empty vanilla equipment column next to the storages
		Widget vanillaSlot = m_widget.FindAnyWidget("StoragesListSlot");
		if (vanillaSlot && vanillaSlot.GetParent())
			vanillaSlot.GetParent().SetVisible(false);
	}

	override protected void ShowEquipedWeaponStorage()
	{
		Widget parent = m_widget.FindAnyWidget(RL_WEAPON_BAR_SLOTS);
		if (!parent)
		{
			super.ShowEquipedWeaponStorage();
			return;
		}

		if (m_wWeaponSlots)
		{
			m_wWeaponSlots.RemoveHandler(m_wWeaponSlots.FindHandler(SCR_InventoryWeaponSlotsUI));
			m_wWeaponSlots.RemoveFromHierarchy();
		}

		m_wWeaponSlots = GetGame().GetWorkspace().CreateWidgets(WEAPON_STORAGE_LAYOUT, parent);
		if (!m_wWeaponSlots)
			return;

		OverlaySlot.SetVerticalAlign(m_wWeaponSlots, RL_ALIGN_STRETCH);
		OverlaySlot.SetHorizontalAlign(m_wWeaponSlots, RL_ALIGN_STRETCH);

		m_wWeaponSlots.AddHandler(new SCR_InventoryWeaponSlotsUI(m_StorageManager.GetWeaponStorage(), null, this));
		m_pStorageBaseUI = SCR_InventoryWeaponSlotsUI.Cast(m_wWeaponSlots.FindHandler(SCR_InventoryWeaponSlotsUI));
		m_pWeaponStorage = SCR_InventoryWeaponSlotsUI.Cast(m_pStorageBaseUI);
		if (m_pWeaponStorage)
			m_pWeaponStorageComp = EquipedWeaponStorageComponent.Cast(m_pWeaponStorage.GetStorage());
	}

	// Vanilla points gamepad links at StoragesListSlot; repoint them at the ring
	override protected void SetAttachmentSpinBoxActive(bool enable)
	{
		super.SetAttachmentSpinBoxActive(enable);

		if (!m_AttachmentSpinBox)
			return;

		Widget ring = m_widget.FindAnyWidget(RL_EQUIPMENT_RING);
		if (!ring)
			return;

		Widget spinBoxRoot = m_AttachmentSpinBox.GetRootWidget();
		if (spinBoxRoot && spinBoxRoot.IsVisible())
		{
			ring.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.EXPLICIT, "AttachmentSpinBox");
			spinBoxRoot.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.EXPLICIT, RL_EQUIPMENT_RING);
			return;
		}

		ring.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.EXPLICIT, "StorageLootSlot");
		Widget leftArea = m_widget.FindAnyWidget("LeftArea");
		if (leftArea)
			leftArea.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.EXPLICIT, RL_EQUIPMENT_RING);
	}

	override protected void OnQueueProcessed()
	{
		Print("SCR_InventoryMenuUI::OnQueueProcessed - overridden");
		super.OnQueueProcessed();
		// Invoke vicinity update now that queue is processed
		if(m_pVicinity)
			m_pVicinity.ForceVicinityUpdate();

	}
	bool GetProcessInitQueue() {
		return m_bProcessInitQueue;
	}
}

modded class SCR_CharacterVicinityComponent: CharacterVicinityComponent
{
	override protected void OnUpdate()
	{
		MenuManager menuManager = GetGame().GetMenuManager();
		if (!menuManager) return;
		ChimeraMenuPreset menu = ChimeraMenuPreset.Inventory20Menu;
		MenuBase inventoryMenu = menuManager.FindMenuByPreset(menu);
		if(inventoryMenu) {
			SCR_InventoryMenuUI inventoryUI = SCR_InventoryMenuUI.Cast(inventoryMenu);
			if(inventoryUI && inventoryUI.GetProcessInitQueue()) {
				Print("SCR_CharacterVicinityComponent::OnUpdate - return, queue still processing");
				// Return early if inventory is still processing init queue
				// OnQueueProcessed will call vicinity update later
				return;
			}
		}
		if (OnVicinityUpdateInvoker) OnVicinityUpdateInvoker.Invoke();
	}

	void ForceVicinityUpdate()
	{
		Print("SCR_CharacterVicinityComponent::OnInventoryInitQueueProcessed - invoked after queue processed");
		if (OnVicinityUpdateInvoker) OnVicinityUpdateInvoker.Invoke();
	}
};
