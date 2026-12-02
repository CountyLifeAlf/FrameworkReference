//! Narcos: opening body panels (hood, trunk) on any vehicle, kept on the vehicle manager every Narcos vehicle already
//! carries. The vanilla open-door action is local-only, so a hood or trunk set up as a compartment door moved for the
//! player who opened it and nobody else (Evo X, 2026-11-11). Here the server owns which panels are open (one RplProp
//! bit per panel); every machine writes that into its own local animation signal (HoodOpen / TrunkOpen, 0 closed,
//! 1 open) and the vehicle's procedural animation (PAP + SIGA) eases the panel between the two. Same pattern as the
//! Cascadia camera mast and the BearCat roof hatch: an MP signal set on the server never moved the clients.
//! A vehicle without those signals in its PAP ignores them. Locking the vehicle closes every panel.
//! Not persisted: a spawned vehicle starts with its panels closed.
enum RL_EVehiclePanel
{
	HOOD,
	TRUNK
}

modded class RL_VehicleManagerComponent
{
	protected static const int RL_PANEL_COUNT = 2;			// entries in RL_EVehiclePanel
	protected static const int RL_PANEL_TOGGLE_MS = 600;	// stops a held or spammed key from flapping a panel

	//! Lets a vehicle reuse a trunk animation it already has: the HaulHogan's roll-up door is the shared SampleCar trunk
	//! PAP, whose SIGA input is "Trunk". Empty = the default TrunkOpen.
	[Attribute("", UIWidgets.EditBox, "Animation signal the trunk panel drives (empty = TrunkOpen). Set it to the signal the vehicle's trunk PAP/SIGA reads, e.g. Trunk for the SampleCar trunk PAP", category: "Panels")]
	protected string m_sRL_TrunkSignal;

	//! The LoadLordV2 dump and garbage bodies are slotted parts with their own tailgate animation, so the panel signals
	//! also have to reach them. Opt-in: other vehicles' slotted parts (lights, bars) never get panel signals.
	[Attribute("0", UIWidgets.CheckBox, "Also drive the panel signals on slotted parts that have their own SignalsManagerComponent and proc anim (dump bed, garbage body)", category: "Panels")]
	protected bool m_bRL_PanelSignalsToSlots;

	protected ref array<SignalsManagerComponent> m_aRL_SlotPanelSignals;	// slotted parts' signal managers, found on first use

	//! Bit per RL_EVehiclePanel: set = open. The server writes it; every machine applies it locally.
	[RplProp(onRplName: "RL_OnPanelsReplicated")]
	protected int m_iRL_OpenPanels;

	protected int m_iRL_PanelToggleTick;			// server: last accepted change (rate guard)
	protected SignalsManagerComponent m_RL_PanelSignals;
	protected ref array<int> m_aRL_PanelSignalIds;	// local signal index per panel, -1 until first needed

	//------------------------------------------------------------------------------------------------
	//! The animation signal a panel drives; the vehicle's PAP/SIGA reads it. A switch, not a const array: the Game
	//! module is at its limit for initialised constants.
	string RL_GetPanelSignal(RL_EVehiclePanel panel)
	{
		switch (panel)
		{
			case RL_EVehiclePanel.HOOD:
				return "HoodOpen";
			case RL_EVehiclePanel.TRUNK:
			{
				if (!m_sRL_TrunkSignal.IsEmpty())
					return m_sRL_TrunkSignal;

				return "TrunkOpen";
			}
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	bool RL_IsPanelOpen(RL_EVehiclePanel panel)
	{
		return (m_iRL_OpenPanels & (1 << panel)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open or close one panel. Refused while the vehicle is locked (the actions hide it then too).
	//! skipToggleGuard: the inventory opens and closes the trunk itself, and a quick open-then-close must still shut it.
	void RL_SetPanelOpen_S(RL_EVehiclePanel panel, bool open, bool skipToggleGuard = false)
	{
		if (!Replication.IsServer() || panel < 0 || panel >= RL_PANEL_COUNT)
			return;

		if (open == RL_IsPanelOpen(panel))
			return;

		int now = System.GetTickCount();
		if (!skipToggleGuard && now - m_iRL_PanelToggleTick < RL_PANEL_TOGGLE_MS)
			return;

		if (open && IsLocked())
			return;

		m_iRL_PanelToggleTick = now;
		if (open)
			m_iRL_OpenPanels |= (1 << panel);
		else
			m_iRL_OpenPanels &= ~(1 << panel);

		Replication.BumpMe();
		RL_ApplyPanels();
	}

	//------------------------------------------------------------------------------------------------
	//! Locking shuts every panel (in the same replication update as the lock).
	override void SetLockedState(bool state)
	{
		if (state && m_iRL_OpenPanels != 0 && Replication.IsServer())
		{
			m_iRL_OpenPanels = 0;
			RL_ApplyPanels();
		}

		super.SetLockedState(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_OnPanelsReplicated()
	{
		RL_ApplyPanels();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		m_RL_PanelSignals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		if (!m_RL_PanelSignals)
			return;

		RL_ApplyPanels();

		// a vehicle streamed in with a panel already open
		if (!Replication.IsServer())
			GetGame().GetCallqueue().CallLater(RL_ApplyPanels, 1000);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(RL_ApplyPanels);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine: write the open bits into this machine's local animation signals. A signal is only created once
	//! its panel has opened, so vehicles whose panels never open get no extra signals (closed is the default 0).
	protected void RL_ApplyPanels()
	{
		IEntity owner = GetOwner();
		if (!m_RL_PanelSignals || !owner || owner.IsDeleted())
			return;

		if (!m_aRL_PanelSignalIds)
		{
			if (m_iRL_OpenPanels == 0)
				return;

			m_aRL_PanelSignalIds = {};
			for (int i = 0; i < RL_PANEL_COUNT; i++)
			{
				m_aRL_PanelSignalIds.Insert(-1);
			}
		}

		for (int panel = 0; panel < RL_PANEL_COUNT; panel++)
		{
			bool open = RL_IsPanelOpen(panel);
			int id = m_aRL_PanelSignalIds[panel];
			if (id < 0)
			{
				if (!open)
					continue;

				id = m_RL_PanelSignals.AddOrFindSignal(RL_GetPanelSignal(panel), 0);
				m_aRL_PanelSignalIds[panel] = id;
				if (id < 0)
					continue;
			}

			float value;
			if (open)
				value = 1;

			m_RL_PanelSignals.SetSignalValue(id, value);
		}

		if (m_bRL_PanelSignalsToSlots)
			RL_ApplyPanelsToSlots(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine: the same panel signals on the slotted parts that animate themselves (m_bRL_PanelSignalsToSlots).
	//! Runs only when a panel changes, so the signal lookups stay out of frame code.
	protected void RL_ApplyPanelsToSlots(IEntity owner)
	{
		// slots can spawn after this component initialises, so look again until one is found
		if (!m_aRL_SlotPanelSignals || m_aRL_SlotPanelSignals.IsEmpty())
		{
			m_aRL_SlotPanelSignals = {};
			IEntity child = owner.GetChildren();
			while (child)
			{
				SignalsManagerComponent childSignals = SignalsManagerComponent.Cast(child.FindComponent(SignalsManagerComponent));
				if (childSignals)
					m_aRL_SlotPanelSignals.Insert(childSignals);

				child = child.GetSibling();
			}
		}

		foreach (SignalsManagerComponent signals : m_aRL_SlotPanelSignals)
		{
			if (!signals)
				continue;

			for (int panel = 0; panel < RL_PANEL_COUNT; panel++)
			{
				bool open = RL_IsPanelOpen(panel);
				string signalName = RL_GetPanelSignal(panel);
				int id = signals.FindSignal(signalName);
				if (id < 0)
				{
					if (!open)
						continue;

					id = signals.AddOrFindSignal(signalName, 0);
					if (id < 0)
						continue;
				}

				float value;
				if (open)
					value = 1;

				signals.SetSignalValue(id, value);
			}
		}
	}
}
