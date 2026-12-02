modded class SCR_ChimeraCharacter {
	void SpawnCampfire(int gadgetRplId, vector spawnPos, vector spawnAngles) {
		Rpc(RpcAsk_SpawnCampfire, gadgetRplId, spawnPos, spawnAngles);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SpawnCampfire(int gadgetRplId, vector spawnPos, vector spawnAngles) {
		RL_Utils.LogRpcAsk("RpcAsk_SpawnCampfire", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		if(IsDeleted()) return;
		IEntity campfireKitEntity = EPF_NetworkUtils.FindEntityByRplId(gadgetRplId);
		if (!campfireKitEntity || campfireKitEntity.IsDeleted()) return;

		RL_HeroinCampfireKitGadgetComponent kitComponent = RL_Comp<RL_HeroinCampfireKitGadgetComponent>.Find(campfireKitEntity);
		if (!kitComponent) return;

		ResourceName prefabToPlace = kitComponent.GetCampfirePrefab();
		if (prefabToPlace.IsEmpty()) return;

		vector characterOrigin = GetOrigin();

		CharacterControllerComponent characterController = GetCharacterController();
		if (characterController) {
			IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			if (leftHandItem != campfireKitEntity) {
				Print("[RL_CampfireCharacter] RpcAsk_SpawnCampfire invalid item cid=" + GetCharacterId());
				JsonSaveContext jsonData = new JsonSaveContext();
				jsonData.WriteValue("location", characterOrigin.ToString());
				jsonData.WriteValue("type", "SpawnCampfire invalid item");
				RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
				return;
			}
		}

		float distance = vector.Distance(characterOrigin, spawnPos);
		if (distance > 5) {
			Print("[RL_CampfireCharacter] RpcAsk_SpawnCampfire too far from entity cid=" + GetCharacterId());
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", characterOrigin.ToString());
			jsonData.WriteValue("type", "SpawnCampfire failed distance");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		RL_EntityLocationManager npcManager = RL_EntityLocationManager.GetInstance();
		if (npcManager) {
			//Print("[RL_CampfireCharacter] RpcAsk_SpawnCampfire GetOrigin");
			float distanceToDealer = npcManager.GetDistanceToEntityType(characterOrigin, ELocationEntityType.DEALER);
			float distanceToProcessor = npcManager.GetDistanceToEntityType(characterOrigin, ELocationEntityType.HEROIN_PROCESSOR);
			if (distanceToDealer < 500 || distanceToProcessor < 500) {
				Notify("You cannot cook heroin within 500m of the processor, within 500m of a dealer.", "CAMPFIRE", 5, RL_NotificationType.ERROR);
				return;
			}
		}

		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(campfireKitEntity);
		if(invManager) {
			invManager.TryDeleteItem(campfireKitEntity);
		} else {
			Print("[DeleteDebug] RpcAsk_SpawnCampfire");SCR_EntityHelper.DeleteEntityAndChildren(campfireKitEntity);
		}

		Resource campfireResource = Resource.Load(prefabToPlace);
		if (!campfireResource) return;

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = spawnPos;
		spawnParams.Transform = transform;
		spawnParams.TransformMode = ETransformMode.WORLD;

		IEntity campfire = RL_Utils.SpawnEntityPrefab(campfireResource, spawnParams);
		if (!campfire) return;

		if (campfire.GetPhysics()) campfire.GetPhysics().SetActive(true);

		Notify("Campfire placed", "CAMPFIRE", 5, RL_NotificationType.SUCCESS);
	}
}
