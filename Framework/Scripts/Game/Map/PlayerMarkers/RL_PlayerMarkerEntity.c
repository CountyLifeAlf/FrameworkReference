[EntityEditorProps(category: "NarcosLife/Map", description: "Server-driven player map marker, streamed only to allowed viewers")]
class RL_PlayerMarkerEntityClass : GenericEntityClass {}

//! One per tracked player, spawned and moved by RL_PlayerMarkerManager on the server. It is separate from the
//! character so it can reach viewers who don't have the character streamed in. The RL_MapMarker component on
//! the prefab draws it with the normal map marker UI.
class RL_PlayerMarkerEntity : GenericEntity
{
	//! x/z = world position, y = yaw in degrees (height isn't used on the 2D map, so yaw rides along for free)
	[RplProp(onRplName: "OnTrafficReplicated")]
	protected vector m_vPosYaw;

	[RplProp(onRplName: "OnStateReplicated")]
	protected int m_iFlags;

	[RplProp(onRplName: "OnStateReplicated")]
	protected int m_iGangId = -1;

	[RplProp(onRplName: "OnTrafficReplicated")]
	protected string m_sLabel;

	//! Aircraft markers only (2026-11-11): altitude above sea level for the pilots' MFD traffic. Never bumped for players.
	[RplProp(onRplName: "OnTrafficReplicated")]
	protected float m_fAltM;

	//! Client: this marker's row in NarcosAircraft's MFD traffic list while it carries the TRAFFIC flag
	protected ref RL_AircraftTrafficEntry m_Traffic;

	[RplProp()]
	protected int m_iPlayerId;

	//! The tracked character, so viewers who do have it streamed in can draw its live position
	[RplProp()]
	protected RplId m_TargetRplId;

	protected IEntity m_CachedTarget;
	protected RplComponent m_RplComponent;
	protected ref RL_MarkerSubjectInfo m_Info;

	//------------------------------------------------------------------------------------------------
	// Server API
	//------------------------------------------------------------------------------------------------
	void InitServer(int playerId, IEntity target)
	{
		m_iPlayerId = playerId;
		m_TargetRplId = RplId.Invalid();
		if (target)
		{
			RplComponent targetRpl = RplComponent.Cast(target.FindComponent(RplComponent));
			if (targetRpl)
				m_TargetRplId = targetRpl.Id();
		}

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Returns true when the change was large enough to replicate
	bool SetPosYaw(vector pos, float yaw, float minMoveSq, float minTurnDeg, bool force = false)
	{
		if (!force)
		{
			float dx = pos[0] - m_vPosYaw[0];
			float dz = pos[2] - m_vPosYaw[2];
			float turn = Math.AbsFloat(yaw - m_vPosYaw[1]);
			if (turn > 180)
				turn = 360 - turn;
			if ((dx * dx + dz * dz) < minMoveSq && turn < minTurnDeg)
				return false;
		}

		m_vPosYaw = Vector(pos[0], yaw, pos[2]);
		Replication.BumpMe();
		UpdateTraffic();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Aircraft markers: altitude above sea level for the MFD height difference. Returns true when replicated.
	bool SetAlt(float altM, float minDelta)
	{
		if (Math.AbsFloat(altM - m_fAltM) < minDelta)
			return false;

		m_fAltM = altM;
		Replication.BumpMe();
		UpdateTraffic();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Returns true when flags or gang changed
	bool SetState(int flags, int gangId)
	{
		if (m_iFlags == flags && m_iGangId == gangId)
			return false;

		m_iFlags = flags;
		m_iGangId = gangId;
		m_Info = null;
		Replication.BumpMe();
		UpdateTraffic();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Returns true when the label changed
	bool SetLabel(string label)
	{
		if (m_sLabel == label)
			return false;

		m_sLabel = label;
		Replication.BumpMe();
		UpdateTraffic();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	RplComponent GetRplComponent()
	{
		if (!m_RplComponent)
			m_RplComponent = RplComponent.Cast(FindComponent(RplComponent));

		return m_RplComponent;
	}

	//------------------------------------------------------------------------------------------------
	// Shared getters
	//------------------------------------------------------------------------------------------------
	int GetPlayerId()
	{
		return m_iPlayerId;
	}

	//------------------------------------------------------------------------------------------------
	string GetLabel()
	{
		return m_sLabel;
	}

	//------------------------------------------------------------------------------------------------
	int GetMarkerFlags()
	{
		return m_iFlags;
	}

	//------------------------------------------------------------------------------------------------
	bool HasFlag(RL_EPlayerMarkerFlag flag)
	{
		return (m_iFlags & flag) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Snapshot for the client-side UI check (the server already filtered by streaming)
	RL_MarkerSubjectInfo GetInfo()
	{
		if (!m_Info)
		{
			m_Info = new RL_MarkerSubjectInfo();
			m_Info.m_iFlags = m_iFlags;
			m_Info.m_iGangId = m_iGangId;
		}

		return m_Info;
	}

	//------------------------------------------------------------------------------------------------
	//! Live character when streamed in nearby (smooth), otherwise the last replicated position
	vector GetLivePosition()
	{
		// Under the radar floor the map keeps the frozen last radar position, even with the aircraft nearby
		IEntity target = ResolveTarget();
		if (target && !HasFlag(RL_EPlayerMarkerFlag.RADAR_LOST))
			return target.GetOrigin();

		return Vector(m_vPosYaw[0], 0, m_vPosYaw[2]);
	}

	//------------------------------------------------------------------------------------------------
	float GetLiveYaw()
	{
		IEntity target = ResolveTarget();
		if (target && !HasFlag(RL_EPlayerMarkerFlag.RADAR_LOST))
			return target.GetYawPitchRoll()[0];

		return m_vPosYaw[1];
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity ResolveTarget()
	{
		if (m_CachedTarget && !m_CachedTarget.IsDeleted())
			return m_CachedTarget;

		m_CachedTarget = null;
		if (!m_TargetRplId.IsValid())
			return null;

		m_CachedTarget = EPF_NetworkUtils.FindEntityByRplId(m_TargetRplId);
		return m_CachedTarget;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: flags or gang changed, rebuild the cached snapshot on next use
	protected void OnStateReplicated()
	{
		m_Info = null;
		UpdateTraffic();
	}

	//------------------------------------------------------------------------------------------------
	//! Client: position, altitude or label of a traffic marker changed
	protected void OnTrafficReplicated()
	{
		UpdateTraffic();
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps this marker's row in NarcosAircraft's MFD traffic list (2026-11-11). Only TRAFFIC markers have one; the
	//! server streams those only to pilots and co-pilots in range. A dedicated server has no screen and keeps none.
	protected void UpdateTraffic()
	{
		if (!HasFlag(RL_EPlayerMarkerFlag.TRAFFIC) || System.IsConsoleApp())
		{
			if (m_Traffic)
			{
				RL_AircraftTraffic.Remove(m_Traffic);
				m_Traffic = null;
			}
			return;
		}

		if (!m_Traffic)
		{
			m_Traffic = new RL_AircraftTrafficEntry();
			RL_AircraftTraffic.Add(m_Traffic);
		}

		m_Traffic.m_sLabel = m_sLabel;
		m_Traffic.m_bHeli = HasFlag(RL_EPlayerMarkerFlag.HELI);
		m_Traffic.m_TargetId = m_TargetRplId;
		m_Traffic.Report(Vector(m_vPosYaw[0], 0, m_vPosYaw[2]), m_vPosYaw[1], m_fAltM);
	}

	//------------------------------------------------------------------------------------------------
	void RL_PlayerMarkerEntity(IEntitySource src, IEntity parent) {
		m_TargetRplId = RplId.Invalid();

		if (Replication.IsServer() && RplSession.Mode() == RplMode.Dedicated) {
			Print("[RL_PlayerMarkerEntity] OnPostInit");
			string dumpstring = string.Empty;
			//Debug.DumpStack();
			Debug.DumpStack(dumpstring);

			if (!dumpstring.Contains("RL_Utils.c")) {
				BaseWorld world = GetGame().GetWorld();
				if (!world) return;

				float currentTime = world.GetWorldTime();
				//Print("[RL_PlayerMarkerEntity] ServerTime = " + currentTime);
				if (currentTime > 1000) {
					Print(dumpstring);
					Print("[RL_PlayerMarkerEntity] SUS SPAWN DELETING " + this);
					GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 1, false, this);
				}
//			} else {
//				Print(dumpstring);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void ~RL_PlayerMarkerEntity()
	{
		if (m_Traffic)
			RL_AircraftTraffic.Remove(m_Traffic);
	}
}
