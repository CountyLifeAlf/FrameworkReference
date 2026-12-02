[EntityEditorProps(category: "GameScripted/ControlZones", description: "Gang control zone trigger for territory control system")]
class RL_ControlZoneEntityClass: SCR_BaseTriggerEntityClass
{
}

class RL_ControlZoneEntity : SCR_BaseTriggerEntity
{
	[Attribute("1", desc: "Unique zone ID")]
	protected int m_iZoneId;
	
	[Attribute("Control Zone", desc: "Name of this control zone")]
	protected string m_sZoneName;
	
	[Attribute("30", desc: "Time in seconds required to capture this zone")]
	protected int m_iCaptureTime;
	
	[Attribute("500", desc: "Passive income paid to controlling gang bank per paycheck cycle")]
	protected int m_iPayoutAmount;
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected int m_iControllingGangId = -1;
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected int m_iCapturingGangId = -1;
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected bool m_bCaptureInProgress = false;
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected int m_iCaptureStartTime = 0;
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected string m_sControllingGangName = "";
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected string m_sCapturingGangName = "";
	
	[RplProp(onRplName: "OnControlStateChanged")]
	protected int m_iRemainingCaptureTime = 0;

	protected int m_iEffectiveCaptureTime = 0;

	protected int m_iCaptureCheckInterval = 1000;
	protected RL_MapMarker m_mapMarker;
	protected IEntity m_ownerEntity;
	protected ref map<string, string> m_gangNameCache;
	protected bool m_bPendingCaptureNotification = false;
	static const int POLICE_UNCAP_ID = -2;
	
	int GetZoneId() { return m_iZoneId; }
	string GetZoneName() { return m_sZoneName; }
	int GetCaptureTime() { return m_iCaptureTime; }
	int GetPayoutAmount() { return m_iPayoutAmount; }
	int GetControllingGangId() { return m_iControllingGangId; }
	int GetCapturingGangId() { return m_iCapturingGangId; }
	bool IsCaptureInProgress() { return m_bCaptureInProgress; }
	string GetControllingGangName() { return m_sControllingGangName; }
	
	void OnControlStateChanged()
	{
		if (m_mapMarker)
		{
			UpdateMapMarker();
		}
	}

	
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		
		m_ownerEntity = owner;
		
		if (!GetGame().InPlayMode()) 
			return;
		
		AddClassType(SCR_ChimeraCharacter);
		CreateMapMarker();
		UpdateMapMarker();
		
		RL_ControlZoneManager manager = RL_ControlZoneManager.GetInstance();
		if (manager)
			manager.RegisterControlZone(this);
			
		if (Replication.IsServer())
			LoadControlZoneState();
		else
		{
			GetGame().GetCallqueue().CallLater(UpdateMapMarker, 1000, false);
		}
	}
	
	void ~RL_ControlZoneEntity()
	{
		GetGame().GetCallqueue().Remove(CheckCaptureProgress);
		
		RL_ControlZoneManager manager = RL_ControlZoneManager.GetInstance();
		if (manager)
			manager.UnregisterControlZone(this);
			
		if (m_mapMarker && m_mapMarker.GetOwner())
			delete m_mapMarker.GetOwner();
	}
	
	void StartCapture(int gangId, SCR_ChimeraCharacter initiator)
	{
		if (!Replication.IsServer())
		{
			return;
		}
		
		Print(string.Format("[RL_ControlZoneEntity] StartCapture called - Gang: %1, Current controlling gang: %2, Capture in progress: %3", 
			gangId, m_iControllingGangId, m_bCaptureInProgress));
		
		if (m_bCaptureInProgress)
		{
			Print(string.Format("[RL_ControlZoneEntity] StartCapture blocked - capture already in progress"));
			return;
		}
			
		if (gangId != POLICE_UNCAP_ID && m_iControllingGangId == gangId)
		{
			Print(string.Format("[RL_ControlZoneEntity] StartCapture blocked - gang %1 already controls zone", gangId));
			return;
		}
		
		m_iCapturingGangId = gangId;
		m_bCaptureInProgress = true;
		m_iCaptureStartTime = System.GetUnixTime();
		float controllerMul = RL_PerksUtils.GetReductionMultiplier(initiator, "CONTROLLER", {0.10});
		m_iEffectiveCaptureTime = Math.Round(m_iCaptureTime * controllerMul);
		m_iRemainingCaptureTime = m_iEffectiveCaptureTime;
		
		if (gangId == POLICE_UNCAP_ID)
		{
			m_sCapturingGangName = "Police";
			NotifyPlayersInZone(string.Format("Police started neutralizing %1", m_sZoneName));
		}
		// Get gang name from cache or fetch it
		else if (m_gangNameCache && m_gangNameCache.Contains(gangId.ToString()))
		{
			m_sCapturingGangName = m_gangNameCache.Get(gangId.ToString());
			string gangName = m_sCapturingGangName;
			NotifyPlayersInZone(string.Format("%1 started capturing %2", gangName, m_sZoneName));
			Print(string.Format("[RL_ControlZoneEntity] Gang %1 (%2) started capturing zone %3", gangId, gangName, m_sZoneName));
		}
		else
		{
			m_sCapturingGangName = string.Format("Gang %1", gangId);
			m_bPendingCaptureNotification = true;
			FetchGangName(gangId);
			Print(string.Format("[RL_ControlZoneEntity] Gang %1 started capturing zone %2 (fetching gang name...)", gangId, m_sZoneName));
		}
		
		Replication.BumpMe();
		UpdateMapMarker();
		
		if (gangId != POLICE_UNCAP_ID && m_ownerEntity)
			RollPoliceDetection(m_ownerEntity.GetOrigin());
		
		GetGame().GetCallqueue().CallLater(CheckCaptureProgress, m_iCaptureCheckInterval);
	}
	
	protected void RollPoliceDetection(vector position)
	{
		int randomChance = Math.RandomInt(0, 4);
		if (randomChance == 0)
		{
			string message = string.Format("An informant has reported gang activity at %1.", m_sZoneName);
			string markerMessage = "Gang Activity Reported";
			IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", markerMessage, 1800000);
			int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
			RL_Utils.NotifyAllPolice(message, "Control Zone Alert", "Informant Report", position, -1, "", 1800, markerRplId);
		}
	}
	
	protected void CheckCaptureProgress()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bCaptureInProgress)
			return;
		
		// Check if at least one gang member is still in zone and alive
		array<IEntity> entitiesInside = {};
		GetEntitiesInside(entitiesInside);
		
		bool hasValidMember = false;
		foreach (IEntity entity : entitiesInside)
		{
			if (!entity || entity.IsDeleted()) continue;

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character)
				continue;
				
			if (m_iCapturingGangId == POLICE_UNCAP_ID)
			{
				if (!character.IsPolice())
					continue;
			}
			else
			{
				if (character.GetGangId() != m_iCapturingGangId)
					continue;
			}

			if (!RL_MedicalUtils.IsAlive(character))
				continue;
				
			hasValidMember = true;
			break;
		}
		
		if (!hasValidMember)
		{
			FailCapture();
			return;
		}
		
		// Check if capture time has elapsed
		int currentTime = System.GetUnixTime();
		int elapsedTime = currentTime - m_iCaptureStartTime;
		int captureTime = m_iEffectiveCaptureTime;
		if (captureTime <= 0) captureTime = m_iCaptureTime;
		m_iRemainingCaptureTime = Math.Max(0, captureTime - elapsedTime);
		
		if (elapsedTime >= captureTime)
		{
			CompleteCapture();
		}
		else
		{
			Replication.BumpMe();
			UpdateMapMarker();
			GetGame().GetCallqueue().CallLater(CheckCaptureProgress, m_iCaptureCheckInterval);
		}
	}
	
	protected void FailCapture()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bCaptureInProgress)
			return;
			
		if (m_iCapturingGangId == POLICE_UNCAP_ID)
		{
			NotifyPlayersInZone(string.Format("Police failed to neutralize %1", m_sZoneName));
		}
		else
		{
			string gangName = m_sCapturingGangName;
			NotifyPlayersInZone(string.Format("%1 failed to capture %2", gangName, m_sZoneName));
			Print(string.Format("[RL_ControlZoneEntity] Gang %1 (%2) failed to capture zone %3", m_iCapturingGangId, gangName, m_sZoneName));
		}
		
		m_bCaptureInProgress = false;
		m_iCapturingGangId = -1;
		m_sCapturingGangName = "";
		m_iCaptureStartTime = 0;
		m_iRemainingCaptureTime = 0;
		m_iEffectiveCaptureTime = 0;
		m_bPendingCaptureNotification = false;
		
		Replication.BumpMe();
		UpdateMapMarker();
	}
	
	protected void CompleteCapture()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bCaptureInProgress)
			return;
			
		if (m_iCapturingGangId == POLICE_UNCAP_ID)
		{
			NotifyPlayersInZone(string.Format("Police successfully neutralized %1", m_sZoneName));
			m_iControllingGangId = -1;
			m_sControllingGangName = "";
		}
		else
		{
			string gangName = m_sCapturingGangName;
			NotifyPlayersInZone(string.Format("%1 successfully captured %2", gangName, m_sZoneName));
			Print(string.Format("[RL_ControlZoneEntity] Gang %1 (%2) successfully captured zone %3", m_iCapturingGangId, gangName, m_sZoneName));
			
			m_iControllingGangId = m_iCapturingGangId;
			m_sControllingGangName = m_sCapturingGangName;
		}
		m_bCaptureInProgress = false;
		m_iCapturingGangId = -1;
		m_sCapturingGangName = "";
		m_iCaptureStartTime = 0;
		m_iRemainingCaptureTime = 0;
		m_iEffectiveCaptureTime = 0;
		m_bPendingCaptureNotification = false;

		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_ControlZoneFeesManager feesManager = RL_Comp<RL_ControlZoneFeesManager>.Find(gameMode);
		if (feesManager)
			feesManager.ClearDeniedFeesForZone(m_iZoneId);
		
		Replication.BumpMe();
		UpdateMapMarker();
		
		SaveControlZoneState();
	}
	
	protected void NotifyPlayersInZone(string message)
	{
		array<IEntity> entitiesInside = {};
		GetEntitiesInside(entitiesInside);
		
		foreach (IEntity entity : entitiesInside)
		{
			if (!entity || entity.IsDeleted()) continue;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character)
				continue;
				
			character.Notify(message, "CONTROL ZONE", 5, RL_NotificationType.WARNING);
		}
	}
	
	string GetGangName(int gangId)
	{
		if (gangId == -1)
			return "Unknown";
		
		if (m_gangNameCache && m_gangNameCache.Contains(gangId.ToString()))
			return m_gangNameCache.Get(gangId.ToString());
		
		if (Replication.IsServer())
		{
			FetchGangName(gangId);
		}
		
		return string.Format("Gang %1", gangId);
	}
	
	protected void FetchGangName(int gangId)
	{
		RL_GangDbHelper gangDbHelper = RL_GangDbHelper.GetInstance();
		
		gangDbHelper.GetGang(gangId, this, "OnGangNameFetched");
	}
	
	void OnGangNameFetched(bool success, string results)
	{
		Print("[RL_ControlZoneEntity] OnGangNameFetched");
		if (!success)
		{
			Print(string.Format("[RL_ControlZoneEntity] Failed to fetch gang name"));
			return;
		}
		
		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(results)) return;
		
		RL_GangData gangData = new RL_GangData();
		loadContext.ReadValue("data", gangData);
		
		if (gangData && gangData.GetGangId() > 0)
		{
			if (!m_gangNameCache)
				m_gangNameCache = new map<string, string>();
			
			string gangIdStr = gangData.GetGangId().ToString();
			string gangName = gangData.GetName();
			m_gangNameCache.Set(gangIdStr, gangName);
			
			// Update replicated gang names
			if (m_iCapturingGangId == gangData.GetGangId())
			{
				m_sCapturingGangName = gangName;
			}
			if (m_iControllingGangId == gangData.GetGangId())
			{
				m_sControllingGangName = gangName;
			}
			
			if (m_bPendingCaptureNotification && m_bCaptureInProgress && m_iCapturingGangId == gangData.GetGangId())
			{
				NotifyPlayersInZone(string.Format("%1 started capturing %2", gangName, m_sZoneName));
				Print(string.Format("[RL_ControlZoneEntity] Gang %1 (%2) started capturing zone %3", gangData.GetGangId(), gangName, m_sZoneName));
				m_bPendingCaptureNotification = false;
			}
			
			Replication.BumpMe();
			UpdateMapMarker();
		}
	}
	
	protected void CreateMapMarker()
	{
		if (!m_ownerEntity)
			return;
			
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		m_ownerEntity.GetTransform(spawnParams.Transform);
		
		GenericEntity markerEntity = GenericEntity.Cast(RL_Utils.SpawnEntityPrefab(Resource.Load("{E595423ADC263333}Prefabs/World/Locations/Common/RL_MapMarker.et"), spawnParams));
		if (!markerEntity)
			return;
			
		m_mapMarker = RL_Comp<RL_MapMarker>.Find(markerEntity);
		if (!m_mapMarker)
		{
			delete markerEntity;
			return;
		}
		
		float sphereRadius = GetSphereRadius();
		
		Color markerColor = new Color(0.2, 0.4, 0.8, 0.4); // Blue for neutral
		m_mapMarker.SetMarkerProperties(GetMarkerText(), "CIRCLE_MARKER", markerColor);
		m_mapMarker.SetTextColorOverride(new Color(0.1, 0.2, 0.6, 1.0));
		
		m_mapMarker.SetUseControlZoneLayout(true);
		m_mapMarker.SetRadius(Math.Round(sphereRadius));
	}
	
	protected void UpdateMapMarker()
	{
		if (!m_mapMarker)
			return;
			
		string text = GetMarkerText();
		
		Color markerColor;
		Color textColor;
		if (m_bCaptureInProgress)
		{
			markerColor = new Color(1.0, 0.5, 0.0, 0.45); // Orange for capturing
			textColor = new Color(0.8, 0.3, 0.0, 1.0); // Dark orange text
		}
		else if (m_iControllingGangId != -1)
		{
			markerColor = new Color(1.0, 0.0, 0.0, 0.45); // Red for controlled
			textColor = new Color(0.8, 0.0, 0.0, 1.0); // Dark red text
		}
		else
		{
			markerColor = new Color(0.2, 0.4, 0.8, 0.4); // Blue for neutral
			textColor = new Color(0.1, 0.2, 0.6, 1.0); // Dark blue text
		}
		
		m_mapMarker.SetMarkerProperties(text, "CIRCLE_MARKER", markerColor);
		m_mapMarker.SetTextColorOverride(textColor);
		m_mapMarker.SetText(text);
	}
	
	protected string GetMarkerText()
	{
		if (m_bCaptureInProgress)
		{
			string formattedTime = RL_Utils.FormatTimeDisplay(m_iRemainingCaptureTime);
			
			if (m_iCapturingGangId == POLICE_UNCAP_ID)
				return string.Format("%1: Police neutralizing: %2", m_sZoneName, formattedTime);
			
			string gangName = m_sCapturingGangName;
			if (gangName.IsEmpty())
				gangName = string.Format("Gang %1", m_iCapturingGangId);
			
			return string.Format("%1: %2 capturing: %3", m_sZoneName, gangName, formattedTime);
		}
		else if (m_iControllingGangId != -1)
		{
			string gangName = m_sControllingGangName;
			if (gangName.IsEmpty())
				gangName = string.Format("Gang %1", m_iControllingGangId);
			
			return string.Format("%1: controlled by %2", m_sZoneName, gangName);
		}
		else
		{
			return string.Format("%1: neutral", m_sZoneName);
		}
	}
	
	bool CanStartCapture(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted())
			return false;
			
		if (m_bCaptureInProgress)
			return false;
		
		if (character.IsPolice())
			return m_iControllingGangId != -1;
			
		int gangId = character.GetGangId();
		if (gangId == -1)
			return false; // Not in a gang
			
		if (m_iControllingGangId == gangId)
			return false; // Already controlled by this gang
			
		return true;
	}
	
	protected void LoadControlZoneState()
	{
		if (!Replication.IsServer())
			return;
			
		RL_ControlZoneDbHelper dbHelper = RL_ControlZoneDbHelper.GetInstance();
		string zoneIdStr = m_iZoneId.ToString();
		dbHelper.GetControlZone(zoneIdStr, this, "OnControlZoneLoaded");
	}
	
	void OnControlZoneLoaded(bool success, string results)
	{
		if (!success)
		{
			return;
		}
		
		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(results)) return;
		
		int gangIdControlling = -1;
		loadContext.ReadValue("gangIdControlling", gangIdControlling);
		
		if (gangIdControlling != -1)
		{
			m_iControllingGangId = gangIdControlling;
			m_sControllingGangName = string.Format("Gang %1", gangIdControlling);
			
			FetchGangName(m_iControllingGangId);
		}
		else
		{
			m_iControllingGangId = -1;
			m_sControllingGangName = "";
		}
		
		Replication.BumpMe();
		UpdateMapMarker();
	}
	
	protected void SaveControlZoneState()
	{
		if (!Replication.IsServer())
			return;
			
		string zoneIdStr = m_iZoneId.ToString();
		int gangIdToSave;
		if (m_iControllingGangId == -1)
		{
			gangIdToSave = -1;
		}
		else
		{
			gangIdToSave = m_iControllingGangId;
		}
		RL_ControlZoneDbHelper dbHelper = RL_ControlZoneDbHelper.GetInstance();
		dbHelper.UpsertControlZone(zoneIdStr, m_sZoneName, gangIdToSave, this, "OnControlZoneSaved");
	}
	
	void OnControlZoneSaved(bool success, string results)
	{
		if (success)
		{
			Print(string.Format("[RL_ControlZoneEntity] Successfully saved control zone %1 to database", m_iZoneId));
		}
		else
		{
			Print(string.Format("[RL_ControlZoneEntity] Failed to save control zone %1 to database", m_iZoneId));
		}
	}
}
