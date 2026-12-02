[ComponentEditorProps(category: "RL/Prison", description: "Evidence Locker component for prison robbery")]
class RL_EvidenceLockerComponentClass: ScriptComponentClass
{
	[Attribute("{C71D7124EF929731}Prefabs/Props/Industrial/VaultDrill01/VaultDrillStatic.et", UIWidgets.ResourceNamePicker, "Heist Drill Prefab to spawn", params: "et")]
	ResourceName m_HeistDrillPrefab;
	
	[Attribute(desc: "Spawn location for the drill")]
	ref PointInfo m_DrillSpawnLocation;
	
	[Attribute(desc: "Loot pool for rewards when drill completes")]
	ref array<ref RL_EvidenceLockerLootEntry> m_aLootPool;
}

[BaseContainerProps()]
class RL_EvidenceLockerLootEntry
{
	[Attribute(desc: "Prefab resource for the loot item")]
	ResourceName m_PrefabResource;
	
	[Attribute(defvalue: "50", desc: "Percent chance (0-100) for this item to spawn", params: "0 100 1")]
	int m_iPercentChance;
	
	[Attribute(defvalue: "1", desc: "Minimum spawn count")]
	int m_iMinCount;
	
	[Attribute(defvalue: "1", desc: "Maximum spawn count")]
	int m_iMaxCount;
	
	[Attribute(desc: "Optional paired prefab (e.g. magazine for a weapon). Leave empty for single items.")]
	ResourceName m_PairedPrefabResource;
	
	[Attribute(defvalue: "1", desc: "Minimum count of paired item per main item")]
	int m_iPairedMinCount;
	
	[Attribute(defvalue: "1", desc: "Maximum count of paired item per main item")]
	int m_iPairedMaxCount;
}

class RL_EvidenceLockerComponent: ScriptComponent
{
	protected static const string ROBBERY_MARKER_PREFAB = "{DF3550E63EBBE99E}Prefabs/World/Locations/Common/RL_MapMarker_Robbery.et";
	protected static const int MARKER_DURATION_MS = 1200000;
	
	[RplProp()]
	protected bool m_bIsOpen;
	
	[RplProp()]
	protected bool m_bHeistInProgress;
	
	[RplProp()]
	protected bool m_bHeistFailed;
	
	protected IEntity m_SpawnedDrill;
	protected IEntity m_RobberyMarker;
	protected RL_HeistMaintenanceComponent m_DrillComponent;
	protected RL_EvidenceLockerComponentClass m_CachedSettings;
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode()) return;
		
		RL_EvidenceLockerComponentClass settings = GetSettings();
		if (settings && settings.m_DrillSpawnLocation)
			settings.m_DrillSpawnLocation.Init(owner);
	}
	
	protected RL_EvidenceLockerComponentClass GetSettings()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return null;
		if (!m_CachedSettings)
			m_CachedSettings = RL_EvidenceLockerComponentClass.Cast(GetComponentData(owner));
		return m_CachedSettings;
	}
	
	bool IsOpen() { return m_bIsOpen; }
	bool IsHeistInProgress() { return m_bHeistInProgress; }
	bool IsHeistFailed() { return m_bHeistFailed; }
	
	bool IsDrilling()
	{
		if (m_DrillComponent)
			return m_DrillComponent.IsInProgress();
		return false;
	}
	
	bool CanStartDrill()
	{
		return !m_bIsOpen && !m_bHeistInProgress && !m_bHeistFailed;
	}
	
	IEntity SpawnHeistDrill(IEntity userEntity)
	{
		if (!Replication.IsServer()) return null;
		
		if (m_SpawnedDrill || m_bHeistInProgress || m_bIsOpen)
			return null;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return null;
		
		RL_EvidenceLockerComponentClass settings = GetSettings();
		if (!settings || !settings.m_DrillSpawnLocation || settings.m_HeistDrillPrefab == "")
			return null;
		
		settings.m_DrillSpawnLocation.Init(owner);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		settings.m_DrillSpawnLocation.GetModelTransform(spawnParams.Transform);
		
		spawnParams.Transform[3] = owner.CoordToParent(spawnParams.Transform[3]);
		spawnParams.Transform[0] = owner.VectorToParent(spawnParams.Transform[0]);
		spawnParams.Transform[1] = owner.VectorToParent(spawnParams.Transform[1]);
		spawnParams.Transform[2] = owner.VectorToParent(spawnParams.Transform[2]);
		
		Resource drillPrefab = Resource.Load(settings.m_HeistDrillPrefab);
		if (!drillPrefab)
			return null;
		
		m_SpawnedDrill = RL_Utils.SpawnEntityPrefab(drillPrefab, spawnParams);
		if (!m_SpawnedDrill) return null;
		
		owner.AddChild(m_SpawnedDrill, -1, EAddChildFlags.NONE);
		
		//if (m_SpawnedDrill.GetPhysics())
		//	m_SpawnedDrill.GetPhysics().SetActive(true);
		
		m_DrillComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(m_SpawnedDrill);
		if (m_DrillComponent)
		{
			m_DrillComponent.m_OnHeistComplete.Insert(OnDrillComplete);
			m_DrillComponent.m_OnHeistFailed.Insert(OnDrillFailed);
			m_DrillComponent.m_OnStateChanged.Insert(OnDrillStateChanged);
		}
		
		m_bHeistInProgress = true;
		Replication.BumpMe();
		
		return m_SpawnedDrill;
	}
	
	IEntity GetSpawnedDrill() { return m_SpawnedDrill; }
	RL_HeistMaintenanceComponent GetDrillComponent() { return m_DrillComponent; }
	
	protected void OnDrillStateChanged(RL_HeistItemComponent heistItem, RL_HeistItemState oldState, RL_HeistItemState newState)
	{
		if (oldState == RL_HeistItemState.IDLE && newState == RL_HeistItemState.IN_PROGRESS)
		{
			OnDrillStarted();
		}
	}
	
	protected void OnDrillStarted()
	{
		if (!Replication.IsServer()) return;
		
		AlertPolice();
		SetMajorCrimeState(true);
		Replication.BumpMe();
	}
	
	protected void OnDrillComplete(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		
		m_bIsOpen = true;
		m_bHeistInProgress = false;
		
		CleanupDrill();
		SpawnLootIntoStorage();
		Replication.BumpMe();
	}
	
	protected void OnDrillFailed(RL_HeistItemComponent heistItem, IEntity userEntity, string reason)
	{
		if (!Replication.IsServer()) return;
		
		CleanupDrill();
		m_bHeistFailed = true;
		m_bHeistInProgress = false;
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
		
		if (m_SpawnedDrill)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_SpawnedDrill);
			m_SpawnedDrill = null;
		}
	}
	
	string GetDrillStatusText()
	{
		if (m_DrillComponent)
			return m_DrillComponent.GetStatusText();
		
		if (m_bIsOpen)
			return "Locker Open";
		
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
	
	protected void SpawnLootIntoStorage()
	{
		if (!Replication.IsServer()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(owner);
		if (!storageComp) return;

		ScriptedInventoryStorageManagerComponent invMgr = RL_Comp<ScriptedInventoryStorageManagerComponent>.Find(owner);
		if (!invMgr) return;

		RL_EvidenceLockerComponentClass settings = GetSettings();
		if (!settings || !settings.m_aLootPool) return;
		
		foreach (RL_EvidenceLockerLootEntry entry : settings.m_aLootPool)
		{
			if (!entry || !entry.m_PrefabResource) continue;
			int roll = Math.RandomInt(1, 101);
			if (roll > entry.m_iPercentChance) continue;
			int count = entry.m_iMinCount;
			if (entry.m_iMaxCount > entry.m_iMinCount)
				count = Math.RandomInt(entry.m_iMinCount, entry.m_iMaxCount + 1);
			
			SpawnItemsIntoStorage(invMgr, storageComp, entry.m_PrefabResource, count);
			if (entry.m_PairedPrefabResource)
			{
				int pairedCount = entry.m_iPairedMinCount;
				if (entry.m_iPairedMaxCount > entry.m_iPairedMinCount)
					pairedCount = Math.RandomInt(entry.m_iPairedMinCount, entry.m_iPairedMaxCount + 1);
				SpawnItemsIntoStorage(invMgr, storageComp, entry.m_PairedPrefabResource, pairedCount * count);
			}
		}
	}
	
	protected void SpawnItemsIntoStorage(InventoryStorageManagerComponent invMgr, SCR_UniversalInventoryStorageComponent storageComp, ResourceName prefab, int count)
	{
		if (!invMgr || !storageComp || !prefab) return;
		
		Resource itemResource = Resource.Load(prefab);
		if (!itemResource || !itemResource.IsValid()) return;
		
		for (int i = 0; i < count; i++)
		{
			IEntity item = RL_Utils.SpawnEntityPrefab(itemResource);
			if (!item) continue;
			
			if (!invMgr.TryInsertItemInStorage(item, storageComp))
			{
				SCR_EntityHelper.DeleteEntityAndChildren(item);
			}
		}
	}

	protected void ClearStorage()
	{
		if (!Replication.IsServer()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(owner);
		if (!storageComp) return;
		
		array<IEntity> storedItems = {};
		storageComp.GetAll(storedItems);
		
		foreach (IEntity item : storedItems)
		{
			if (!item) continue;
			SCR_EntityHelper.DeleteEntityAndChildren(item);
		}
	}
	
	protected void AlertPolice()
	{
		if (!Replication.IsServer()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		DeleteRobberyMarker();
		m_RobberyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
			owner.GetOrigin(),
			ROBBERY_MARKER_PREFAB,
			"EVIDENCE LOCKER BREACH AT PRISON",
			MARKER_DURATION_MS
		);
		
		int markerRplId = RL_MapUtils.GetMarkerRplId(m_RobberyMarker);
		int autoResolveSeconds = MARKER_DURATION_MS / 1000;
		RL_Utils.NotifyAllPolice(
			"EVIDENCE LOCKER BREACH AT PRISON",
			"Evidence Locker",
			"Prison Break-In",
			owner.GetOrigin(),
			-1,
			"",
			autoResolveSeconds,
			markerRplId
		);
	}

	protected void DeleteRobberyMarker()
	{
		if (!m_RobberyMarker) return;
		RL_MapUtils.DeleteMarkerEntity(m_RobberyMarker);
		m_RobberyMarker = null;
	}
	
	protected void SetMajorCrimeState(bool inProgress)
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return;
		
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (!majorCrimeManager) return;
		
		if (inProgress)
			majorCrimeManager.StartMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_EVIDENCE_LOCKER);
		else
			majorCrimeManager.EndMajorCrime(RL_MajorCrimeType.PRISON_EVENT, RL_MajorSubCrime.PRISON_EVIDENCE_LOCKER);
	}
	
	void Reset()
	{
		if (!Replication.IsServer()) return;
		
		m_bIsOpen = false;
		m_bHeistInProgress = false;
		m_bHeistFailed = false;
		
		CleanupDrill();
		DeleteRobberyMarker();
		ClearStorage();
		SetMajorCrimeState(false);
		Replication.BumpMe();
	}
	
	override void OnDelete(IEntity owner)
	{
		CleanupDrill();
		DeleteRobberyMarker();
		super.OnDelete(owner);
	}
}