//! Narcos: an opening roof hatch on a vehicle (the BearCat G3). The server owns open/closed (RplProp); every machine
//! writes it into its own local animation signal (0 closed, 1 open) and the hatch's procedural animation (PAP + SIGA)
//! eases the lid between the two. A local signal, not an MP signal: on the Cascadia camera mast an MP signal set on the
//! server never moved the clients, while the RplProp + local signal pair did (2026-11-08).
//! The hatch stays shut while any of the blocking slots holds an entity (a turret, the gunner seat, the roof ramps):
//! Blake 2026-11-08, the hatch opens on a pop-out variant and stays closed where a gunner seat sits.
//! Not persisted: a respawned vehicle starts with the hatch closed.
[ComponentEditorProps(category: "Narcos/Vehicle", description: "Opening roof hatch: replicated open/closed driving a procedural animation signal")]
class RL_VehicleHatchComponentClass : ScriptComponentClass
{
}

class RL_VehicleHatchComponent : ScriptComponent
{
	[Attribute("RoofHatch", UIWidgets.EditBox, "Animation signal the hatch PAP reads (0 closed, 1 open)", category: "Narcos")]
	protected string m_sRL_SignalName;

	[Attribute("", UIWidgets.Auto, "SlotManagerComponent slots that keep the hatch shut while they hold an entity (turret, gunner seat, roof ramps)", category: "Narcos")]
	protected ref array<string> m_aRL_BlockingSlots;

	//! The server writes it; clients apply it locally.
	[RplProp(onRplName: "RL_OnStateReplicated")]
	protected bool m_bRL_Open;

	protected SignalsManagerComponent m_RL_Signals;
	protected int m_iRL_SignalId = -1;
	protected int m_iRL_ToggleTick;	// server: last accepted change (rate guard)
	protected bool m_bRL_Blocked;	// cached by RL_RefreshBlocked: the prompt reads it every frame

	//------------------------------------------------------------------------------------------------
	bool RL_IsOpen()
	{
		return m_bRL_Open;
	}

	//------------------------------------------------------------------------------------------------
	//! Cached: true while a blocking slot holds an entity. Refreshed after the slots spawn and before every change.
	bool RL_IsBlocked()
	{
		return m_bRL_Blocked;
	}

	//------------------------------------------------------------------------------------------------
	//! Re-reads the blocking slots. Slot lookups walk the slot list, so this runs on events, not per frame.
	void RL_RefreshBlocked()
	{
		m_bRL_Blocked = false;

		IEntity owner = GetOwner();
		if (!owner || !m_aRL_BlockingSlots || m_aRL_BlockingSlots.IsEmpty())
			return;

		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots)
			return;

		foreach (string slotName : m_aRL_BlockingSlots)
		{
			EntitySlotInfo slot = slots.GetSlotByName(slotName);
			if (slot && slot.GetAttachedEntity())
			{
				m_bRL_Blocked = true;
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open or close. Called from the hatch action, which runs on the server for whoever pressed it (not
	//! local-only). The guard only stops a held or spammed key from flapping the lid.
	void RL_SetOpen_S(bool open)
	{
		if (!Replication.IsServer() || open == m_bRL_Open)
			return;

		int now = System.GetTickCount();
		if (now - m_iRL_ToggleTick < 600)
			return;

		RL_RefreshBlocked();
		if (open && m_bRL_Blocked)
			return;

		m_iRL_ToggleTick = now;
		m_bRL_Open = open;
		Replication.BumpMe();
		RL_Apply();
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_OnStateReplicated()
	{
		RL_Apply();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		m_RL_Signals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		RL_Apply();

		// the slot entities spawn after this, and a streamed-in vehicle may already carry an open hatch
		GetGame().GetCallqueue().CallLater(RL_LateInit, 1000);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(RL_LateInit);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_LateInit()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;

		RL_RefreshBlocked();
		if (m_bRL_Blocked && m_bRL_Open && Replication.IsServer())
		{
			m_bRL_Open = false;
			Replication.BumpMe();
		}

		RL_Apply();
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine: write the state into this machine's local animation signal.
	protected void RL_Apply()
	{
		if (!m_RL_Signals)
			return;

		if (m_iRL_SignalId < 0)
			m_iRL_SignalId = m_RL_Signals.AddOrFindSignal(m_sRL_SignalName, 0);

		if (m_iRL_SignalId < 0)
			return;

		float value;
		if (m_bRL_Open)
			value = 1;

		m_RL_Signals.SetSignalValue(m_iRL_SignalId, value);
	}
}
