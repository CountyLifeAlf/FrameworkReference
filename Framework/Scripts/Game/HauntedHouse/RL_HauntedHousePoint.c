enum RL_EHauntedPointRole
{
	MAZE_ENTRANCE,
	HOUSE_RETURN	// optional: runs return players to where they knocked; this is only for someone left in the maze across a restart
}

[EntityEditorProps(category: "RL/HauntedHouse", description: "Haunted house teleport destination")]
class RL_HauntedHousePointClass : SCR_PositionClass { }

//! Placed in the world to mark where the haunted house teleports players.
//! Rewards use the UFO probe spawns (RL_TractorBeamSpawnPoint) instead.
class RL_HauntedHousePoint : SCR_Position
{
	[Attribute("0", UIWidgets.ComboBox, "What this point is used for", enums: ParamEnumArray.FromEnum(RL_EHauntedPointRole))]
	protected RL_EHauntedPointRole m_eRole;

	protected static ref array<RL_HauntedHousePoint> s_aPoints = {};

	static RL_HauntedHousePoint GetRandomPoint(RL_EHauntedPointRole role)
	{
		if (!s_aPoints) return null;
		array<RL_HauntedHousePoint> matches = {};
		foreach (RL_HauntedHousePoint point : s_aPoints)
		{
			if (point && !point.IsDeleted() && point.m_eRole == role) matches.Insert(point);
		}
		if (matches.IsEmpty()) return null;
		return matches.GetRandomElement();
	}

	#ifdef WORKBENCH
	override void SetColorAndText()
	{
		m_sText = "Haunted " + typename.EnumToString(RL_EHauntedPointRole, m_eRole);
		m_iColor = Color.ORANGE;
	}
	#endif

	void RL_HauntedHousePoint(IEntitySource src, IEntity parent)
	{
		SetFlags(EntityFlags.STATIC, true);
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		if (world.GetWorldTime() > 1000)
		{
			Print("[RL_HauntedHousePoint] SUS SPAWN " + this);
			return;
		}

		if (GetGame().InPlayMode() && s_aPoints) s_aPoints.Insert(this);
	}

	void ~RL_HauntedHousePoint()
	{
		if (s_aPoints) s_aPoints.RemoveItem(this);
	}
}
