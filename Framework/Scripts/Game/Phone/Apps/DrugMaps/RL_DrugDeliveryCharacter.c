modded class SCR_ChimeraCharacter
{
	protected ref map<string, IEntity> m_mDrugDeliveryMarkers;
	protected ref map<string, RL_MapMarker> m_mCachedMarkerComponents;
	protected IEntity m_CachedLocalPlayer;
	protected bool m_bIsLocalPlayer;
	protected bool m_bCacheValid;

	// Server: this character's delivery jobs and when its last batch was made (RL_DrugDeliveryServer); they go with the character
	protected ref array<ref RL_DrugDeliveryJob> m_aServerDrugDeliveryJobs;
	protected int m_iDrugDeliveryLastBatchAt;

	array<ref RL_DrugDeliveryJob> ServerGetDrugDeliveryJobs()
	{
		if (!m_aServerDrugDeliveryJobs)
			m_aServerDrugDeliveryJobs = {};
		return m_aServerDrugDeliveryJobs;
	}

	int GetDrugDeliveryLastBatchAt() { return m_iDrugDeliveryLastBatchAt; }
	void SetDrugDeliveryLastBatchAt(int time) { m_iDrugDeliveryLastBatchAt = time; }
	
	void OnDrugDeliveryJobsUpdated()
	{
		if (Replication.IsServer())
			return;
			
		InvalidateCache();
		UpdateDrugDeliveryMarkers();
	}

	private void InvalidateCache()
	{
		m_bCacheValid = false;
	}

	private void ValidateCache()
	{
		if (m_bCacheValid)
			return;
			
		m_CachedLocalPlayer = RL_Utils.GetLocalCharacter();
		m_bIsLocalPlayer = (this == m_CachedLocalPlayer);
		m_bCacheValid = true;
	}

	protected static const int MAX_DRUG_JOB_ID_LENGTH = 64;

	// Jobs live on the server (RL_DrugDeliveryServer); these ask it by job ID and it answers with RpcDo_DrugDeliveryJobs.
	void RequestDrugDeliveryJobs()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		Rpc(RpcAsk_RequestDrugDeliveryJobs);
	}

	void AcceptDrugDeliveryJob(string jobId)
	{
		RL_DrugDeliveryManager manager = RL_DrugDeliveryManager.GetInstance();
		if (manager && manager.HasAcceptedJobs())
		{
			RL_Utils.Notify("You cannot accept more than one job at a time", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}
		Rpc(RpcAsk_AcceptDrugDeliveryJob, jobId);
	}

	void DeclineDrugDeliveryJob(string jobId)
	{
		Rpc(RpcAsk_DeclineDrugDeliveryJob, jobId);
	}

	void CompleteDrugDeliveryJob(string jobId)
	{
		Rpc(RpcAsk_CompleteDrugDeliveryJob, jobId);
	}

	// Server -> owner: the full job list, one RL_DrugDeliveryJob.ToNetString line per job
	void SendDrugDeliveryJobs(string payload)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_DrugDeliveryJobs, payload);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DrugDeliveryJobs(string payload)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_DrugDeliveryManager manager = RL_DrugDeliveryManager.GetInstance();
		if (manager)
			manager.SetJobsFromServer(payload);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestDrugDeliveryJobs()
	{
		RL_Utils.LogRpcAsk("RpcAsk_RequestDrugDeliveryJobs", this);
		// Dedicated only: listen/Workbench share the character's anti-spam timestamp with the local UI.
		if (IsDeleted() || (RplSession.Mode() == RplMode.Dedicated && IsSpamming(true))) return;
		RL_DrugDeliveryServer server = RL_DrugDeliveryServer.GetInstance();
		if (server)
			server.OnJobsRequested(this);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AcceptDrugDeliveryJob(string jobId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_AcceptDrugDeliveryJob", this);
		if (IsDeleted() || jobId.Length() > MAX_DRUG_JOB_ID_LENGTH) return;
		RL_DrugDeliveryServer server = RL_DrugDeliveryServer.GetInstance();
		if (server)
			server.AcceptJob(this, jobId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_DeclineDrugDeliveryJob(string jobId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_DeclineDrugDeliveryJob", this);
		if (IsDeleted() || jobId.Length() > MAX_DRUG_JOB_ID_LENGTH) return;
		RL_DrugDeliveryServer server = RL_DrugDeliveryServer.GetInstance();
		if (server)
			server.DeclineJob(this, jobId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CompleteDrugDeliveryJob(string jobId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_CompleteDrugDeliveryJob", this);
		if (IsDeleted() || jobId.Length() > MAX_DRUG_JOB_ID_LENGTH) return;
		RL_DrugDeliveryServer server = RL_DrugDeliveryServer.GetInstance();
		if (server)
			server.RequestCompletion(this, jobId);
	}
	array<ref RL_DrugDeliveryJob> GetDrugDeliveryJobs()
	{
		RL_DrugDeliveryManager manager = RL_DrugDeliveryManager.GetInstance();
		if (manager)
			return manager.GetPlayerJobs();
		
		return new array<ref RL_DrugDeliveryJob>;
	}

	array<ref RL_DrugDeliveryJob> GetJobsByStatus(RL_DRUG_JOB_STATUS status)
	{
		array<ref RL_DrugDeliveryJob> filteredJobs = new array<ref RL_DrugDeliveryJob>;
		array<ref RL_DrugDeliveryJob> allJobs = GetDrugDeliveryJobs();
		
		foreach (RL_DrugDeliveryJob job : allJobs)
		{
			if (job && job.GetStatus() == status)
				filteredJobs.Insert(job);
		}
		
		return filteredJobs;
	}

	void UpdateDrugDeliveryMarkers()
	{
		if (Replication.IsServer())
			return;
			
		ValidateCache();
		if (!m_bIsLocalPlayer)
			return;
		
		EnsureMarkerMapsExist();
		
		array<ref RL_DrugDeliveryJob> acceptedJobs = GetJobsByStatus(RL_DRUG_JOB_STATUS.Accepted);
		set<string> activeJobIds = new set<string>;
		
		if (!acceptedJobs.IsEmpty())
			activeJobIds.Reserve(acceptedJobs.Count());
		
		int jobCount = acceptedJobs.Count();
		for (int i = 0; i < jobCount; i++)
		{
			RL_DrugDeliveryJob job = acceptedJobs[i];
			if (!job)
				continue;
				
			string jobId = job.GetJobId();
			activeJobIds.Insert(jobId);
			RL_DRUG_JOB_STATUS jobStatus = job.GetStatus();
			if (job.IsExpired() || jobStatus == RL_DRUG_JOB_STATUS.Completed)
			{
				RemoveDrugDeliveryMarker(jobId);
				continue;
			}
			
			if (!m_mDrugDeliveryMarkers.Contains(jobId))
				CreateDrugDeliveryMarker(job);
			else
				UpdateDrugDeliveryMarker(job);
		}
		
		CleanupObsoleteMarkers(activeJobIds);
	}

	private void EnsureMarkerMapsExist()
	{
		if (!m_mDrugDeliveryMarkers)
			m_mDrugDeliveryMarkers = new map<string, IEntity>;
		if (!m_mCachedMarkerComponents)
			m_mCachedMarkerComponents = new map<string, RL_MapMarker>;
	}

	private void CleanupObsoleteMarkers(set<string> activeJobIds)
	{
		if (m_mDrugDeliveryMarkers.IsEmpty())
			return;
			
		array<string> keysToRemove = new array<string>;
		int markerCount = m_mDrugDeliveryMarkers.Count();
		keysToRemove.Reserve(markerCount);
		for (int i = 0; i < markerCount; i++)
		{
			string markerJobId = m_mDrugDeliveryMarkers.GetKey(i);
			if (!activeJobIds.Contains(markerJobId))
				keysToRemove.Insert(markerJobId);
		}
		int removeCount = keysToRemove.Count();
		for (int i = 0; i < removeCount; i++)
		{
			RemoveDrugDeliveryMarker(keysToRemove[i]);
		}
	}

	void CreateDrugDeliveryMarker(RL_DrugDeliveryJob job)
	{
		if (Replication.IsServer() || !job)
			return;
		
		string jobId = job.GetJobId();
		vector deliveryPos = job.GetDeliveryLocation();
		string markerText = GetDrugDeliveryMarkerText(job);
		
		IEntity markerEntity = RL_MapUtils.CreateMarkerFromPrefabClient(
			deliveryPos,
			"{F4F27AA841E772C2}Prefabs/World/Locations/Common/RL_MapMarkerDrugDelivery.et",
			markerText
		);
		
		if (!markerEntity)
			return;
	
		RL_MapMarker markerComponent = RL_Comp<RL_MapMarker>.Find(markerEntity);
		if (markerComponent)
		{
			Color markerColor = job.GetMarkerColor();
			string markerIcon = job.GetMarkerIcon();
			markerComponent.SetMarkerProperties(markerText, markerIcon, markerColor);
			markerComponent.SetVisible(true);
			EnsureMarkerMapsExist();
			m_mCachedMarkerComponents.Set(jobId, markerComponent);
		}
		
		m_mDrugDeliveryMarkers.Set(jobId, markerEntity);
	}

	void UpdateDrugDeliveryMarker(RL_DrugDeliveryJob job)
	{
		if (Replication.IsServer() || !job)
			return;
		
		string jobId = job.GetJobId();
		if (!m_mDrugDeliveryMarkers || !m_mDrugDeliveryMarkers.Contains(jobId))
			return;
		RL_MapMarker markerComponent;
		if (m_mCachedMarkerComponents && m_mCachedMarkerComponents.Contains(jobId))
		{
			markerComponent = m_mCachedMarkerComponents.Get(jobId);
		}
		else
		{
			IEntity markerEntity = m_mDrugDeliveryMarkers.Get(jobId);
			if (!markerEntity)
				return;
			
			markerComponent = RL_Comp<RL_MapMarker>.Find(markerEntity);
			if (markerComponent)
			{
				EnsureMarkerMapsExist();
				m_mCachedMarkerComponents.Set(jobId, markerComponent);
			}
		}
		
		if (!markerComponent)
			return;
		string markerText = GetDrugDeliveryMarkerText(job);
		markerComponent.SetText(markerText);
	}

	void RemoveDrugDeliveryMarker(string jobId)
	{
		if (Replication.IsServer() || !m_mDrugDeliveryMarkers || !m_mDrugDeliveryMarkers.Contains(jobId))
			return;
		
		IEntity markerEntity = m_mDrugDeliveryMarkers.Get(jobId);
		if (markerEntity)
			RL_MapUtils.DeleteMarkerEntity(markerEntity);
		
		m_mDrugDeliveryMarkers.Remove(jobId);
		if (m_mCachedMarkerComponents && m_mCachedMarkerComponents.Contains(jobId))
			m_mCachedMarkerComponents.Remove(jobId);
	}

	void CleanupAllDrugDeliveryMarkers()
	{
		if (Replication.IsServer() || !m_mDrugDeliveryMarkers || m_mDrugDeliveryMarkers.IsEmpty())
			return;
		
		ValidateCache();
		if (!m_bIsLocalPlayer)
			return;
		
		int markerCount = m_mDrugDeliveryMarkers.Count();
		for (int i = 0; i < markerCount; i++)
		{
			IEntity markerEntity = m_mDrugDeliveryMarkers.GetElement(i);
			if (markerEntity)
				RL_MapUtils.DeleteMarkerEntity(markerEntity);
		}
		m_mDrugDeliveryMarkers.Clear();
		if (m_mCachedMarkerComponents)
			m_mCachedMarkerComponents.Clear();
	}

	string GetDrugDeliveryMarkerText(RL_DrugDeliveryJob job)
	{
		if (!job)
			return "Drug Delivery";
		
		string drugName = GetDrugName(job.GetDrugType());
		int quantity = job.GetQuantity();
		string clientName = job.GetClientName();
		
		return string.Format("DELIVER %1x %2\nto %3", quantity, drugName, clientName);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		
		if (!Replication.IsServer())
		{
			EnsureMarkerMapsExist();
			InvalidateCache();
		}
	}
}
