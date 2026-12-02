enum RL_EDeliveryPointType
{
	DEPOT,
	PICKUP,
	DROPOFF,
	SHOP	// a shop NPC: can be the pickup or the drop-off
}

// On a delivery NPC (depot, pickup, drop-off) or a shop NPC. Server-only static registry; clients never get a list.
[ComponentEditorProps(category: "Narcos/Jobs", description: "Delivery job depot / pickup / drop-off / shop point")]
class RL_DeliveryPointComponentClass : ScriptComponentClass {}

class RL_DeliveryPointComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.ComboBox, "What this NPC does in the delivery job", enums: ParamEnumArray.FromEnum(RL_EDeliveryPointType))]
	protected RL_EDeliveryPointType m_eType;

	[Attribute("", desc: "Name shown on the player's waypoint (optional; shops use their map marker text)")]
	protected string m_sDisplayName;

	[Attribute("1", desc: "Use this NPC for deliveries")]
	protected bool m_bEnabled;

	[Attribute("0", desc: "Use it even when its shop is faction-locked (e.g. the prison shops)")]
	protected bool m_bAllowFactionShop;

	[Attribute("0", desc: "Only use this stop while Corrections (DOC) is open (prison stops)")]
	protected bool m_bRequiresCorrectionsOpen;

	bool RequiresCorrectionsOpen() { return m_bRequiresCorrectionsOpen; }

	protected bool m_bActive;
	protected static ref array<RL_DeliveryPointComponent> s_aPoints = {};

	override void OnPostInit(IEntity owner)
	{
		if (!GetGame().InPlayMode()) return;
		m_bActive = m_bEnabled && (m_bAllowFactionShop || !IsFactionLocked(owner));
		if (m_bActive && Replication.IsServer()) s_aPoints.Insert(this);
	}

	override void OnDelete(IEntity owner)
	{
		if (s_aPoints) s_aPoints.RemoveItem(this);
		super.OnDelete(owner);
	}

	//! A placed shop NPC whose vehicle shop is limited to a faction (Police, EMS, Mafia, Government, DPW, ...).
	protected static bool IsFactionLocked(IEntity owner)
	{
		RL_VehicleSystemComponent vehicleShop = RL_VehicleSystemComponent.Cast(owner.FindComponent(RL_VehicleSystemComponent));
		if (!vehicleShop) return false;
		RL_VehicleSystemComponentClass data = RL_VehicleSystemComponentClass.Cast(vehicleShop.GetComponentData(owner));
		return data && (data.m_bPoliceOnly || data.m_bEMSOnly || !data.m_sRequiredFaction.IsEmpty());
	}

	bool IsDeliveryActive() { return m_bActive; }
	RL_EDeliveryPointType GetPointType() { return m_eType; }
	EntityID GetPointId() { return GetOwner().GetID(); }
	vector GetPosition() { return GetOwner().GetOrigin(); }

	bool ServesAs(RL_EDeliveryPointType type)
	{
		if (!m_bActive) return false;
		if (m_eType == type) return true;
		return m_eType == RL_EDeliveryPointType.SHOP && (type == RL_EDeliveryPointType.PICKUP || type == RL_EDeliveryPointType.DROPOFF);
	}

	string GetDisplayName()
	{
		if (!m_sDisplayName.IsEmpty()) return m_sDisplayName;
		RL_MapMarker marker = RL_MapMarker.Cast(GetOwner().FindComponent(RL_MapMarker));
		if (marker && !marker.GetText().IsEmpty()) return marker.GetText();
		if (m_eType == RL_EDeliveryPointType.PICKUP) return "Package Pickup";
		if (m_eType == RL_EDeliveryPointType.DROPOFF) return "Package Drop-off";
		if (m_eType == RL_EDeliveryPointType.SHOP) return "Shop";
		return "Delivery Depot";
	}

	// Server only. Few other delivery stops nearby = rural; cached because the stops are static world NPCs.
	// Depots aren't stops. Prison stops count even while Corrections is closed, so the answer never changes.
	protected int m_iRural = -1;
	bool IsRural()
	{
		if (m_iRural != -1) return m_iRural == 1;
		vector position = GetPosition();
		float radiusSq = RL_JobTuning.DELIVERY_RURAL_RADIUS * RL_JobTuning.DELIVERY_RURAL_RADIUS;
		int neighbors;
		foreach (RL_DeliveryPointComponent other : s_aPoints)
		{
			if (!other || other == this || other.GetPointType() == RL_EDeliveryPointType.DEPOT) continue;
			if (vector.DistanceSqXZ(position, other.GetPosition()) <= radiusSq) neighbors++;
		}
		m_iRural = 0;
		if (neighbors < RL_JobTuning.DELIVERY_RURAL_MIN_NEIGHBORS) m_iRural = 1;
		return m_iRural == 1;
	}

	static void GetPoints(RL_EDeliveryPointType type, notnull array<RL_DeliveryPointComponent> outPoints)
	{
		outPoints.Clear();
		foreach (RL_DeliveryPointComponent point : s_aPoints)
		{
			if (point && point.ServesAs(type)) outPoints.Insert(point);
		}
	}
}
