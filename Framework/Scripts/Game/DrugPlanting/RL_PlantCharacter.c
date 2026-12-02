modded class SCR_ChimeraCharacter {
	void SpawnPlantingSpot(RplId seedBagRplId, vector spawnPos, string groundMaterial) {
		Rpc(RpcAsk_SpawnPlantingSpot, seedBagRplId, spawnPos, groundMaterial);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SpawnPlantingSpot(RplId seedBagRplId, vector spawnPos, string groundMaterial) {
		RL_Utils.LogRpcAsk("RpcAsk_SpawnPlantingSpot", this);
		if (!Replication.IsServer() || IsDeleted() || IsSpamming()) return;

		IEntity seedBagEntity = EPF_NetworkUtils.FindEntityByRplId(seedBagRplId);
		if (!seedBagEntity) return;
		vector characterOrigin = GetOrigin();

		CharacterControllerComponent characterController = GetCharacterController();
		if (characterController) {
			IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			if (leftHandItem != seedBagEntity) {
				Print("[RL_PlantCharacter] RpcAsk_SpawnPlantingSpot invalid item cid=" + GetCharacterId());
				JsonSaveContext jsonData = new JsonSaveContext();
				jsonData.WriteValue("location", characterOrigin.ToString());
				jsonData.WriteValue("type", "SpawnPlantingSpot invalid item");
				RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
				return;
			}
		}

		float distance = vector.Distance(characterOrigin, spawnPos);
		if (distance > 3) {
			Print("[RL_PlantCharacter] RpcAsk_SpawnPlantingSpot too far from entity cid=" + GetCharacterId());
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", characterOrigin.ToString());
			jsonData.WriteValue("type", "SpawnPlantingSpot failed distance");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(seedBagEntity);
		if(!seedComponent) return;

		RL_SeedBagGadgetComponent seedGadget = RL_Comp<RL_SeedBagGadgetComponent>.Find(seedBagEntity);
		if(!seedGadget || seedGadget.IsEmpty()) return;
		
		ResourceName plantingSpotPrefab = seedGadget.GetPlantingSpotPrefab();
		if (plantingSpotPrefab.IsEmpty()) return;

		string strainName = "Unknown Strain";
		float quality = 0.2;
		int yield = 1;
		int growSpeedInterval = 420;
		bool indoorOnly = false;
		string color = "green";

		strainName = seedComponent.GetStrainName();
		quality = seedComponent.GetQuality();
		yield = seedComponent.GetYield();
		growSpeedInterval = seedComponent.GetGrowSpeedInterval();
		indoorOnly = seedComponent.IsIndoorOnly();
		color = seedComponent.GetColor();
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted()) return;

		vector outWaterSurfacePoint;
		EWaterSurfaceType outType;
		vector transformWS[4];
		vector obbExtents;
		BaseWorld world = GetGame().GetWorld();
		if (world && ChimeraWorldUtils.TryGetWaterSurface(world, spawnPos, outWaterSurfacePoint, outType, transformWS, obbExtents))
		{
			character.Notify("You cannot plant seeds underwater.", "PLANT SEEDS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_EntityLocationManager npcManager = RL_EntityLocationManager.GetInstance();
		if (npcManager)
		{
			float distanceToDealer = npcManager.GetDistanceToEntityType(characterOrigin, ELocationEntityType.DEALER);
			float distanceToWeedProcessor = npcManager.GetDistanceToEntityType(characterOrigin, ELocationEntityType.WEED_PROCESSOR);
			if (distanceToDealer < 500 || distanceToWeedProcessor < 2000)
			{
				character.Notify("You cannot plant seeds within 2000m of a processor, within 500m of a dealer.", "PLANT SEEDS", 5, RL_NotificationType.ERROR);
				return;
			}
		}
		
		Resource plantingSpotResource = Resource.Load(plantingSpotPrefab);
		if (!plantingSpotResource)
			return;
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = spawnPos;
		spawnParams.Transform = transform;
		spawnParams.TransformMode = ETransformMode.WORLD;
		
		IEntity plantingSpot = RL_Utils.SpawnEntityPrefab(plantingSpotResource, spawnParams);
		if (!plantingSpot)
			return;

		RL_WeedSeedComponent plantedSeedComponent = RL_Comp<RL_WeedSeedComponent>.Find(plantingSpot);
		if (plantedSeedComponent) {
			plantedSeedComponent.SetIndoorOnly(indoorOnly);
			plantedSeedComponent.SetQuality(quality);
			plantedSeedComponent.SetYield(yield);
			plantedSeedComponent.SetGrowSpeedInterval(growSpeedInterval);
			plantedSeedComponent.SetColor(color);
			plantedSeedComponent.ChangeStrainName(strainName);
		}

		RL_GrowingComponent growComponent = RL_Comp<RL_GrowingComponent>.Find(plantingSpot);
		if (growComponent) {
			growComponent.SetGrowthInterval(growSpeedInterval);
		}
		
		seedGadget.UseSeed();
		if (seedGadget.IsEmpty()) {
			InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(seedBagEntity);
			if(invManager)
			{
				EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(seedBagEntity);
				if(pComp) pComp.SetDeletionSource("place");
				invManager.TryDeleteItem(seedBagEntity);
			} else {
				Print("[DeleteDebug] RpcAsk_SpawnPlantingSpot");SCR_EntityHelper.DeleteEntityAndChildren(seedBagEntity);
			}
		}
	}
}