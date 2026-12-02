[EntityEditorProps(category: "GameScripted/Heist", description: "Base component for heist items")]
class RL_HeistItemComponentClass : ScriptComponentClass
{
	[Attribute("Heist Item", UIWidgets.EditBox, "Display name for this heist item")]
	string m_sHeistItemName;
	
	[Attribute("", UIWidgets.ResourceNamePicker, "Required item prefab in inventory to use this", params: "et")]
	ResourceName m_RequiredItemPrefab;
	
	[Attribute("1", UIWidgets.CheckBox, "Whether to consume the required item when used")]
	bool m_bConsumeItemOnUse;
	
	[Attribute("0", UIWidgets.ComboBox, "Type of heist item", enums: ParamEnumArray.FromEnum(RL_HeistItemType))]
	RL_HeistItemType m_eHeistItemType;
	
	[Attribute("300", UIWidgets.EditBox, "Operation duration in seconds")]
	int m_iOperationDuration;
	
	[Attribute("", UIWidgets.ResourceNamePicker, "Visual prefab to spawn during operation", params: "et")]
	ResourceName m_VisualPrefab;
	
	[Attribute("", UIWidgets.Auto, "Spawn location for the visual prefab")]
	ref PointInfo m_VisualSpawnLocation;
	
	[Attribute("", UIWidgets.Auto, "Sound configuration for operation in progress")]
	ref SCR_AudioSourceConfiguration m_OperationSoundConfig;
}

class RL_HeistItemComponent : ScriptComponent
{
	protected static const int UPDATE_INTERVAL_MS = 5000;
	
	[RplProp(onRplName: "OnStateChanged")]
	protected int m_eState = RL_HeistItemState.IDLE;
	
	[RplProp()]
	protected int m_iOperationStartTime = 0;
	
	[RplProp()]
	protected string m_sOperatorCid = "";
	
	protected int m_iAccumulatedTime = 0;
	protected int m_iLastTickTime = 0;

	protected bool m_bUpdateLoopActive = false;
	protected IEntity m_OperatorEntity;
	protected IEntity m_SpawnedVisual;
	protected AudioHandle m_AudioHandle = AudioHandle.Invalid;
	protected RL_HeistItemComponentClass m_CachedSettings;
	
	ref ScriptInvoker m_OnHeistComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnHeistFailed = new ScriptInvoker();
	ref ScriptInvoker m_OnStateChanged = new ScriptInvoker();
	
	protected RL_HeistItemComponentClass GetSettings()
	{
		if (!GetOwner()) return null;
		if (!m_CachedSettings)
			m_CachedSettings = RL_HeistItemComponentClass.Cast(GetComponentData(GetOwner()));
		return m_CachedSettings;
	}
	
	protected bool OnCanStart(IEntity userEntity, out string reason) { return true; }
	protected void OnStarted() {}
	
	// Called each update tick
	protected bool OnUpdate() { return true; }
	
	// Called before completion logic
	protected void OnCompleting() {}
	
	// Called before failure logic  
	protected void OnFailing(string reason) {}
	
	// Called during reset
	protected void OnReset() {}
	
	bool StartOperation(IEntity userEntity)
	{
		Print("[RL_HeistItemComponent] StartOperation " + userEntity);
		if (!Replication.IsServer() || !userEntity) return false;
		
		string reason;
		if (!CanStartOperation(userEntity, reason)) return false;
		
		RL_HeistItemComponentClass settings = GetSettings();
		if (settings && settings.m_bConsumeItemOnUse && settings.m_RequiredItemPrefab != "")
		{
			if (RL_InventoryUtils.RemoveAmount(userEntity, settings.m_RequiredItemPrefab, 1) < 1)
				return false;
		}
		
		m_OperatorEntity = userEntity;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(userEntity);
		if (character)
			m_sOperatorCid = character.GetCharacterId();
		
		m_iOperationStartTime = System.GetUnixTime();
		m_iAccumulatedTime = 0;
		m_iLastTickTime = m_iOperationStartTime;
		
		SpawnVisual();
		PlaySound();
		StartUpdateLoop();
		OnStarted();
		SetState(RL_HeistItemState.IN_PROGRESS);
		return true;
	}
	
	void CancelOperation(string reason = "Cancelled")
	{
		if (!Replication.IsServer() || m_eState == RL_HeistItemState.IDLE) return;
		OnFailing(reason);
		Cleanup();
		m_eState = RL_HeistItemState.FAILED;
		if (m_OnHeistFailed) m_OnHeistFailed.Invoke(this, m_OperatorEntity, reason);
		NotifyTarget(false);
		Replication.BumpMe();
	}
	
	void Reset()
	{
		if (!Replication.IsServer()) return;
		OnReset();
		Cleanup();
		m_eState = RL_HeistItemState.IDLE;
		m_iOperationStartTime = 0;
		m_sOperatorCid = "";
		m_iAccumulatedTime = 0;
		m_iLastTickTime = 0;
		m_OperatorEntity = null;
		Replication.BumpMe();
	}
	
	bool CanStartOperation(IEntity userEntity, out string reason)
	{
		if (!userEntity)
		{
			reason = "No user entity";
			return false;
		}
		
		if (m_eState != RL_HeistItemState.IDLE)
		{
			reason = "Already in progress";
			return false;
		}
		
		RL_HeistItemComponentClass settings = GetSettings();
		if (settings && settings.m_RequiredItemPrefab != "")
		{
			if (RL_InventoryUtils.GetAmount(userEntity, settings.m_RequiredItemPrefab, true) < 1)
			{
				reason = string.Format("You need a %1", settings.m_sHeistItemName);
				return false;
			}
		}
		
		return OnCanStart(userEntity, reason);
	}
	
	RL_HeistItemState GetState() { return m_eState; }
	bool IsIdle() { return m_eState == RL_HeistItemState.IDLE; }
	bool IsInProgress() { return m_eState == RL_HeistItemState.IN_PROGRESS; }
	bool IsPaused() { return m_eState == RL_HeistItemState.PAUSED; }
	bool IsCompleted() { return m_eState == RL_HeistItemState.COMPLETED; }
	string GetOperatorCid() { return m_sOperatorCid; }
	IEntity GetOperatorEntity() { return m_OperatorEntity; }
	
	int GetTimeRemaining()
	{
		if (m_iOperationStartTime == 0)
			return 0;
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int elapsedTime = currentTime - m_iOperationStartTime;
		int requiredTime = GetOperationDuration();
		return Math.Max(0, requiredTime - elapsedTime);
	}
	
	// Get accumulated active time, for pausable operations
	int GetAccumulatedTime() { return m_iAccumulatedTime; }
	
	int GetOperationDuration()
	{
		RL_HeistItemComponentClass settings = GetSettings();
		if (settings)
			return settings.m_iOperationDuration;
		return 300;
	}
	
	string GetHeistItemName()
	{
		RL_HeistItemComponentClass settings = GetSettings();
		if (settings)
			return settings.m_sHeistItemName;
		return "Heist Item";
	}
	
	RL_HeistItemType GetHeistItemType()
	{
		RL_HeistItemComponentClass settings = GetSettings();
		if (settings)
			return settings.m_eHeistItemType;
		return RL_HeistItemType.NONE;
	}
	
	string GetStatusText()
	{
		switch (m_eState)
		{
			case RL_HeistItemState.IN_PROGRESS:
				return string.Format("%1... %2", GetHeistItemName(), RL_Utils.FormatTimeDisplay(GetTimeRemaining()));
			case RL_HeistItemState.PAUSED:
				return string.Format("%1 PAUSED", GetHeistItemName());
			case RL_HeistItemState.COMPLETED:
				return "Complete";
		}
		return string.Format("Use %1", GetHeistItemName());
	}
	
	protected int GetCurrentTime() { return System.GetUnixTime(); }
	
	protected void SetState(RL_HeistItemState state)
	{
		if (m_eState == state) return;
		RL_HeistItemState oldState = m_eState;
		m_eState = state;
		if (m_OnStateChanged) m_OnStateChanged.Invoke(this, oldState, state);
		Replication.BumpMe();
	}
	
	protected void PauseOperation()
	{
		if (!Replication.IsServer() || m_eState != RL_HeistItemState.IN_PROGRESS)
			return;
		
		m_iLastTickTime = System.GetUnixTime();
		SetState(RL_HeistItemState.PAUSED);
	}
	
	protected void ResumeOperation()
	{
		if (!Replication.IsServer() || m_eState != RL_HeistItemState.PAUSED)
			return;
		
		int now = System.GetUnixTime();
		int pauseDuration = now - m_iLastTickTime;
		m_iOperationStartTime += pauseDuration;
		m_iLastTickTime = now;
		SetState(RL_HeistItemState.IN_PROGRESS);
	}
	
	protected void StartUpdateLoop()
	{
		if (!m_bUpdateLoopActive)
		{
			m_bUpdateLoopActive = true;
			GetGame().GetCallqueue().CallLater(UpdateLoop, UPDATE_INTERVAL_MS);
		}
	}
	
	protected void StopUpdateLoop()
	{
		m_bUpdateLoopActive = false;
		GetGame().GetCallqueue().Remove(UpdateLoop);
	}
	
	protected void UpdateLoop()
	{
		if (!Replication.IsServer() || !m_bUpdateLoopActive) return;
		
		int now = GetCurrentTime();
		bool shouldAccumulate = OnUpdate();
		
		if (m_eState == RL_HeistItemState.IN_PROGRESS)
		{
			if (shouldAccumulate)
			{
				m_iAccumulatedTime += (now - m_iLastTickTime);
			}
			m_iLastTickTime = now;
			int elapsedTime = now - m_iOperationStartTime;
			int requiredTime = GetOperationDuration();
			if (elapsedTime >= requiredTime)
			{
				CompleteOperation();
				return;
			}
		}
		
		if (m_bUpdateLoopActive)
			GetGame().GetCallqueue().CallLater(UpdateLoop, UPDATE_INTERVAL_MS);
	}
	
	protected void CompleteOperation()
	{
		OnCompleting();
		Cleanup();
		m_eState = RL_HeistItemState.COMPLETED;
		if (m_OnHeistComplete) m_OnHeistComplete.Invoke(this, m_OperatorEntity);
		NotifyTarget(true);
		Replication.BumpMe();
	}
	
	protected void Cleanup()
	{
		StopUpdateLoop();
		DeleteVisual();
		StopSound();
	}
	
	protected void SpawnVisual()
	{
		Print("[RL_HeistItemComponent] SpawnVisual");
		if (!Replication.IsServer() || m_SpawnedVisual)
			return;
		
		RL_HeistItemComponentClass settings = GetSettings();
		if (!settings || settings.m_VisualPrefab == "" || !settings.m_VisualSpawnLocation)
			return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		settings.m_VisualSpawnLocation.Init(owner);
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		settings.m_VisualSpawnLocation.GetModelTransform(params.Transform);
		params.Transform[3] = owner.CoordToParent(params.Transform[3]);
		
		Resource prefab = Resource.Load(settings.m_VisualPrefab);
		if (!prefab) return;
		
		m_SpawnedVisual = RL_Utils.SpawnEntityPrefab(prefab, params);
		if (m_SpawnedVisual)
			owner.AddChild(m_SpawnedVisual, -1, EAddChildFlags.NONE);
	}
	
	protected void DeleteVisual()
	{
		if (m_SpawnedVisual)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_SpawnedVisual);
			m_SpawnedVisual = null;
		}
	}
	
	protected void PlaySound()
	{
		RL_HeistItemComponentClass settings = GetSettings();
		if (!settings || !settings.m_OperationSoundConfig || !settings.m_OperationSoundConfig.IsValid())
			return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		SCR_AudioSource src = RL_Utils.PlaySoundConfig(settings.m_OperationSoundConfig, owner.GetOrigin(), owner);
		if (src)
			m_AudioHandle = src.m_AudioHandle;
	}
	
	protected void StopSound()
	{
		if (m_AudioHandle != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSound(m_AudioHandle);
			m_AudioHandle = AudioHandle.Invalid;
		}
	}
	
	protected void NotifyTarget(bool success)
	{
		RL_HeistTargetComponent target = RL_Comp<RL_HeistTargetComponent>.Find(GetOwner());
		if (!target && GetOwner() && GetOwner().GetParent())
			target = RL_Comp<RL_HeistTargetComponent>.Find(GetOwner().GetParent());
		
		if (target)
		{
			if (success)
				target.OnHeistItemCompleted(this, m_OperatorEntity);
			else
				target.OnHeistItemFailed(this, m_OperatorEntity);
		}
	}
	
	protected void OnStateChanged() {}
	
	protected override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteInt(m_eState);
		writer.WriteInt(m_iOperationStartTime);
		writer.WriteString(m_sOperatorCid);
		return true;
	}
	
	protected override bool RplLoad(ScriptBitReader reader)
	{
		reader.ReadInt(m_eState);
		reader.ReadInt(m_iOperationStartTime);
		reader.ReadString(m_sOperatorCid);
		return true;
	}
	
	//void ~RL_HeistItemComponent()
	override protected void OnDelete(IEntity owner) {
		Cleanup();
	}
}