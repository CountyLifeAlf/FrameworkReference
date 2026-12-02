[EntityEditorProps(category: "GameScripted/ControlZones", description: "Zone trigger that creates map markers and shows enter/leave messages")]
class RL_ZoneEntityClass: SCR_BaseTriggerEntityClass { }

class RL_ZoneEntity : SCR_BaseTriggerEntity {
	[Attribute("Zone", desc: "Name of this zone")]
	protected string m_sZoneName;

	[Attribute("1 1 1", desc: "Color of the zone marker", uiwidget: UIWidgets.ColorPicker)]
	protected vector m_vMarkerColor;

	[Attribute("", desc: "Message shown when player enters the zone")]
	protected string m_sEnterMessage;

	[Attribute("", desc: "Message shown when player leaves the zone")]
	protected string m_sLeaveMessage;

	protected RplId m_iMapMarkerRplId;
	protected bool m_bIsInZone = false;

	string GetZoneName() { return m_sZoneName; }

	override void EOnInit(IEntity owner) {
		super.EOnInit(owner);
		if (!GetGame().InPlayMode()) return;
		CreateMapMarker();

		AddClassType(SCR_ChimeraCharacter);
		AddClassType(Vehicle);
	}

	override void OnActivate(IEntity ent) {
		super.OnActivate(ent);
		if (Replication.IsServer()) return;
		IEntity player = RL_Utils.GetLocalCharacter();
		if (!player || ent != player || m_bIsInZone) return;
		if (m_sEnterMessage.IsEmpty() || m_sZoneName.IsEmpty()) return;
		RL_Utils.Notify(m_sEnterMessage, m_sZoneName, 5, RL_NotificationType.PRIMARY);
		m_bIsInZone = true;
		UpdateSafeZoneHUD(true);
	}

	override void OnDeactivate(IEntity ent) {
		super.OnDeactivate(ent);
		if (Replication.IsServer()) return;
		IEntity player = RL_Utils.GetLocalCharacter();
		if (!player || ent != player || !m_bIsInZone) return;
		if (m_sLeaveMessage.IsEmpty() || m_sZoneName.IsEmpty()) return;
		RL_Utils.Notify(m_sLeaveMessage, m_sZoneName, 5, RL_NotificationType.PRIMARY);
		m_bIsInZone = false;
		UpdateSafeZoneHUD(false);
	}

	protected bool IsSafeZone() {
		if (m_sZoneName.IsEmpty()) return false;
		string lower = m_sZoneName;
		lower.ToLower();
		return lower.Contains("safe zone") || lower.Contains("safezone");
	}

	protected void UpdateSafeZoneHUD(bool inZone) {
		if (!IsSafeZone()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud) hud.SetSafeZoneVisible(inZone);
	}

	protected void CreateMapMarker() {
		Print("[RL_Zone] CreateMapMarker - " + m_sZoneName);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		GetTransform(spawnParams.Transform);

		Resource markerPrefab = Resource.Load("{E595423ADC263333}Prefabs/World/Locations/Common/RL_MapMarker.et");
		if (!markerPrefab || !markerPrefab.IsValid()) return;
		IEntity marker = RL_Utils.SpawnEntityPrefab(markerPrefab, spawnParams);
		if (!marker) return;
		m_iMapMarkerRplId = EPF_NetworkUtils.GetRplId(marker);

		RL_MapMarker mapMarkerComp = RL_Comp<RL_MapMarker>.Find(marker);
		if (!mapMarkerComp) {
			Print("Deleting marker, no comp");
			SCR_EntityHelper.DeleteEntityAndChildren(marker);
			return;
		}

		float sphereRadius = GetSphereRadius();
		Color markerColor = Color.FromVector(m_vMarkerColor);
		markerColor.SetA(0.3);
		mapMarkerComp.SetMarkerProperties(m_sZoneName, "CIRCLE_MARKER", markerColor);

		mapMarkerComp.SetUseControlZoneLayout(true);
		mapMarkerComp.SetRadius(Math.Round(sphereRadius));
		if (mapMarkerComp.GetWidget()) {
			RichTextWidget textWidget = RichTextWidget.Cast(mapMarkerComp.GetWidget().FindAnyWidget("Text0"));
			if (textWidget) textWidget.SetColor(new Color(0.0, 0.0, 0.0, 1.0));
		}
	}
}
