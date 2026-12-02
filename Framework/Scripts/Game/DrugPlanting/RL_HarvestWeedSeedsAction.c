class RL_HarvestWeedSeedsAction: SCR_ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Harvest Seeds", pUserEntity);
		if (!pOwnerEntity || pOwnerEntity.IsDeleted()) return;

		RL_GrowingComponent grow = RL_Comp<RL_GrowingComponent>.Find(pOwnerEntity);
		if (!grow || !grow.CanHarvest()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		InventoryStorageManagerComponent inv = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!inv) return;

		RL_WeedSeedComponent plantSeedComponent = RL_Comp<RL_WeedSeedComponent>.Find(pOwnerEntity);
		if (!plantSeedComponent) return;

		ResourceName seedBagPrefab = "{6A7E0BA984422860}Prefabs/DrugPlanting/Weed/Weed_Seed_Bag.et";
		array<RplId> addedItemIds = {};
		int itemsAdded = RL_InventoryUtils.AddAmountWithRplIds(inv, seedBagPrefab, 1, addedItemIds, true, "harvest", character.GetCharacterId().ToInt());

		if (itemsAdded > 0) {
			foreach (RplId itemId : addedItemIds) {
				//Print("[RL_HarvestWeedSeedsAction] PerformAction foreach loop");
				IEntity seedBag = EPF_NetworkUtils.FindEntityByRplId(itemId);
				if (!seedBag) continue;

				RL_WeedSeedComponent seedBagComponent = RL_Comp<RL_WeedSeedComponent>.Find(seedBag);
				if (seedBagComponent) {
					seedBagComponent.SetIndoorOnly(plantSeedComponent.IsIndoorOnly());
					seedBagComponent.SetQuality(plantSeedComponent.GetQuality());
					seedBagComponent.SetYield(plantSeedComponent.GetYield());
					seedBagComponent.SetGrowSpeedInterval(plantSeedComponent.GetGrowSpeedInterval());
					seedBagComponent.SetColor(plantSeedComponent.GetColor());
					seedBagComponent.ChangeStrainName(plantSeedComponent.GetStrainName());
				}

				RL_SeedBagGadgetComponent gadgetComponent = RL_Comp<RL_SeedBagGadgetComponent>.Find(seedBag);
				if (gadgetComponent) gadgetComponent.SetSeedCount(2);
			}
		}

		Print("[DeleteDebug] RL_HarvestWeedSeedsAction");SCR_EntityHelper.DeleteEntityAndChildren(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		RL_GrowingComponent grow = RL_Comp<RL_GrowingComponent>.Find(eOwner);
		if (!grow) return false;
		if (grow.CanHarvest()) return true;

		int currentStage = grow.GetGrowthStage();
		int maxStage = grow.GetMaxGrowthStage();
		string progressText = string.Format("Not ready - Stage %1/%2", currentStage + 1, maxStage);

		if (grow.IsWatered()) progressText += " [Watered]";

		SetCannotPerformReason(progressText);
		return false;
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Harvest Seeds";
		return true;
	}
}
