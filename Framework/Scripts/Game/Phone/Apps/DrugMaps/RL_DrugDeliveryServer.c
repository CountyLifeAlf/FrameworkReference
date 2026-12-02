//! Server-owned drug delivery jobs. The server generates each player's jobs, records which one is accepted and pays
//! for a completion only at that job's delivery point. Clients display what RpcDo_DrugDeliveryJobs sends and ask by job ID.
//! No timer: a player's first batch is made when they open Drug Maps, and a new batch only once every job in the
//! current one is finished and BATCH_COOLDOWN has passed. Players who never open the app cost nothing.
//! Each player's jobs live on their character (ServerGetDrugDeliveryJobs), so nothing here grows per player.
class RL_DrugDeliveryServer
{
	protected static ref RL_DrugDeliveryServer s_Instance;

	protected static const int BATCH_COOLDOWN = 180;
	protected static const int DELIVERY_TIME_LIMIT = 600;
	protected static const int MIN_JOBS_PER_PLAYER = 4;
	protected static const int MAX_JOBS_PER_PLAYER = 8;
	// The client action allows 5 m; the rest is slack for position lag
	protected static const float MAX_DELIVERY_DISTANCE = 8;
	protected static const int PRICE_REQUEST_TIMEOUT = 30;
	protected static const float DRUGMAPS_BONUS_MULTIPLIER = 1.3;
	protected static const int DRUG_DELIVERY_SKILL_XP = 1000;
	protected static const int DRUG_DELIVERY_CHARACTER_XP = 200;

	protected ref array<RL_DrugMapsDeliverComponent> m_aLocations = {};
	// Completions waiting for market prices, by ID only: resolved again when the prices arrive
	protected ref array<ref RL_DrugDeliveryCompletion> m_aPendingCompletions = {};
	protected int m_iPricesRequestedAt;
	protected int m_iJobCounter;

	static RL_DrugDeliveryServer GetInstance()
	{
		if (!Replication.IsServer())
			return null;

		if (!s_Instance)
			s_Instance = new RL_DrugDeliveryServer();

		return s_Instance;
	}

	void RegisterLocation(RL_DrugMapsDeliverComponent location)
	{
		if (location && !m_aLocations.Contains(location))
			m_aLocations.Insert(location);
	}

	void UnregisterLocation(RL_DrugMapsDeliverComponent location)
	{
		m_aLocations.RemoveItem(location);
	}

	//------------------------------------------------------------------------------------------------
	//! Phone app opened: make the first batch or a due refill, then send the list
	void OnJobsRequested(SCR_ChimeraCharacter character)
	{
		TopUp(character);
		SendJobs(character);
	}

	//! New batch only when every job in the current one is finished and the cooldown has passed
	protected void TopUp(SCR_ChimeraCharacter character)
	{
		string cid = character.GetCharacterId();
		if (cid.IsEmpty() || cid == "-1")
			return;

		array<ref RL_DrugDeliveryJob> jobs = character.ServerGetDrugDeliveryJobs();
		CleanupJobs(jobs);
		if (!jobs.IsEmpty())
			return;

		int now = System.GetUnixTime();
		int lastBatchAt = character.GetDrugDeliveryLastBatchAt();
		if (lastBatchAt > 0 && now - lastBatchAt < BATCH_COOLDOWN)
			return;

		CreateJobs(cid, jobs, MAX_JOBS_PER_PLAYER);
		character.SetDrugDeliveryLastBatchAt(now);
	}

	protected void CleanupJobs(array<ref RL_DrugDeliveryJob> jobs)
	{
		int now = System.GetUnixTime();
		for (int i = jobs.Count() - 1; i >= 0; i--)
		{
			RL_DrugDeliveryJob job = jobs[i];
			if (!job || job.IsCompleting())
				continue;

			if (job.ServerIsExpired(now))
				job.SetStatus(RL_DRUG_JOB_STATUS.Expired);

			if (job.GetStatus() != RL_DRUG_JOB_STATUS.Available && job.GetStatus() != RL_DRUG_JOB_STATUS.Accepted)
				jobs.Remove(i);
		}
	}

	protected void CreateJobs(string cid, array<ref RL_DrugDeliveryJob> jobs, int maxNewJobs)
	{
		set<RL_DrugMapsDeliverComponent> excluded = new set<RL_DrugMapsDeliverComponent>();
		foreach (RL_DrugDeliveryJob job : jobs)
		{
			if (job && job.GetStatus() == RL_DRUG_JOB_STATUS.Accepted && job.GetLocation())
				excluded.Insert(job.GetLocation());
		}

		array<RL_DrugMapsDeliverComponent> available = {};
		for (int i = m_aLocations.Count() - 1; i >= 0; i--)
		{
			RL_DrugMapsDeliverComponent location = m_aLocations[i];
			if (!location || !location.GetOwner())
			{
				m_aLocations.Remove(i);
				continue;
			}
			if (!excluded.Contains(location))
				available.Insert(location);
		}

		int newJobCount = Math.RandomIntInclusive(Math.Min(MIN_JOBS_PER_PLAYER, maxNewJobs), maxNewJobs);
		int toSelect = Math.Min(newJobCount, available.Count());
		for (int i = 0; i < toSelect; i++)
		{
			// Partial Fisher-Yates: the first toSelect entries become a random pick
			int randomIndex = Math.RandomIntInclusive(i, available.Count() - 1);
			RL_DrugMapsDeliverComponent temp = available[i];
			available[i] = available[randomIndex];
			available[randomIndex] = temp;

			RL_DrugDeliveryJob newJob = CreateJob(cid, available[i]);
			if (newJob)
				jobs.Insert(newJob);
		}
	}

	protected RL_DrugDeliveryJob CreateJob(string cid, RL_DrugMapsDeliverComponent location)
	{
		IEntity owner = location.GetOwner();
		array<int> drugTypes = location.GetAvailableDrugTypes();
		if (!owner || drugTypes.IsEmpty())
			return null;

		string clientName = location.GetClientName();
		if (clientName.IsEmpty())
			clientName = RL_Utils.GetRandomName();

		m_iJobCounter++;
		string jobId = "DRUG_JOB_" + cid + "_" + m_iJobCounter;
		int quantity = Math.RandomIntInclusive(location.GetMinQuantity(), location.GetMaxQuantity());
		RL_DrugDeliveryJob job = new RL_DrugDeliveryJob(jobId, clientName, owner.GetOrigin(),
			drugTypes.GetRandomElement(), quantity, DELIVERY_TIME_LIMIT, location.GetMarkerIcon(), location.GetMarkerColor());
		job.SetLocation(location);
		return job;
	}

	protected RL_DrugDeliveryJob FindJob(SCR_ChimeraCharacter character, string jobId)
	{
		foreach (RL_DrugDeliveryJob job : character.ServerGetDrugDeliveryJobs())
		{
			if (job && job.GetJobId() == jobId)
				return job;
		}
		return null;
	}

	void SendJobs(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted())
			return;

		string payload;
		int now = System.GetUnixTime();
		foreach (RL_DrugDeliveryJob job : character.ServerGetDrugDeliveryJobs())
		{
			if (!job)
				continue;
			if (!payload.IsEmpty())
				payload += "\n";
			payload += job.ToNetString(now);
		}
		character.SendDrugDeliveryJobs(payload);
	}

	//------------------------------------------------------------------------------------------------
	void AcceptJob(SCR_ChimeraCharacter character, string jobId)
	{
		RL_DrugDeliveryJob job = FindJob(character, jobId);
		if (!job || job.GetStatus() != RL_DRUG_JOB_STATUS.Available)
		{
			// A stale phone list can ask for a job the server already rotated out
			character.Notify("That delivery is no longer available.", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			SendJobs(character);
			return;
		}

		foreach (RL_DrugDeliveryJob other : character.ServerGetDrugDeliveryJobs())
		{
			if (other && other.GetStatus() == RL_DRUG_JOB_STATUS.Accepted)
			{
				character.Notify("You cannot accept more than one job at a time", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
				return;
			}
		}

		job.ServerAccept(System.GetUnixTime());
		character.Notify("Accepted delivery:\n" + job.GetJobSummary(), "DRUG DELIVERY", 5, RL_NotificationType.SUCCESS);
		SendJobs(character);
	}

	void DeclineJob(SCR_ChimeraCharacter character, string jobId)
	{
		RL_DrugDeliveryJob job = FindJob(character, jobId);
		if (job && job.GetStatus() == RL_DRUG_JOB_STATUS.Available)
			job.DeclineJob();

		TopUp(character);
		SendJobs(character);
	}

	void RequestCompletion(SCR_ChimeraCharacter character, string jobId)
	{
		string cid = character.GetCharacterId();
		RL_DrugDeliveryJob job = FindJob(character, jobId);
		if (!job)
		{
			character.Notify("This delivery is no longer active.", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			SendJobs(character);
			return;
		}

		// Payout already in flight for this job
		if (job.IsCompleting())
			return;

		if (job.GetStatus() != RL_DRUG_JOB_STATUS.Accepted)
		{
			LogCheater(character, "DrugDelivery complete without accepting", jobId, -1);
			return;
		}

		if (job.ServerIsExpired(System.GetUnixTime()))
		{
			job.SetStatus(RL_DRUG_JOB_STATUS.Expired);
			character.Notify("Your delivery job has expired!", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			TopUp(character);
			SendJobs(character);
			return;
		}

		RL_DrugMapsDeliverComponent location = job.GetLocation();
		if (!location || !location.GetOwner())
		{
			character.Notify("This delivery point is gone.", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}

		float distance = vector.Distance(character.GetOrigin(), location.GetOwner().GetOrigin());
		if (distance > MAX_DELIVERY_DISTANCE)
		{
			LogCheater(character, "DrugDelivery complete too far", jobId, distance);
			return;
		}

		job.SetCompleting(true);
		m_aPendingCompletions.Insert(new RL_DrugDeliveryCompletion(cid, jobId));
		RequestPrices();
	}

	protected void RequestPrices()
	{
		// One price request serves every queued completion; re-request only if the last one never answered
		int now = System.GetUnixTime();
		if (m_iPricesRequestedAt > 0 && now - m_iPricesRequestedAt < PRICE_REQUEST_TIMEOUT)
			return;

		m_iPricesRequestedAt = now;
		RL_MarketDbHelper.GetInstance().LoadMarketPrices(this, "OnMarketPricesLoaded");
	}

	void OnMarketPricesLoaded(bool success, string data)
	{
		m_iPricesRequestedAt = 0;

		RL_BaseShopArray marketArray;
		if (success && data && !data.IsEmpty())
		{
			marketArray = new RL_BaseShopArray();
			marketArray.ExpandFromRAW(data);
		}

		array<ref RL_DrugDeliveryCompletion> pending = m_aPendingCompletions;
		m_aPendingCompletions = {};
		foreach (RL_DrugDeliveryCompletion completion : pending)
		{
			if (completion)
				FinishCompletion(completion, marketArray);
		}
	}

	protected void FinishCompletion(RL_DrugDeliveryCompletion completion, RL_BaseShopArray marketArray)
	{
		// The jobs live on the character, so a character that died or left took the job with it
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(completion.m_sCharacterId);
		if (!character || character.IsDeleted())
			return;

		RL_DrugDeliveryJob job = FindJob(character, completion.m_sJobId);
		if (!job || !job.IsCompleting())
			return;
		job.SetCompleting(false);
		if (job.GetStatus() != RL_DRUG_JOB_STATUS.Accepted)
			return;

		if (!marketArray || !marketArray.data)
		{
			character.Notify("Failed to process delivery.", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}

		string prefab = GetDrugPrefab(job.GetDrugType());
		int quantity = job.GetQuantity();
		RL_BaseShopItem drugShopItem;
		foreach (RL_BaseShopItem item : marketArray.data)
		{
			if (item && item.GetPrefab() == prefab)
			{
				drugShopItem = item;
				break;
			}
		}

		if (!drugShopItem)
		{
			character.Notify("This drug cannot be sold through delivery.", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return;

		array<IEntity> drugItems = RL_InventoryUtils.FindItemsByPrefab(inventoryManager, prefab);
		if (!drugItems || drugItems.Count() < quantity)
		{
			character.Notify("You dont have enough drugs to deliver!", "DRUG DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}

		int sellPriceToUse = drugShopItem.GetSellPrice();
		int dynamicSellPrice = RL_ShopUtils.CalculateDynamicSellPrice(drugShopItem, RL_ShopUtils.GetCurrentPlayerCount(), RL_Utils.GetPoliceOnlineCount());
		if (dynamicSellPrice > 0)
			sellPriceToUse = dynamicSellPrice;

		int drugmapsSellPrice = Math.Round(sellPriceToUse * DRUGMAPS_BONUS_MULTIPLIER);
		int totalSellPrice = RL_ShopUtils.CalculateTotalQualityAdjustedSellPrice(character, prefab, quantity, drugmapsSellPrice);

		for (int i = 0; i < quantity; i++)
		{
			EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(drugItems[i]);
			if (pComp)
				pComp.SetDeletionSource("drug_delivery");
			inventoryManager.TryDeleteItem(drugItems[i]);
		}

		job.SetStatus(RL_DRUG_JOB_STATUS.Completed);
		TopUp(character);

		LogDelivery(character, prefab, quantity, totalSellPrice);
		character.ServerTransactMoney(character.GetCharacterId(), totalSellPrice, 0, character, "DrugDelivery");
		character.Notify("Delivered drugs for " + RL_Utils.FormatMoney(totalSellPrice), "DRUG DELIVERY", 5, RL_NotificationType.SUCCESS);
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.DRUGS, DRUG_DELIVERY_SKILL_XP, DRUG_DELIVERY_CHARACTER_XP);
		SendJobs(character);
	}

	protected void LogDelivery(SCR_ChimeraCharacter character, string prefab, int quantity, int totalSellPrice)
	{
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("prefab", prefab);
		jsonData.WriteValue("sellPriceEach", totalSellPrice / quantity);
		jsonData.WriteValue("quantity", quantity);
		jsonData.WriteValue("totalSellPrice", totalSellPrice);
		character.RpcAsk_PlayerLog("Drug Delivery", jsonData.SaveToString());
	}

	protected void LogCheater(SCR_ChimeraCharacter character, string type, string jobId, float distance)
	{
		Print("[RL_DrugDeliveryServer] " + type + " cid=" + character.GetCharacterId() + " jobId=" + jobId + " distance=" + distance);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("type", type);
		jsonData.WriteValue("jobId", jobId);
		if (distance >= 0)
			jsonData.WriteValue("distance", distance);
		character.RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
	}
}

class RL_DrugDeliveryCompletion
{
	string m_sCharacterId;
	string m_sJobId;

	void RL_DrugDeliveryCompletion(string characterId, string jobId)
	{
		m_sCharacterId = characterId;
		m_sJobId = jobId;
	}
}
