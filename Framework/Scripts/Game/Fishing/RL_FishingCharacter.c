modded class SCR_ChimeraCharacter {
	private bool m_IsFishing = false;
	protected static const int m_iFishingXPPerFish = 20, m_iCharacterXPPerFish = 10, m_iMinFishTime = 11;
	protected int m_iFishCheck = 0;

	void SetFishing(bool state) { m_IsFishing = state; }

	bool IsFishing() { return m_IsFishing; }

	void AddFish() {
		if (RL_Utils.IsDedicatedServer()) return;
		Rpc(RpcAsk_AddFish);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AddFish() {
		RL_Utils.LogRpcAsk("RpcAsk_AddFish", this);
		if (IsDeleted()) return;

		vector characterOrigin = GetOrigin();
		int currentTime = System.GetUnixTime();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", characterOrigin.ToString());

		if (m_iFishCheck > currentTime) {
			Print("[RL_FishingCharacter] excessive RpcAsk_AddFish for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Fishing excessive AddFish");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}
		m_iFishCheck = currentTime + m_iMinFishTime;

		CharacterControllerComponent characterController = GetCharacterController();
		if (characterController) {
			IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			if (!leftHandItem || !RL_Comp<RL_FishingGadgetComponent>.Find(leftHandItem)) {
				Print("[RL_FishingCharacter] no valid pole found for cid=" + GetCharacterId());
				jsonData.WriteValue("type", "Fishing no valid pole found");
				RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
				return;
			}
		}

		RL_FishingZoneStateComponent zoneComponent = RL_Comp<RL_FishingZoneStateComponent>.Find(this);
		if (!zoneComponent || !zoneComponent.GetIsInZone() || zoneComponent.IsInRestZone()) {
			Print("[RL_FishingCharacter] not in valid fish zone for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Fishing not in valid fish zone");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		float distanceToTrader = RL_EntityLocationManager.GetInstance().GetDistanceToEntityType(characterOrigin, ELocationEntityType.FISH_TRADER);
		if (distanceToTrader < 2000) {
			Print("[RL_FishingCharacter] too close to a fish trader for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Fishing too close to a fish trader");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		bool isRareZone = zoneComponent.IsInRareZone();
		ResourceName resourceName = RL_FishingGadgetComponent.SelectRandomFishPrefab(isRareZone);
		if (resourceName.IsEmpty()) return;

		Managed comp = FindComponent(SCR_InventoryStorageManagerComponent);
		if (!comp) return;
		SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(comp);
		if (!storageManager) return;
		Resource resource = Resource.Load(resourceName);

		IEntity eOwner = storageManager.GetOwner();
		if (!resource || !eOwner || eOwner.IsDeleted()) return;

		EntitySpawnParams spawnParams();
		spawnParams.Transform[3] = eOwner.GetOrigin();

		IEntity entity = RL_Utils.SpawnEntityPrefab(resource, spawnParams);
		if (!entity) return;

		EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(entity);
		if (pComp) pComp.SetSpawnSource("fishing", GetCharacterId().ToInt());

		bool insertResult = storageManager.TryInsertItem(entity);
		if (!insertResult) {
			Print("[DeleteDebug] RpcAsk_AddFish");
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
		}

		ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.FISHING, m_iFishingXPPerFish, m_iCharacterXPPerFish);

		jsonData.WriteValue("type", "Caught Fish");
		jsonData.WriteValue("fish", resourceName);
		RpcAsk_PlayerLog("Fishing", jsonData.SaveToString());
	}
}
