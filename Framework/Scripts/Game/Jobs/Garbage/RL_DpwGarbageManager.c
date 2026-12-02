class RL_DpwGarbageBagRecord
{
	IEntity m_eBag;
	RL_RandomEventSpawnPoint m_SpawnPoint;
	int m_iMarkerRplId;
	int m_iExpiresAt;
}

// Server only, persistent. Spawns DPW trash bags at "dpwGarbage" spawn points and tracks them until they are
// picked up or expire. Bags are plain replicated props; nothing about them is persisted.
class RL_DpwGarbageManager
{
	static const string SPAWN_ID = "dpwGarbage";
	static const ResourceName BAG_PROP_PREFAB = "{384AA5F66D6EAE30}Prefabs/Jobs/Garbage/DPW_TrashBagProp.et";

	protected static ref RL_DpwGarbageManager s_Instance;
	protected ref array<ref RL_DpwGarbageBagRecord> m_aBags = {};
	protected bool m_bSweepRunning;

	static RL_DpwGarbageManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_DpwGarbageManager();
		return s_Instance;
	}

	// Bags kept in the world for the DPW online right now (0 below the minimum).
	static int GetTargetBags(int dpwOnline)
	{
		if (dpwOnline < RL_JobTuning.GARBAGE_MIN_DPW) return 0;
		return Math.Min(dpwOnline * RL_JobTuning.GARBAGE_BAGS_PER_DPW, RL_JobTuning.GARBAGE_MAX_ACTIVE_BAGS);
	}

	// Event roll (every 10 min) and refills both land here: top the world back up to the target.
	void TryStart()
	{
		if (!Replication.IsServer()) return;

		PruneBags();
		int room = GetTargetBags(RL_JobUtils.GetDpwOnlineCount()) - m_aBags.Count();
		if (room <= 0) return;

		RL_RandomEventManager eventManager = RL_RandomEventManager.GetInstance();
		if (!eventManager) return;
		array<RL_RandomEventSpawnPoint> points = eventManager.GetAvailableSpawnPoints(SPAWN_ID);
		RL_JobUtils.FilterAvailableSpawnPoints(points);
		if (!points || points.IsEmpty()) return;

		int wanted = Math.Min(Math.Min(room, RL_JobTuning.GARBAGE_MAX_PER_BATCH), points.Count());

		int now = System.GetUnixTime();
		int firstMarker;
		vector firstPos;
		int spawned;
		while (spawned < wanted && !points.IsEmpty())
		{
			int index = points.GetRandomIndex();
			RL_RandomEventSpawnPoint point = points[index];
			points.Remove(index);
			if (!point) continue;

			IEntity bag = point.SpawnEntity(BAG_PROP_PREFAB, 0);
			if (!bag) continue;

			RL_DpwGarbageBagRecord record = new RL_DpwGarbageBagRecord();
			record.m_eBag = bag;
			record.m_SpawnPoint = point;
			record.m_iExpiresAt = now + RL_JobTuning.GARBAGE_BAG_LIFETIME_S;
			record.m_iMarkerRplId = RL_JobUtils.CreateDpwMarker(bag.GetOrigin(), "Garbage", RL_JobTuning.GARBAGE_BAG_LIFETIME_S * 1000, "TRASH");
			m_aBags.Insert(record);

			if (spawned == 0)
			{
				firstPos = bag.GetOrigin();
				firstMarker = record.m_iMarkerRplId;
			}
			spawned++;
		}

		if (spawned == 0) return;
		PrintFormat("[RL_DpwGarbageManager] Spawned %1 trash bags (%2 active)", spawned, m_aBags.Count());
		RL_Utils.NotifyAllDPW(string.Format("%1 garbage bags reported around town. Check your map.", spawned), "DPW", "Garbage Pickup", firstPos, -1, "", 900, firstMarker);
		StartSweep();
	}

	// Called by the bag after it was collected, right before the bag is deleted.
	void OnBagCollected(IEntity bag)
	{
		for (int i = m_aBags.Count() - 1; i >= 0; i--)
		{
			RL_DpwGarbageBagRecord record = m_aBags[i];
			if (!record || record.m_eBag != bag) continue;
			ReleaseRecord(record);
			m_aBags.Remove(i);
			break;
		}
		ScheduleRefill();
	}

	// Keeps DPW busy: a short while after bags are collected, new ones appear elsewhere. Debounced, so a crew
	// clearing a street gets one refill (and one notification) instead of one per bag.
	protected void ScheduleRefill()
	{
		GetGame().GetCallqueue().Remove(TryStart);
		GetGame().GetCallqueue().CallLater(TryStart, RL_JobTuning.GARBAGE_REFILL_DELAY_MS, false);
	}

	protected void ReleaseRecord(RL_DpwGarbageBagRecord record)
	{
		if (record.m_SpawnPoint) record.m_SpawnPoint.Release();
		RL_JobUtils.DeleteMarker(record.m_iMarkerRplId);
		record.m_iMarkerRplId = 0;
	}

	protected void StartSweep()
	{
		if (m_bSweepRunning) return;
		m_bSweepRunning = true;
		GetGame().GetCallqueue().Remove(Sweep);
		GetGame().GetCallqueue().CallLater(Sweep, RL_JobTuning.DPW_SWEEP_INTERVAL_MS, true);
	}

	protected void Sweep()
	{
		int before = m_aBags.Count();
		PruneBags();
		if (m_aBags.Count() < before) ScheduleRefill();
		if (!m_aBags.IsEmpty()) return;
		GetGame().GetCallqueue().Remove(Sweep);
		m_bSweepRunning = false;
	}

	// Drops records whose bag is gone and deletes bags that expired.
	protected void PruneBags()
	{
		int now = System.GetUnixTime();
		for (int i = m_aBags.Count() - 1; i >= 0; i--)
		{
			RL_DpwGarbageBagRecord record = m_aBags[i];
			if (!record)
			{
				m_aBags.Remove(i);
				continue;
			}

			bool gone = !record.m_eBag || record.m_eBag.IsDeleted();
			if (!gone && now < record.m_iExpiresAt) continue;

			if (!gone)
			{
				RL_DpwTrashBagComponent bagComponent = RL_DpwTrashBagComponent.Cast(record.m_eBag.FindComponent(RL_DpwTrashBagComponent));
				if (bagComponent) bagComponent.Expire();
				RL_Utils.DeleteRplEntity(record.m_eBag, 0, "dpw_garbage_expired");
			}
			ReleaseRecord(record);
			m_aBags.Remove(i);
		}
	}
}
