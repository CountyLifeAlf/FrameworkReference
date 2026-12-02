[ComponentEditorProps(category: "RL/Prison", description: "Prison Hack Component - manages prison security hack via heist tool")]
class RL_PrisonHackComponentClass : ScriptComponentClass
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Hack tool prefab to spawn", params: "et")]
	ResourceName m_HeistHackPrefab;
	
	[Attribute("", UIWidgets.Auto, "Hack tool spawn location")]
	ref PointInfo m_HackSpawnLocation;
}

class RL_PrisonHackComponent : ScriptComponent
{
	protected static const string ROBBERY_MARKER_PREFAB = "{DF3550E63EBBE99E}Prefabs/World/Locations/Common/RL_MapMarker_Robbery.et";
	protected static const int MARKER_DURATION_MS = 1200000;
	protected static const int DISPATCH_EXPIRE_SECONDS = 1200;
	protected static const int MIN_POLICE_REQUIRED = 12;
	
	[RplProp(onRplName: "OnAlarmSoundRpl")]
	protected bool m_bAlarmSoundActive = false;
	
	[RplProp()]
	protected bool m_bHackInProgress = false;
	
	[RplProp()]
	protected bool m_bHackFailed = false;
	
	protected AudioHandle m_AlarmSoundHandle = AudioHandle.Invalid;
	protected IEntity m_spawnedHackTool;
	protected RL_HeistMaintenanceComponent m_HackToolComponent;
	protected RL_PrisonHackComponentClass m_cachedSettings;
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		GetGame().GetCallqueue().CallLater(DelayedInit, 100, false);
	}
	
	protected void DelayedInit()
	{
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager)
			manager.RegisterHackComponent(this);
		
		GetGame().GetCallqueue().CallLater(UpdateAlarmSound, 1000, false);
	}
	
	protected RL_PrisonHackComponentClass GetSettings()
	{
		if (!GetOwner()) return null;
		if (!m_cachedSettings)
			m_cachedSettings = RL_PrisonHackComponentClass.Cast(GetComponentData(GetOwner()));
		return m_cachedSettings;
	}
	
	protected void OnAlarmSoundRpl()
	{
		GetGame().GetCallqueue().CallLater(UpdateAlarmSound, 500, false);
	}
	
	bool CanStartHack(IEntity user, out string reason)
	{
		if (!user)
		{
			reason = "Invalid user";
			return false;
		}
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			reason = "Invalid character";
			return false;
		}
		
		if (character.IsPolice())
		{
			reason = "Police cannot hack";
			return false;
		}
		
		if (m_bHackInProgress)
		{
			reason = "Hack already in progress";
			return false;
		}
		
		if (m_bHackFailed)
		{
			reason = "Hack tool destroyed";
			return false;
		}
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager && manager.IsPrisonBreakActive())
		{
			reason = "Prison break already active";
			return false;
		}
		
		if (!RL_Utils.IsDevServer())
		{
			BaseGameMode gameMode = GetGame().GetGameMode();
			RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
			if (majorCrimeManager && !majorCrimeManager.CanStartMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_HACK, reason))
				return false;
		}
		
		if (!RL_Utils.IsDevServer())
		{
			int policeCount = RL_Utils.GetPoliceOnlineCount();
			if (policeCount < MIN_POLICE_REQUIRED)
			{
				reason = string.Format("Need %1 police online (%2 online)", MIN_POLICE_REQUIRED, policeCount);
				return false;
			}
		}
		
		return true;
	}
	
	//! Returns true if the hack started. report is the initiator's major crime report (null if none).
	bool ServerStartHack(IEntity userEntity, RL_MajorCrimeReport report = null)
	{
		if (!Replication.IsServer()) return false;
		if (!userEntity) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(userEntity);
		if (!character || character.IsDeleted()) return false;

		string reason;
		if (!CanStartHack(character, reason))
		{
			character.Notify(reason, "PRISON", 5, RL_NotificationType.WARNING);
			return false;
		}

		IEntity hackToolEntity = SpawnHackTool(userEntity);
		if (!hackToolEntity)
		{
			character.Notify("Failed to spawn hack tool", "PRISON", 5, RL_NotificationType.WARNING);
			return false;
		}

		RL_HeistMaintenanceComponent hackComp = RL_Comp<RL_HeistMaintenanceComponent>.Find(hackToolEntity);
		if (!hackComp)
		{
			CleanupHackTool();
			character.Notify("Hack tool prefab is invalid", "PRISON", 5, RL_NotificationType.WARNING);
			return false;
		}

		string startReason;
		if (!hackComp.CanStartOperation(userEntity, startReason))
		{
			CleanupHackTool();
			character.Notify(startReason, "PRISON", 5, RL_NotificationType.WARNING);
			return false;
		}

		if (!hackComp.StartOperation(userEntity))
		{
			CleanupHackTool();
			character.Notify("Failed to start hack tool", "PRISON", 5, RL_NotificationType.WARNING);
			return false;
		}
		
		m_bHackInProgress = true;
		Replication.BumpMe();
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (!manager || !manager.IsWithinDispatchWindow())
		{
			TriggerAlarm(GetOwner());
			TriggerDispatch(GetOwner());
		}
		
		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager)
			majorCrimeManager.StartMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_HACK);
		
		character.Notify("Hack initiated! Breaching security systems...", "PRISON", 5, RL_NotificationType.SUCCESS);
		
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Start");
		jsonData.WriteValue("crime", "Prison Hack");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		if (report)
			report.WriteLog(jsonData);
		characterHelper.PlayerLog(character.GetCharacterId(), "MajorAction", jsonData.SaveToString());
		return true;
	}
	
	protected IEntity SpawnHackTool(IEntity userEntity)
	{
		if (!Replication.IsServer()) return null;
		if (m_spawnedHackTool || m_bHackInProgress) return null;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return null;
		
		RL_PrisonHackComponentClass settings = GetSettings();
		if (!settings || settings.m_HeistHackPrefab == "")
			return null;
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		
		if (settings.m_HackSpawnLocation)
		{
			settings.m_HackSpawnLocation.Init(owner);
			settings.m_HackSpawnLocation.GetModelTransform(spawnParams.Transform);
			spawnParams.Transform[3] = owner.CoordToParent(spawnParams.Transform[3]);
			spawnParams.Transform[0] = owner.VectorToParent(spawnParams.Transform[0]);
			spawnParams.Transform[1] = owner.VectorToParent(spawnParams.Transform[1]);
			spawnParams.Transform[2] = owner.VectorToParent(spawnParams.Transform[2]);
		}
		else
		{
			owner.GetTransform(spawnParams.Transform);
		}
		
		Resource hackPrefab = Resource.Load(settings.m_HeistHackPrefab);
		if (!hackPrefab) return null;
		
		m_spawnedHackTool = RL_Utils.SpawnEntityPrefab(hackPrefab, spawnParams);
		if (!m_spawnedHackTool) return null;
		
		owner.AddChild(m_spawnedHackTool, -1, EAddChildFlags.NONE);
		
		m_HackToolComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(m_spawnedHackTool);
		if (m_HackToolComponent)
		{
			m_HackToolComponent.m_OnHeistComplete.Insert(OnHackToolComplete);
			m_HackToolComponent.m_OnHeistFailed.Insert(OnHackToolFailed);
		}
		
		return m_spawnedHackTool;
	}
	
	protected void OnHackToolComplete(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager)
			manager.TriggerPrisonBreak();
		
		CleanupHackTool();
		m_bHackInProgress = false;
		Replication.BumpMe();
	}
	
	protected void OnHackToolFailed(RL_HeistItemComponent heistItem, IEntity userEntity, string reason)
	{
		if (!Replication.IsServer()) return;
		
		CleanupHackTool();
		m_bHackInProgress = false;
		m_bHackFailed = true;
		Replication.BumpMe();
	}
	
	protected void CleanupHackTool()
	{
		if (m_HackToolComponent)
		{
			m_HackToolComponent.m_OnHeistComplete.Remove(OnHackToolComplete);
			m_HackToolComponent.m_OnHeistFailed.Remove(OnHackToolFailed);
			m_HackToolComponent = null;
		}
		
		if (m_spawnedHackTool)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_spawnedHackTool);
			m_spawnedHackTool = null;
		}
	}
	
	void Reset()
	{
		if (!Replication.IsServer()) return;
		
		CleanupHackTool();
		m_bHackInProgress = false;
		m_bHackFailed = false;
		StopAlarmSound();
		Replication.BumpMe();
	}
	
	protected void TriggerAlarm(IEntity ownerEntity)
	{
		if (!ownerEntity || !Replication.IsServer()) return;
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager)
			manager.SetAlarmActive(true);
		
		m_bAlarmSoundActive = true;
		Replication.BumpMe();
		UpdateAlarmSound();
	}
	
	void StopAlarmSound()
	{
		if (!Replication.IsServer()) return;
		m_bAlarmSoundActive = false;
		Replication.BumpMe();
		UpdateAlarmSound();
	}
	
	protected void UpdateAlarmSound()
	{
		if (System.IsConsoleApp()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		SoundComponent soundComp = SoundComponent.Cast(owner.FindComponent(SoundComponent));
		if (!soundComp) return;
		
		if (m_bAlarmSoundActive)
		{
			if (m_AlarmSoundHandle == AudioHandle.Invalid)
				m_AlarmSoundHandle = soundComp.SoundEvent("SOUND_PRISON");
		}
		else
		{
			if (m_AlarmSoundHandle != AudioHandle.Invalid)
			{
				soundComp.Terminate(m_AlarmSoundHandle);
				m_AlarmSoundHandle = AudioHandle.Invalid;
			}
		}
	}
	
	protected void TriggerDispatch(IEntity ownerEntity)
	{
		if (!Replication.IsServer() || !ownerEntity) return;
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		
		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(
			ownerEntity.GetOrigin(),
			ROBBERY_MARKER_PREFAB,
			"PRISON SECURITY BREACH",
			MARKER_DURATION_MS
		);
		
		int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
		int autoResolveSeconds = MARKER_DURATION_MS / 1000;
		RL_Utils.NotifyAllPolice(
			"PRISON SECURITY BREACH",
			"PRISON",
			"PRISON",
			ownerEntity.GetOrigin(),
			-1,
			"",
			autoResolveSeconds,
			markerRplId
		);
		
		if (manager)
			manager.SetDispatchExpireTime(System.GetUnixTime() + DISPATCH_EXPIRE_SECONDS);
	}
	
	bool IsHackInProgress()
	{
		return m_bHackInProgress;
	}
	
	bool IsHackFailed()
	{
		return m_bHackFailed;
	}
	
	IEntity GetSpawnedHackTool()
	{
		return m_spawnedHackTool;
	}
	
	RL_HeistMaintenanceComponent GetHackToolComponent()
	{
		return m_HackToolComponent;
	}
	
	int GetMinPoliceRequired()
	{
		return MIN_POLICE_REQUIRED;
	}
	
	string GetHackStatusText()
	{
		if (m_HackToolComponent)
			return m_HackToolComponent.GetStatusText();
		
		if (m_bHackFailed)
			return "Hack Tool Destroyed";
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager && manager.IsPrisonBreakActive())
			return "Prison Break Active";
		
		return "Hack Prison Security";
	}
	
	void ~RL_PrisonHackComponent()
	{
		CleanupHackTool();
	}
}
