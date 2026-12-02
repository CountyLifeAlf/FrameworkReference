//! Equipment ring: when the equipment grid is built inside NLR_EquipmentRing (see RL_InventoryMenuUI),
//! the loadout areas are split into a left and a right column with a stretching gap between them,
//! so the slots sit either side of the character. Still one grid and one storage handler, as vanilla.
modded class SCR_InventoryStoragesListUI
{
	protected const string RL_EQUIPMENT_RING = "NLR_EquipmentRing";
	protected const int RL_RING_LEFT_COLUMN = 0;
	protected const int RL_RING_GAP_COLUMN = 1;
	protected const int RL_RING_RIGHT_COLUMN = 2;

	protected bool m_bRL_EquipmentRing;
	protected int m_iRL_RingRowsPerColumn;

	override void SetRowsAndColumns()
	{
		super.SetRowsAndColumns();

		m_bRL_EquipmentRing = RL_IsInEquipmentRing();
		if (!m_bRL_EquipmentRing || !m_wGrid)
			return;

		// First half of the configured loadout areas on the left, the rest on the right
		m_iRL_RingRowsPerColumn = (m_iMaxRows + 1) / 2;
		if (m_iRL_RingRowsPerColumn < 1)
			m_iRL_RingRowsPerColumn = 1;
		m_wGrid.SetColumnFillWeight(RL_RING_LEFT_COLUMN, 0);
		m_wGrid.SetColumnFillWeight(RL_RING_GAP_COLUMN, 1);
		m_wGrid.SetColumnFillWeight(RL_RING_RIGHT_COLUMN, 0);
	}

	//! Used by both SortSlots (occupied) and FillWithEmptySlots (empty), so both follow the same mapping
	override protected bool CorrectSlotPositioning(inout int column, inout int row)
	{
		if (!m_bRL_EquipmentRing)
			return super.CorrectSlotPositioning(column, row);

		if (row >= m_iRL_RingRowsPerColumn)
		{
			column = RL_RING_RIGHT_COLUMN;
			row -= m_iRL_RingRowsPerColumn;
		}
		else
		{
			column = RL_RING_LEFT_COLUMN;
		}

		return row < m_iRL_RingRowsPerColumn;
	}

	protected bool RL_IsInEquipmentRing()
	{
		Widget parent = m_widget;
		while (parent)
		{
			if (parent.GetName() == RL_EQUIPMENT_RING)
				return true;

			parent = parent.GetParent();
		}

		return false;
	}
}

//! Quick bar gradient: in the inventory menu, quick-slot cells use the brand gradient glass instead of
//! the neutral slot glass from InventoryItemSlot.layout. Other slots, and the in-game weapon-switching
//! bar (no inventory menu), keep the neutral look.
modded class SCR_InventoryStorageQuickSlotsUI
{
	protected const ResourceName RL_QUICK_SLOT_FILL = "{5C7FC15E798BB7C5}UI/Textures/Inventory/NLR_QuickSlotGradientFill.edds";
	protected const ResourceName RL_QUICK_SLOT_EDGE = "{50EB3D248A3F0371}UI/Textures/Inventory/NLR_QuickSlotGradientEdge.edds";
	protected const float RL_QUICK_SLOT_EDGE_OPACITY = 0.85;

	override protected void SortSlots()
	{
		super.SortSlots();
		RL_ApplyQuickSlotGradient();
	}

	protected void RL_ApplyQuickSlotGradient()
	{
		if (!GetInventoryMenuHandler())
			return;

		foreach (SCR_InventorySlotUI slot : m_aSlots)
		{
			if (!slot)
				continue;

			Widget slotWidget = slot.GetWidget();
			if (!slotWidget)
				continue;

			ImageWidget fill = ImageWidget.Cast(slotWidget.FindAnyWidget("NLR_SlotGlass"));
			if (fill)
				fill.LoadImageTexture(0, RL_QUICK_SLOT_FILL);

			ImageWidget edge = ImageWidget.Cast(slotWidget.FindAnyWidget("NLR_SlotEdge"));
			if (edge)
			{
				edge.LoadImageTexture(0, RL_QUICK_SLOT_EDGE);
				edge.SetOpacity(RL_QUICK_SLOT_EDGE_OPACITY);
			}
		}
	}
}
