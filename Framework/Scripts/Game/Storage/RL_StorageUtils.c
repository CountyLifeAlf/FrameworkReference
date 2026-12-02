sealed class RL_StorageUtils
{
    // Buffer for pending storage saves: RplId -> last request time
	static protected ref map<int, int> m_pendingStorageSaveTimes;
	

	static void SaveStorage(IEntity storageBox, string storageType)
	{
		if(!storageBox)
		{
			PrintFormat("[StorageDebug] SaveStorage passed null");
			return;
		}
		EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(storageBox);
		string persistenceId = EPF_PersistenceComponent.GetPersistentId(storageBox);
		if (!pComp || persistenceId.IsEmpty())
		{
			PrintFormat("[StorageDebug] Invalid persistence ID for storage entity %1/%2", persistenceId, storageType);
			return;
		}
		//PrintFormat("[StorageDebug] Saving storage box %1", storageType);
		EPF_PersistenceManager persistenceManager = EPF_PersistenceManager.GetInstance();
		
		EPF_EntitySaveData saveData = pComp.Save();
		if (saveData && persistenceManager)
		{
			persistenceManager.GetDbContext().AddOrUpdateAsync(saveData);
			//PrintFormat("[StorageDebug] Storage saved for %1/%2", persistenceId, storageType);
		}
	}

	static void BufferSaveStorageBox(int storageRplId, string storageType)
	{
		if (!m_pendingStorageSaveTimes)
			m_pendingStorageSaveTimes = new map<int, int>();

		int now = System.GetUnixTime();

		m_pendingStorageSaveTimes.Set(storageRplId, now);
		// Always schedule a delayed save; only the latest timestamp will trigger
		GetGame().GetCallqueue().CallLater(DoBufferedStorageSave, 2000, false, storageRplId, storageType, now);
	}

	static void DoBufferedStorageSave(int storageRplId, string storageType, int scheduledTime)
	{
		if (!m_pendingStorageSaveTimes) return;
		int lastTime = m_pendingStorageSaveTimes.Get(storageRplId);

		// Only save if this scheduled time matches the latest request
		if (lastTime == scheduledTime)
		{
			IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
			if (storageEntity)
			{
				SaveStorage(storageEntity, storageType);
			}
			m_pendingStorageSaveTimes.Remove(storageRplId);
		}
		// else: another request came in, so skip this save (the next scheduled will handle it)
	}
}