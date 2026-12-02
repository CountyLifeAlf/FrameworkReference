//! Furniture seating. Furniture has no seat entities of its own: the server spawns a slim
//! cargo-seat prefab only while someone is sitting and deletes it when they stand up.
//! Edit RL_SeatConfig.conf to add furniture or move seat points, not this file.

enum RL_ESeatType
{
	SIT,			// stand up in front of the seat
	SIT_EXIT_BACK,	// stand up behind the seat (barber chairs, picnic tables, court chairs)
	SIT_EXIT_LEFT,	// stand up to the seat's left (prison tables)
	LIE				// beds
}

[BaseContainerProps()]
class RL_SeatPoint
{
	[Attribute("0 0 0", UIWidgets.Coords, "Seat position, local to the furniture (same values the old slot Offset used)")]
	vector m_vOffset;

	[Attribute("0 0 0", UIWidgets.Coords, "Seat rotation, local to the furniture, in editor order X Y Z (same values the old slot Angles used)")]
	vector m_vAngles;

	[Attribute("0", UIWidgets.ComboBox, "Pose and stand-up side", enums: ParamEnumArray.FromEnum(RL_ESeatType))]
	RL_ESeatType m_eType;
}

//! A row of seats (benches, sofas, pews). The seat count comes from the row length and the width
//! given to each person, so a longer bench gets more seats without listing each one.
[BaseContainerProps()]
class RL_SeatRow
{
	[Attribute("1", UIWidgets.CheckBox, "Work the row out from the model: it runs along the longest side, centred, with as many seats as fit")]
	bool m_bAuto;

	[Attribute("0.47", UIWidgets.EditBox, "Auto: seat height above the bottom of the model (m)")]
	float m_fHeight;

	[Attribute("0", UIWidgets.EditBox, "Auto: move the row toward the front (+) or back (-) from the model's centre (m)")]
	float m_fDepth;

	[Attribute("0", UIWidgets.CheckBox, "Auto: players face the wrong way - turn the row around")]
	bool m_bFlip;

	[Attribute("0.15", UIWidgets.EditBox, "Auto: space left empty at each end of the row (armrests, legs) (m)")]
	float m_fEndMargin;

	[Attribute("0 0 0", UIWidgets.Coords, "Manual: first seat, local to the furniture")]
	vector m_vFrom;

	[Attribute("0 0 0", UIWidgets.Coords, "Manual: last seat, local to the furniture")]
	vector m_vTo;

	[Attribute("0 0 0", UIWidgets.Coords, "Manual: seat rotation, editor order X Y Z")]
	vector m_vAngles;

	[Attribute("0.65", UIWidgets.EditBox, "Width given to each person (m). 0.65 m is about 2 ft.")]
	float m_fSpacing;

	[Attribute("0", UIWidgets.ComboBox, "Pose and stand-up side", enums: ParamEnumArray.FromEnum(RL_ESeatType))]
	RL_ESeatType m_eType;

	//------------------------------------------------------------------------------------------------
	void Generate(notnull IEntity furniture, notnull array<ref RL_SeatPoint> outPoints)
	{
		float spacing = Math.Max(m_fSpacing, 0.3);
		if (m_bAuto)
			GenerateAuto(furniture, spacing, outPoints);
		else
			GenerateManual(spacing, outPoints);
	}

	//------------------------------------------------------------------------------------------------
	protected void GenerateAuto(IEntity furniture, float spacing, array<ref RL_SeatPoint> outPoints)
	{
		vector mins, maxs;
		furniture.GetBounds(mins, maxs);
		vector centre = (mins + maxs) * 0.5;
		bool alongX = (maxs[0] - mins[0]) >= (maxs[2] - mins[2]);
		int longAxis = 2;
		if (alongX) longAxis = 0;
		float length = maxs[longAxis] - mins[longAxis];

		// Facing: rows along X face +Z, rows along Z use the yaw the prison bench was tuned with.
		float yaw = -90;
		if (alongX) yaw = 0;
		if (m_bFlip) yaw += 180;
		vector angles = Vector(0, yaw, 0);
		vector rotation[3];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), rotation);
		vector front = rotation[2];

		int count = Math.Max(1, Math.Floor((length - 2 * m_fEndMargin) / spacing));
		float first = centre[longAxis] - (count - 1) * spacing * 0.5;
		for (int i = 0; i < count; i++)
		{
			vector offset = centre + front * m_fDepth;
			offset[1] = mins[1] + m_fHeight;
			offset[longAxis] = first + i * spacing;
			outPoints.Insert(MakePoint(offset, angles));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GenerateManual(float spacing, array<ref RL_SeatPoint> outPoints)
	{
		float length = vector.Distance(m_vFrom, m_vTo);
		int count = 1;
		if (length > 0.01) count = Math.Floor(length / spacing) + 1;
		for (int i = 0; i < count; i++)
		{
			float t = 0;
			if (count > 1) t = i / (count - 1.0);
			outPoints.Insert(MakePoint(m_vFrom + (m_vTo - m_vFrom) * t, m_vAngles));
		}
	}

	protected RL_SeatPoint MakePoint(vector offset, vector angles)
	{
		RL_SeatPoint point = new RL_SeatPoint();
		point.m_vOffset = offset;
		point.m_vAngles = angles;
		point.m_eType = m_eType;
		return point;
	}
}

[BaseContainerProps(), SCR_BaseContainerResourceTitleField("m_sFurniturePrefab")]
class RL_FurnitureSeats
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Furniture prefab. Prefabs inheriting from it get the same seats.", "et")]
	ResourceName m_sFurniturePrefab;

	[Attribute(desc: "Individual seats (chairs, armchairs, hand-tuned spots)")]
	ref array<ref RL_SeatPoint> m_aSeats;

	[Attribute(desc: "Rows of seats (benches, sofas, pews). Seat count comes from the length.")]
	ref array<ref RL_SeatRow> m_aRows;

	bool HasSeats()
	{
		return (m_aSeats && !m_aSeats.IsEmpty()) || (m_aRows && !m_aRows.IsEmpty());
	}
}

[BaseContainerProps(configRoot: true)]
class RL_SeatConfig
{
	[Attribute("1", UIWidgets.CheckBox, "Master switch. While off, Sit always falls back to sitting on the ground.")]
	bool m_bEnabled;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Seat spawned for RL_ESeatType.SIT", "et")]
	ResourceName m_sSitPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Seat spawned for RL_ESeatType.SIT_EXIT_BACK", "et")]
	ResourceName m_sSitExitBackPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Seat spawned for RL_ESeatType.SIT_EXIT_LEFT", "et")]
	ResourceName m_sSitExitLeftPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Seat spawned for RL_ESeatType.LIE", "et")]
	ResourceName m_sLiePrefab;

	[Attribute("1.6", UIWidgets.EditBox, "Max distance (m) between the player and a seat point. Checked on the server.")]
	float m_fUseDistance;

	[Attribute("4", UIWidgets.EditBox, "Search radius (m) around the player for seat furniture. Must cover the longest bench offset plus m_fUseDistance.")]
	float m_fSearchRadius;

	[Attribute("6000", UIWidgets.EditBox, "If the player is not in the spawned seat after this many ms, the seat is removed")]
	int m_iEnterTimeoutMs;

	[Attribute()]
	ref array<ref RL_FurnitureSeats> m_aFurniture;

	// GUID (16 hex chars) -> seats, built once on load
	protected ref map<string, RL_FurnitureSeats> m_mByGuid;

	// Prefab name -> seats (null = not seat furniture), filled lazily by FindFurniture
	protected ref map<string, RL_FurnitureSeats> m_mByPrefab;

	// Prefab name -> seat points with rows expanded
	protected ref map<string, ref array<ref RL_SeatPoint>> m_mPointCache;

	//------------------------------------------------------------------------------------------------
	string Validate()
	{
		if (m_sSitPrefab.IsEmpty() || m_sSitExitBackPrefab.IsEmpty() || m_sSitExitLeftPrefab.IsEmpty() || m_sLiePrefab.IsEmpty())
			return "a seat prefab is not set";
		if (m_fUseDistance <= 0 || m_fSearchRadius < m_fUseDistance)
			return "m_fSearchRadius must be at least m_fUseDistance";
		if (!m_aFurniture || m_aFurniture.IsEmpty())
			return "no furniture configured";
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	ResourceName GetSeatPrefab(RL_ESeatType type)
	{
		switch (type)
		{
			case RL_ESeatType.SIT_EXIT_BACK: return m_sSitExitBackPrefab;
			case RL_ESeatType.SIT_EXIT_LEFT: return m_sSitExitLeftPrefab;
			case RL_ESeatType.LIE: return m_sLiePrefab;
		}
		return m_sSitPrefab;
	}

	//------------------------------------------------------------------------------------------------
	//! Seats for this furniture entity, matching its own prefab or any prefab it inherits from.
	RL_FurnitureSeats FindFurniture(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return null;
		EntityPrefabData prefabData = entity.GetPrefabData();
		if (!prefabData) return null;

		if (!m_mByGuid) BuildIndex();

		// The ancestry walk below parses strings; it runs once per prefab, including "not furniture"
		string prefabName = prefabData.GetPrefabName();
		RL_FurnitureSeats cached;
		if (!prefabName.IsEmpty() && m_mByPrefab.Find(prefabName, cached)) return cached;

		RL_FurnitureSeats found;
		BaseContainer container = prefabData.GetPrefab();
		while (container && !found)
		{
			string guid = RL_SeatConfig.GuidOf(container.GetResourceName());
			if (!guid.IsEmpty()) found = m_mByGuid.Get(guid);
			container = container.GetAncestor();
		}

		if (!prefabName.IsEmpty()) m_mByPrefab.Set(prefabName, found);
		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildIndex()
	{
		m_mByGuid = new map<string, RL_FurnitureSeats>();
		m_mByPrefab = new map<string, RL_FurnitureSeats>();
		foreach (RL_FurnitureSeats furniture : m_aFurniture)
		{
			if (!furniture || !furniture.HasSeats()) continue;
			string guid = RL_SeatConfig.GuidOf(furniture.m_sFurniturePrefab);
			if (!guid.IsEmpty()) m_mByGuid.Set(guid, furniture);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every seat point on this furniture: the listed seats plus the rows worked out for its model.
	//! Rows depend only on the prefab's model, so they are built once per prefab and reused.
	array<ref RL_SeatPoint> GetSeatPoints(notnull IEntity furniture, notnull RL_FurnitureSeats seats)
	{
		if (!seats.m_aRows || seats.m_aRows.IsEmpty()) return seats.m_aSeats;

		string cacheKey;
		EntityPrefabData prefabData = furniture.GetPrefabData();
		if (prefabData) cacheKey = prefabData.GetPrefabName();
		if (!m_mPointCache) m_mPointCache = new map<string, ref array<ref RL_SeatPoint>>();
		array<ref RL_SeatPoint> points;
		if (!cacheKey.IsEmpty())
		{
			points = m_mPointCache.Get(cacheKey);
			if (points) return points;
		}

		points = {};
		if (seats.m_aSeats)
		{
			foreach (RL_SeatPoint point : seats.m_aSeats)
				points.Insert(point);
		}
		foreach (RL_SeatRow row : seats.m_aRows)
		{
			if (row) row.Generate(furniture, points);
		}

		// Keyless (embedded) prefabs are rebuilt each time rather than growing the cache per instance.
		if (!cacheKey.IsEmpty()) m_mPointCache.Set(cacheKey, points);
		return points;
	}

	//------------------------------------------------------------------------------------------------
	//! "{0084B2CDC8487EB6}Prefabs/..." -> "0084B2CDC8487EB6". Matching by GUID survives prefab moves.
	static string GuidOf(ResourceName resourceName)
	{
		string name = resourceName;
		if (name.Length() < 18 || name.Get(0) != "{" || name.Get(17) != "}") return string.Empty;
		return name.Substring(1, 16);
	}
}
