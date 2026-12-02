[ComponentEditorProps(category: "GameScripted/RandomEvents", description: "Drives the scripted parachute descent of a heli drop crate")]
class RL_HeliDropDescentComponentClass : ScriptComponentClass
{
}

class RL_HeliDropDescentComponent : ScriptComponent
{
	static const int   TICK_MS     = 100;
	static const float FALL_SPEED  = 0.4;	// 100m drop at 0.3333 m/s = ~5 minutes to land

	protected float    m_fGroundY;
	protected IEntity  m_Parachute;
	protected bool     m_bDescending;

	[RplProp()]
	protected bool m_bSmokeVisible;
	protected bool m_bSmokeVisibleLocal = true;

	protected ref ScriptInvoker m_OnLanded;

	override bool RplSave(ScriptBitWriter writer) {
		writer.WriteBool(m_bSmokeVisible);
		return true;
	}

	override bool RplLoad(ScriptBitReader reader){
		reader.ReadBool(m_bSmokeVisible);
		if (!Replication.IsServer()) GetGame().GetCallqueue().CallLater(SetSmokeVisibleLocal, 300, false, m_bSmokeVisible);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnLanded()
	{
		if (!m_OnLanded)
			m_OnLanded = new ScriptInvoker();
		return m_OnLanded;
	}

	//------------------------------------------------------------------------------------------------
	void StartDescent(vector dropPos, float groundY, IEntity parachute)
	{
		if (!Replication.IsServer()) return;
		if (m_bDescending) return;

		IEntity owner = GetOwner();
		if (!owner) return;

		m_fGroundY    = groundY;
		m_Parachute   = parachute;
		m_bDescending = true;

		SCR_PhysicsHelper.ChangeSimulationState(owner, SimulationState.NONE, true);
		ApplyPositionLocal(dropPos);
		Rpc(RpcDo_ApplyPosition, dropPos);

		// Keep the smoke hidden during the fall; it gets revealed on landing.
		SetSmokeVisibleLocal(false);
		Rpc(RpcDo_SetSmokeVisible, false);

		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		IEntity owner = GetOwner();
		if (!owner)
		{
			GetGame().GetCallqueue().Remove(Tick);
			return;
		}

		vector pos = owner.GetOrigin();
		float step = FALL_SPEED * (TICK_MS * 0.001);
		pos[1] = pos[1] - step;

		bool landed = (pos[1] <= m_fGroundY);
		if (landed)
			pos[1] = m_fGroundY;

		ApplyPositionLocal(pos);
		Rpc(RpcDo_ApplyPosition, pos);

		if (landed)
		{
			GetGame().GetCallqueue().Remove(Tick);
			m_bDescending = false;
			SCR_PhysicsHelper.ChangeSimulationState(owner, SimulationState.COLLISION, true);

			if (m_Parachute && !m_Parachute.IsDeleted())
				SCR_EntityHelper.DeleteEntityAndChildren(m_Parachute);
			m_Parachute = null;

			// Parachute is gone — now reveal the smoke on every machine.
			m_bSmokeVisible = true;
			Replication.BumpMe();

			SetSmokeVisibleLocal(true);
			Rpc(RpcDo_SetSmokeVisible, true);

			if (m_OnLanded)
				m_OnLanded.Invoke(pos);
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ApplyPosition(vector pos)
	{
		ApplyPositionLocal(pos);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyPositionLocal(vector pos)
	{
		IEntity owner = GetOwner();
		if (!owner) return;

		owner.SetOrigin(pos);

		GenericEntity ge = GenericEntity.Cast(owner);
		if (ge)
			ge.OnTransformReset();

		owner.Update();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetSmokeVisible(bool visible)
	{
		SetSmokeVisibleLocal(visible);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetSmokeVisibleLocal(bool visible)
	{
		m_bSmokeVisibleLocal = visible;

		IEntity smoke = GetSmokeEntity();
		if (!smoke)
			return;

		if (visible)
			smoke.SetFlags(EntityFlags.VISIBLE, true);
		else
			smoke.ClearFlags(EntityFlags.VISIBLE, true);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetSmokeEntity()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		SlotManagerComponent slotManager = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slotManager)
			return null;

		EntitySlotInfo slot = slotManager.GetSlotByName("Smoke");
		if (!slot)
			return null;

		return slot.GetAttachedEntity();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Tick);
		super.OnDelete(owner);
	}
};
