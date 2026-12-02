[EntityEditorProps(category: "GameScripted/Components", description: "Bank door component")]
class SCR_BankDoorComponentClass : ScriptComponentClass
{
	[Attribute("", UIWidgets.EditBox, "Bank Name (displayed on map marker). The building's RL_MajorCrimeComponent Site Name wins when set")]
	string m_sBankName;
	
	[Attribute("120", UIWidgets.EditBox, "Succesful mini game disarm alarm delay (Seconds)")]
	int m_disarmAlarmDelay;
	
	[Attribute("", UIWidgets.ResourceNamePicker, "Heist Drill Prefab to spawn", params: "et")]
	ResourceName m_HeistDrillPrefab;
	
	[Attribute("", UIWidgets.Auto, "Drill Spawn Location")]
	ref PointInfo m_DrillSpawnLocation;

	[Attribute("1", UIWidgets.ComboBox, "Major crime this vault door starts. The building's RL_MajorCrimeComponent Crime Type wins when set", enums: ParamEnumArray.FromEnum(RL_MajorCrimeType))]
	RL_MajorCrimeType m_eMajorCrimeType;
}

class SCR_BankDoorComponent : ScriptComponent
{	
	protected static const int UPDATE_INTERVAL_MS = 10000;
	protected static const int DEFAULT_ALARM_DELAY = 100;
	protected static const string DEFAULT_BANK_NAME = "Bank";
	protected static const string ROBBERY_MARKER_PATH = "{DF3550E63EBBE99E}Prefabs/World/Locations/Common/RL_MapMarker_Robbery.et";
	protected static const int MARKER_DURATION = 1200000;
	
	[RplProp()]
	bool m_alarmDisabled = false;
	
	[RplProp()]
	bool m_isOpen = false;
	
	[RplProp(onRplName: "OnAlarmStateRpl")]
	bool m_alarmTriggered = false;
	
	[RplProp()]
	protected int m_alarmScheduledTime = 0;
	
	[RplProp()]
	protected bool m_bHeistInProgress = false;
	
	[RplProp()]
	protected bool m_bHeistFailed = false;

	protected bool m_timerActive = false;
	protected AudioHandle m_AlarmSoundHandle = AudioHandle.Invalid;
	protected IEntity m_bankRobberyMarker;
	protected IEntity m_spawnedDrill;
	protected RL_HeistMaintenanceComponent m_DrillComponent;
	protected RL_HeistTargetComponent m_HeistTarget;
	protected SCR_BankDoorComponentClass m_cachedSettings;
	//! Site settings on the building root (on/off, names, texts, requirements, loot)
	protected RL_MajorCrimeComponent m_MajorCrime;
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		GetGame().GetCallqueue().CallLater(RegisterDelayed, 100, false);
	}
	
	void RegisterDelayed()
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted())
		{
			Print("[BankDoorComponent] RegisterDelayed - No owner");
			return;
		}
		IEntity eOwnerRoot = eOwner.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted())
		{
			Print("[BankDoorComponent] RegisterDelayed - No root parent");
			return;
		}

		m_MajorCrime = RL_Comp<RL_MajorCrimeComponent>.Find(eOwnerRoot);
		if (m_MajorCrime)
			m_MajorCrime.RegisterVaultDoor(this);
		else
			Print("[BankDoorComponent] RegisterDelayed - No RL_MajorCrimeComponent on the building at " + eOwnerRoot.GetOrigin());
		
		m_HeistTarget = RL_Comp<RL_HeistTargetComponent>.Find(eOwner);
		if (m_HeistTarget)
		{
			m_HeistTarget.m_OnTargetUnlocked.Insert(OnHeistTargetUnlocked);
			Print("[BankDoorComponent] Subscribed to HeistTarget unlock event");
		}
	}
	
	protected SCR_BankDoorComponentClass GetSettings()
	{
		if (!GetOwner()) return null;

		if (!m_cachedSettings)
			m_cachedSettings = SCR_BankDoorComponentClass.Cast(GetComponentData(GetOwner()));
		return m_cachedSettings;
	}
	
	protected int GetCurrentTime()
	{
		return System.GetUnixTime();
	}
		
	//! Site settings on the building, null when the door is not inside a major crime building
	RL_MajorCrimeComponent GetMajorCrime()
	{
		return m_MajorCrime;
	}

	//! Site name: the building's RL_MajorCrimeComponent, else this door's Bank Name
	string GetBankName()
	{
		if (m_MajorCrime)
		{
			string siteName = m_MajorCrime.GetSiteName();
			if (!siteName.IsEmpty())
				return siteName;
		}

		SCR_BankDoorComponentClass settings = GetSettings();
		if (settings && !settings.m_sBankName.IsEmpty())
			return settings.m_sBankName;
		return DEFAULT_BANK_NAME;
	}

	//! Major crime this door starts: the building's RL_MajorCrimeComponent, else this door's setting, else bank robbery
	RL_MajorCrimeType GetMajorCrimeType()
	{
		if (m_MajorCrime && m_MajorCrime.GetCrimeType() != RL_MajorCrimeType.NONE)
			return m_MajorCrime.GetCrimeType();

		SCR_BankDoorComponentClass settings = GetSettings();
		if (settings && settings.m_eMajorCrimeType != RL_MajorCrimeType.NONE)
			return settings.m_eMajorCrimeType;
		return RL_MajorCrimeType.BANK_ROBBERY;
	}

	//! False when the building's RL_MajorCrimeComponent has the site switched off
	bool IsMajorCrimeEnabled()
	{
		return !m_MajorCrime || m_MajorCrime.IsEnabled();
	}

	string GetDisabledText()
	{
		if (m_MajorCrime)
			return m_MajorCrime.GetDisabledText();
		return "This vault cannot be robbed right now";
	}

	int GetMinPolice()
	{
		if (m_MajorCrime)
			return m_MajorCrime.GetMinPolice();
		return RL_MajorCrimeComponent.DEFAULT_MIN_POLICE;
	}

	//! Empty when no item is needed to start
	ResourceName GetRequiredItem()
	{
		if (m_MajorCrime)
			return m_MajorCrime.GetRequiredItem();
		return RL_MajorCrimeComponent.GetDefaultRequiredItem();
	}

	string GetRequiredItemText()
	{
		if (m_MajorCrime)
			return m_MajorCrime.GetRequiredItemText();
		return "You need a Vault Drill";
	}

	//! Crime name on the report form, dispatch and logs
	string GetCrimeName()
	{
		if (m_MajorCrime)
		{
			string crimeName = m_MajorCrime.GetCrimeNameText();
			if (!crimeName.IsEmpty())
				return RL_MajorCrimeComponent.FillSiteName(crimeName, GetBankName());
		}

		return RL_MajorCrimeManagerComponent.GetCrimeTypeName(GetMajorCrimeType());
	}

	string GetAlarmText()
	{
		string text;
		if (m_MajorCrime)
			text = m_MajorCrime.GetAlarmText();

		if (text.IsEmpty())
		{
			RL_MajorCrimeType crimeType = GetMajorCrimeType();
			if (crimeType == RL_MajorCrimeType.CAPITOL_HEIST || crimeType == RL_MajorCrimeType.FORT_KNOX_HEIST)
				text = "VAULT ALARM TRIGGERED at {name}";
			else
				text = "BANK ALARM TRIGGERED at {name}";
		}

		return RL_MajorCrimeComponent.FillSiteName(text, GetBankName());
	}

	string GetMarkerText()
	{
		string text;
		if (m_MajorCrime)
			text = m_MajorCrime.GetMarkerText();

		if (text.IsEmpty())
		{
			RL_MajorCrimeType crimeType = GetMajorCrimeType();
			if (crimeType == RL_MajorCrimeType.CAPITOL_HEIST)
				text = "CAPITOL HEIST IN PROGRESS - {name}";
			else if (crimeType == RL_MajorCrimeType.FORT_KNOX_HEIST)
				text = "FORT KNOX HEIST IN PROGRESS - {name}";
			else
				text = "BANK ROBBERY IN PROGRESS - {name}";
		}

		return RL_MajorCrimeComponent.FillSiteName(text, GetBankName());
	}

	//! Empty = the crime type's headline (RL_MajorCrimeManagerComponent.GetBreakingNewsHeadline)
	string GetBreakingNews()
	{
		if (!m_MajorCrime)
			return string.Empty;

		return RL_MajorCrimeComponent.FillSiteName(m_MajorCrime.GetBreakingNewsText(), GetBankName());
	}

	IEntity SpawnHeistDrill(IEntity userEntity)
	{
		if (!Replication.IsServer()) return null;
		
		if (m_spawnedDrill || m_bHeistInProgress || m_isOpen)
			return null;
		
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		
		SCR_BankDoorComponentClass settings = GetSettings();
		if (!settings || !settings.m_DrillSpawnLocation || settings.m_HeistDrillPrefab == "")
			return null;
		
		settings.m_DrillSpawnLocation.Init(eOwner);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		settings.m_DrillSpawnLocation.GetModelTransform(spawnParams.Transform);
		spawnParams.Transform[3] = eOwner.CoordToParent(spawnParams.Transform[3]);
		spawnParams.Transform[0] = eOwner.VectorToParent(spawnParams.Transform[0]);
		spawnParams.Transform[1] = eOwner.VectorToParent(spawnParams.Transform[1]);
		spawnParams.Transform[2] = eOwner.VectorToParent(spawnParams.Transform[2]);
		
		Resource drillPrefab = Resource.Load(settings.m_HeistDrillPrefab);
		if (!drillPrefab)
			return null;
		
		m_spawnedDrill = RL_Utils.SpawnEntityPrefab(drillPrefab, spawnParams);
		if (!m_spawnedDrill) return null;
		
		eOwner.AddChild(m_spawnedDrill, -1, EAddChildFlags.NONE);
		
		//if (m_spawnedDrill.GetPhysics())
		//	m_spawnedDrill.GetPhysics().SetActive(true);
		
		m_DrillComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(m_spawnedDrill);
		if (m_DrillComponent)
		{
			m_DrillComponent.m_OnHeistComplete.Insert(OnDrillComplete);
			m_DrillComponent.m_OnHeistFailed.Insert(OnDrillFailed);
			m_DrillComponent.m_OnStateChanged.Insert(OnDrillStateChanged);
		}
		
		m_bHeistInProgress = true;
		Replication.BumpMe();
		
		Print("[BankDoorComponent] Spawned heist drill");
		return m_spawnedDrill;
	}
	
	IEntity GetSpawnedDrill()
	{
		return m_spawnedDrill;
	}
	
	RL_HeistMaintenanceComponent GetDrillComponent()
	{
		return m_DrillComponent;
	}
	
	protected void OnDrillStateChanged(RL_HeistItemComponent heistItem, RL_HeistItemState oldState, RL_HeistItemState newState)
	{
		if (oldState == RL_HeistItemState.IDLE && newState == RL_HeistItemState.IN_PROGRESS)
		{
			OnDrillStarted();
		}
	}
	
	protected void OnDrillStarted()
	{
		if (!Replication.IsServer())
			return;
		
		SCR_BankDoorComponentClass settings = GetSettings();
		
		if (m_alarmDisabled)
		{
			int alarmDelay = DEFAULT_ALARM_DELAY;
			if (settings)
				alarmDelay = settings.m_disarmAlarmDelay;
			m_alarmScheduledTime = GetCurrentTime() + alarmDelay;
			StartUpdateLoop();
		}
		else
		{
			TriggerAlarm();
		}
		
		Replication.BumpMe();
	}
	
	protected void OnDrillComplete(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		Print("[BankDoorComponent] Drill completed");
		if (!m_HeistTarget)
		{
			OpenDoor();
		}
	}
	
	protected void OnDrillFailed(RL_HeistItemComponent heistItem, IEntity userEntity, string reason)
	{
		Print("[BankDoorComponent] Drill failed: " + reason);
		CleanupDrill();
		m_bHeistFailed = true;
		Replication.BumpMe();
	}
	
	protected void OnHeistTargetUnlocked(RL_HeistTargetComponent target, IEntity userEntity)
	{
		Print("[BankDoorComponent] HeistTarget unlocked - opening door");
		OpenDoor();
	}
	
	void OpenDoor()
	{
		if (!Replication.IsServer() || m_isOpen)
			return;
		
		m_isOpen = true;
		m_bHeistInProgress = false;
		CleanupDrill();
		CheckIfTimerStillNeeded();
		Replication.BumpMe();
	}
		
	protected void CleanupDrill()
	{
		if (m_DrillComponent)
		{
			m_DrillComponent.m_OnHeistComplete.Remove(OnDrillComplete);
			m_DrillComponent.m_OnHeistFailed.Remove(OnDrillFailed);
			m_DrillComponent.m_OnStateChanged.Remove(OnDrillStateChanged);
			m_DrillComponent = null;
		}
		
		if (m_spawnedDrill)
		{
			Print("[BankDoorComponent] CleanupDrill");
			SCR_EntityHelper.DeleteEntityAndChildren(m_spawnedDrill);
			m_spawnedDrill = null;
		}
	}
	
	protected void StartUpdateLoop()
	{
		if (!m_timerActive)
		{
			m_timerActive = true;
			GetGame().GetCallqueue().CallLater(UpdateProgress, UPDATE_INTERVAL_MS);
		}
	}
	
	protected void UpdateProgress()
	{
		if (!Replication.IsServer())
			return;
		
		int currentTime = GetCurrentTime();
		bool needsUpdate = false;
		
		if (m_alarmScheduledTime > 0 && !m_alarmTriggered)
		{
			if (currentTime >= m_alarmScheduledTime)
			{
				m_alarmScheduledTime = 0;
				TriggerAlarm();
				needsUpdate = true;
			}
		}
		
		if (needsUpdate)
		{
			Replication.BumpMe();
		}
		
		if (m_timerActive)
		{
			GetGame().GetCallqueue().CallLater(UpdateProgress, UPDATE_INTERVAL_MS);
		}
	}
	
	protected void CheckIfTimerStillNeeded()
	{
		bool stillNeeded = (m_alarmScheduledTime > 0 && !m_alarmTriggered);
		
		if (!stillNeeded && m_timerActive)
		{
			m_timerActive = false;
			GetGame().GetCallqueue().Remove(UpdateProgress);
		}
	}
	
	protected void TriggerAlarm()
	{
		if (m_alarmTriggered)
			return;
			
		m_alarmTriggered = true;
		m_alarmScheduledTime = 0;
		
		UpdateAlarmSound();
		AlertAllPolice();
		
		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager)
		{
			majorCrimeManager.StartMajorCrime(GetMajorCrimeType(), 0, GetBreakingNews(), GetBankName());
		}
		
		CheckIfTimerStillNeeded();
		Replication.BumpMe();
	}
	
	protected void UpdateAlarmSound()
	{
		if (System.IsConsoleApp()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		SoundComponent soundComp = SoundComponent.Cast(owner.FindComponent(SoundComponent));
		if (!soundComp) return;
		
		if (m_alarmTriggered)
		{
			if (m_AlarmSoundHandle == AudioHandle.Invalid)
				m_AlarmSoundHandle = soundComp.SoundEvent("SOUND_BANKALARM");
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
	
	protected void OnAlarmStateRpl()
	{
		UpdateAlarmSound();
	}

	
	void SetAlarmDisabled(bool value)
	{
		if (!Replication.IsServer())
			return;
			
		m_alarmDisabled = value;
		Replication.BumpMe();
	}
	
	void Reset()
	{
		if (!Replication.IsServer())
			return;
	
		DeleteBankRobberyMarker();
		
		// Cancel any active timers
		m_timerActive = false;
		GetGame().GetCallqueue().Remove(UpdateProgress);
		
		// Reset all variables
		m_alarmDisabled = false;
		m_isOpen = false;
		m_alarmTriggered = false;
		m_alarmScheduledTime = 0;
		m_bHeistInProgress = false;
		m_bHeistFailed = false;
		
		UpdateAlarmSound();
		CleanupDrill();
		
		if (m_HeistTarget)
			m_HeistTarget.Reset();

		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return;
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager)
			majorCrimeManager.EndMajorCrime(GetMajorCrimeType());
		
		// Refill the building's loot points
		if (m_MajorCrime)
			m_MajorCrime.ResetLoot();

		Replication.BumpMe();
	}
	
	bool IsDrilling()
	{
		if (m_DrillComponent)
			return m_DrillComponent.IsInProgress();
		return false;
	}
	
	bool IsOpen()
	{
		return m_isOpen;
	}
	
	bool IsAlarmTriggered()
	{
		return m_alarmTriggered;
	}
	
	bool IsHeistInProgress()
	{
		return m_bHeistInProgress;
	}
	
	bool IsHeistFailed()
	{
		return m_bHeistFailed;
	}
	
	bool CanDoorBeOpened()
	{
		return m_isOpen;
	}
	
	string GetDrillStatusText()
	{
		if (m_DrillComponent)
			return m_DrillComponent.GetStatusText();
		
		if (m_isOpen)
			return "Door Open";
		
		if (m_bHeistFailed)
			return "Drill Destroyed";
		
		return "Start Drill";
	}
	
	int GetDrillTimeRemaining()
	{
		if (m_DrillComponent)
			return m_DrillComponent.GetTimeRemaining();
		return 0;
	}
	
	void AlertAllPolice()
	{
		IEntity eOwner = GetOwner();
		if (!Replication.IsServer() || !eOwner || eOwner.IsDeleted())
			return;
		
		CreateBankRobberyMarker();
		int markerRplId = RL_MapUtils.GetMarkerRplId(m_bankRobberyMarker);
		int autoResolveSeconds = MARKER_DURATION / 1000;
		RL_Utils.NotifyAllPolice(GetAlarmText(), GetCrimeName(), "Robbery", eOwner.GetOrigin(), -1, "", autoResolveSeconds, markerRplId);
	}
	
	void CreateBankRobberyMarker()
	{
		IEntity eOwner = GetOwner();
		if (!Replication.IsServer() || !eOwner || eOwner.IsDeleted() || !eOwner.GetOrigin())
			return;
		
		DeleteBankRobberyMarker();

		m_bankRobberyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
			eOwner.GetOrigin(),
			ROBBERY_MARKER_PATH,
			GetMarkerText(),
			MARKER_DURATION
		);
	}
	
	void DeleteBankRobberyMarker()
	{
		if (m_bankRobberyMarker)
		{
			RL_MapUtils.DeleteMarkerEntity(m_bankRobberyMarker);
			m_bankRobberyMarker = null;
		}
	}
	
	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		writer.WriteBool(m_alarmDisabled);
		writer.WriteBool(m_isOpen);
		writer.WriteBool(m_alarmTriggered);
		writer.WriteInt(m_alarmScheduledTime);
		writer.WriteBool(m_bHeistInProgress);
		writer.WriteBool(m_bHeistFailed);
		return result;
	}
	
	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		reader.ReadBool(m_alarmDisabled);
		reader.ReadBool(m_isOpen);
		reader.ReadBool(m_alarmTriggered);
		reader.ReadInt(m_alarmScheduledTime);
		reader.ReadBool(m_bHeistInProgress);
		reader.ReadBool(m_bHeistFailed);
		UpdateLocalState();
		return result;
	}
	
	protected void UpdateLocalState()
	{
		GetGame().GetCallqueue().CallLater(UpdateAlarmSound, 1000, false);
	}

	override void OnDelete(IEntity owner)
	{
		DeleteBankRobberyMarker();
		CleanupDrill();
		if (m_timerActive)
		{
			GetGame().GetCallqueue().Remove(UpdateProgress);
		}
		
		if (m_HeistTarget)
		{
			m_HeistTarget.m_OnTargetUnlocked.Remove(OnHeistTargetUnlocked);
		}
	}
}
