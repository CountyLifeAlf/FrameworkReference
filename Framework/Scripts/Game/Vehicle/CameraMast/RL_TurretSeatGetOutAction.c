//! Get-out for a turret seat that sits inside its carrier, away from the turret itself (the Cascadia Command
//! Center camera operator chair; the turret is the mast at the rear corner). It works like the console chairs'
//! Stand up: the turret's own fake door at the chair is the exit (the HeliPod's door references borrowed the
//! Command Center's doors and put the operator on the ground outside the side door), then the owner client moves
//! the character onto the first free stand point around the seat. The seat is not an entity of its own, so its
//! frame is the compartment's position in the turret's space (m_vSeatOffset, m_fSeatYaw).
class RL_TurretSeatGetOutAction : RL_VehicleChairStandUpAction
{
	[Attribute("0 0 0", UIWidgets.Coords, "Seat point in the turret's space (the compartment's PassengerPositionInfo offset)")]
	protected vector m_vSeatOffset;

	[Attribute("0", UIWidgets.EditBox, "Seat yaw in the turret's space in degrees (the PassengerPositionInfo yaw)")]
	protected float m_fSeatYaw;

	//------------------------------------------------------------------------------------------------
	//! As the chairs, with the stand points in the seat's frame instead of the action owner's. Runs once per press.
	override protected bool FindStandPoint(IEntity chair, IEntity root, IEntity character, out vector standLocal)
	{
		if (!chair || !root || !character)
			return false;

		vector rotation[3];
		Math3D.AnglesToMatrix(Vector(m_fSeatYaw, 0, 0), rotation);
		vector seat[4];
		seat[0] = rotation[0];
		seat[1] = rotation[1];
		seat[2] = rotation[2];
		seat[3] = m_vSeatOffset;

		array<vector> points = {};
		GetStandPoints(points);
		array<IEntity> exclude = {character, chair};
		foreach (vector point : points)
		{
			vector low = point + Vector(0, 0.35, 0);
			vector high = point + Vector(0, 1.7, 0);
			TraceSphere trace = new TraceSphere();
			trace.Radius = STAND_CLEARANCE;
			trace.Start = chair.CoordToParent(low.Multiply4(seat));
			trace.End = chair.CoordToParent(high.Multiply4(seat));
			trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			trace.ExcludeArray = exclude;
			trace.LayerMask = EPhysicsLayerPresets.Character;
			if (GetGame().GetWorld().TraceMove(trace, null) < 1)
				continue;

			standLocal = root.CoordToLocal(chair.CoordToParent(point.Multiply4(seat)));
			return true;
		}

		return false;
	}
}
