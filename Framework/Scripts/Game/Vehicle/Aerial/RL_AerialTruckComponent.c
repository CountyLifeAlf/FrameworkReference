//! Narcos: the truck half of an aerial ladder fire truck (SPH 100). It answers three questions for the aerial
//! (RL_AerialLadderComponent, a Turret slotted on this truck), the leg hold actions (RL_AerialLegActions.c) and the
//! engine-start check (RL_AerialEngineLock.c): where the legs are, whether the aerial is stowed, and whether the
//! truck may drive.
//! The leg phase is not owned here. The generic hold actions (SCR_ScriptedSignalUserAction and the key-gated
//! RL_VehicleKeySignal* actions) drive and synchronize the vehicle signal themselves; this component only reads it.
//! Measured on this truck (test sph100, 2026-11-15): while a player holds an action, the server and every client
//! present step the signal and end on the same value (runs 16 and 21); a client that joins afterwards gets the
//! value with the truck (run 22); a value set on the server through the action alone does not reach clients
//! (run 16), so nothing but the hold actions may write it.
//! Rule 2, no driving while set up: while the legs are not fully stowed or the aerial is not stowed, the server
//! stops the engine and keeps the persistent handbrake on, and the engine refuses to start
//! (RL_AerialEngineLock.c). Nothing here is replicated: every machine can answer IsDriveLocked from the synced leg
//! signal and the aerial's replicated pose.
//! The handbrake is written on the machine that owns the truck. With the driver's seat empty that is the server,
//! and its write holds. With a driver seated his client owns the vehicle node (driverOwnership test) and reports
//! the handbrake to the server, so a server write is overwritten at once (sph100 run 1: off 3 s after six server
//! writes). The server therefore also sends the order to the owner (RpcDo_RL_AerialParkingBrake).
[ComponentEditorProps(category: "Narcos/Vehicle", description: "Aerial ladder truck: reads the leg phase, finds the slotted aerial and keeps the truck from driving while set up")]
class RL_AerialTruckComponentClass : ScriptComponentClass
{
}

class RL_AerialTruckComponent : ScriptComponent
{
	[Attribute("OutriggerPhase", UIWidgets.EditBox, "Vehicle signal the leg hold actions drive: 0 stowed, 1 beams out and feet down", category: "Narcos")]
	protected string m_sLegSignal;

	[Attribute("Aerial", UIWidgets.EditBox, "SlotManagerComponent slot that holds the aerial turret. Empty: the first slot whose entity has RL_AerialLadderComponent", category: "Narcos")]
	protected string m_sAerialSlot;

	[Attribute("0.01", UIWidgets.EditBox, "Leg phase at or below which the legs count as stowed (the truck may drive)", params: "0 1", category: "Narcos Safety")]
	protected float m_fLegsStowedPhase;

	[Attribute("0.99", UIWidgets.EditBox, "Leg phase at or above which the legs count as down (the ladder may rise)", params: "0 1", category: "Narcos Safety")]
	protected float m_fLegsDownPhase;

	[Attribute("1", UIWidgets.EditBox, "Speed in km/h above which the legs refuse to go out (RL_AerialLegExtendAction)", params: "0 20", category: "Narcos Safety")]
	protected float m_fMaxSetUpSpeedKmh;

	protected static const int LOCK_TICK_MS = 500;
	protected static const int RETRY_MS = 1000;

	protected SignalsManagerComponent m_Signals;
	protected CarControllerComponent m_Controller;
	protected int m_iLegSignal = -1;
	protected int m_iLegSignalTick;		// last failed signal lookup
	protected RL_AerialLadderComponent m_Aerial;	// on the slotted child; re-checked on every use
	protected int m_iAerialTick;		// last failed aerial lookup
	protected bool m_bLocked;			// server: the last tick's answer

	//------------------------------------------------------------------------------------------------
	//! 0 stowed to 1 down. Any machine. 0 until the signal exists.
	//! FindSignal only: creating a local signal of this name here could take the name before the hold action
	//! registers its synchronized one.
	float GetLegPhase()
	{
		if (!m_Signals)
			return 0;

		if (m_iLegSignal < 0)
		{
			// prompt checks call this every frame: keep a miss for RETRY_MS
			int now = System.GetTickCount();
			if (m_iLegSignalTick != 0 && now - m_iLegSignalTick < RETRY_MS)
				return 0;

			m_iLegSignal = m_Signals.FindSignal(m_sLegSignal);
			if (m_iLegSignal < 0)
			{
				m_iLegSignalTick = now;
				return 0;
			}
		}

		return m_Signals.GetSignalValue(m_iLegSignal);
	}

	//------------------------------------------------------------------------------------------------
	bool AreLegsDown()
	{
		return GetLegPhase() >= m_fLegsDownPhase;
	}

	//------------------------------------------------------------------------------------------------
	bool AreLegsStowed()
	{
		return GetLegPhase() <= m_fLegsStowedPhase;
	}

	//------------------------------------------------------------------------------------------------
	//! The aerial in the slot, or null. Cached; a miss is kept for RETRY_MS because prompt checks call this.
	RL_AerialLadderComponent GetAerial()
	{
		if (m_Aerial)
		{
			IEntity aerialEntity = m_Aerial.GetOwner();
			if (aerialEntity && !aerialEntity.IsDeleted())
				return m_Aerial;

			m_Aerial = null;
		}

		int now = System.GetTickCount();
		if (m_iAerialTick != 0 && now - m_iAerialTick < RETRY_MS)
			return null;

		m_iAerialTick = now;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return null;

		SlotManagerComponent slotManager = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slotManager)
			return null;

		if (!m_sAerialSlot.IsEmpty())
		{
			EntitySlotInfo namedSlot = slotManager.GetSlotByName(m_sAerialSlot);
			if (namedSlot)
				m_Aerial = FindAerialOn(namedSlot.GetAttachedEntity());

			return m_Aerial;
		}

		array<EntitySlotInfo> slotInfos = {};
		slotManager.GetSlotInfos(slotInfos);
		foreach (EntitySlotInfo slotInfo : slotInfos)
		{
			if (!slotInfo)
				continue;

			m_Aerial = FindAerialOn(slotInfo.GetAttachedEntity());
			if (m_Aerial)
				break;
		}

		return m_Aerial;
	}

	//------------------------------------------------------------------------------------------------
	protected RL_AerialLadderComponent FindAerialOn(IEntity entity)
	{
		if (!entity || entity.IsDeleted())
			return null;

		return RL_AerialLadderComponent.Cast(entity.FindComponent(RL_AerialLadderComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! True when the aerial is flat and retracted, and for a truck with no aerial in the slot.
	bool IsAerialStowed()
	{
		RL_AerialLadderComponent aerial = GetAerial();
		return !aerial || aerial.IsStowed();
	}

	//------------------------------------------------------------------------------------------------
	//! Rule 2. Any machine.
	bool IsDriveLocked()
	{
		return !AreLegsStowed() || !IsAerialStowed();
	}

	//------------------------------------------------------------------------------------------------
	//! Slow enough to put the legs out. Any machine; the server's answer is the one that counts.
	bool IsStationary()
	{
		if (!m_Controller)
			return true;

		VehicleBaseSimulation simulation = m_Controller.GetBaseSimulation();
		if (!simulation)
			return true;

		return Math.AbsFloat(simulation.GetSpeedKmh()) <= m_fMaxSetUpSpeedKmh;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!owner || !GetGame().InPlayMode())
			return;

		m_Signals = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		m_Controller = CarControllerComponent.Cast(owner.FindComponent(CarControllerComponent));

		if (!Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(ServerTick, LOCK_TICK_MS, true);
		if (m_Controller)
			m_Controller.GetOnEngineStart().Insert(OnEngineStarted);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(ServerTick);
		queue.Remove(EnforceLock);
		if (m_Controller && Replication.IsServer())
			m_Controller.GetOnEngineStart().Remove(OnEngineStarted);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Server, every LOCK_TICK_MS. The leg signal has no change event, so this is a poll: one signal read and two
	//! compares per aerial truck.
	protected void ServerTick()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return;

		// the aerial's turret aim for machines that stream it in later (RL_AerialLadderComponent)
		RL_AerialLadderComponent aerial = GetAerial();
		if (aerial)
			aerial.SampleRestAim_S();

		bool locked = IsDriveLocked();
		if (locked != m_bLocked)
		{
			m_bLocked = locked;
			Print("[RL_Aerial] drive lock " + locked.ToString() + " legs=" + GetLegPhase().ToString() + " aerialStowed=" + IsAerialStowed().ToString());
		}

		if (locked)
			EnforceLock();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an engine that started anyway (a client that skipped the start check) is stopped on the next frame
	//! instead of on the next tick. Deferred: this runs inside the controller's engine-start callback.
	protected void OnEngineStarted()
	{
		if (IsDriveLocked())
			GetGame().GetCallqueue().CallLater(EnforceLock, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: engine off, parking brake on. The brake is re-applied each tick because the driver can release it:
	//! at most one order per LOCK_TICK_MS, and only while the server reads the brake as off.
	protected void EnforceLock()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !m_Controller || !IsDriveLocked())
			return;

		if (m_Controller.IsEngineOn())
			m_Controller.StopEngine(false);

		if (m_Controller.GetPersistentHandBrake())
			return;

		// holds while the server owns the truck (empty driver's seat)
		m_Controller.SetPersistentHandBrake(true);
		// a seated driver's client owns it: that machine has to set it
		Rpc(RpcDo_RL_AerialParkingBrake);
	}

	//------------------------------------------------------------------------------------------------
	//! The machine that owns the truck (the driver's client, or the server itself): parking brake on. The server
	//! decided; this machine does not ask its own copy of the leg signal again.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_RL_AerialParkingBrake()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_Controller)
			return;

		m_Controller.SetPersistentHandBrake(true);
		Print("[RL_Aerial] parking brake ordered by the server while set up, now " + m_Controller.GetPersistentHandBrake().ToString());
	}
}
