class RL_HarvestAction: SCR_ScriptedUserAction {
	[Attribute(desc: "How many should be harvested")]
	private int amount;

	[Attribute(desc: "Item that will be given", category: "General")]
	private ResourceName m_givenItem;

	[Attribute(defvalue: "4", category: "Skill", desc: "XP Category", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_SkillsCategory))]
	private RL_SkillsCategory m_eSkillCategory;

	[Attribute(defvalue: "20", category: "Skill", desc: "XP per item harvested", uiwidget: UIWidgets.Auto)]
	private int m_iXpPerItem;

	[Attribute(defvalue: "3", category: "Skill", desc: "Character XP per item harvested", uiwidget: UIWidgets.Auto)]
	private int m_iCharacterXpPerItem;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Harvest", pUserEntity);
		if (!pOwnerEntity || pOwnerEntity.IsDeleted()) return;

		RL_GrowingComponent grow = RL_Comp<RL_GrowingComponent>.Find(pOwnerEntity);
		if (!grow || !grow.CanHarvest()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		InventoryStorageManagerComponent inv = RL_Comp<InventoryStorageManagerComponent>.Find(pUserEntity);
		if (!inv) return;

		int harvestAmount = amount;
		float quality = 0.2;
		string strainName = string.Empty;
		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(pOwnerEntity);
		if (seedComponent) {
			harvestAmount = seedComponent.GetYield();
			quality = seedComponent.GetQuality();
			strainName = seedComponent.GetStrainName();
		}

		array<RplId> addedItemIds = {};
		int itemsAdded = RL_InventoryUtils.AddAmountWithRplIds(inv, m_givenItem, harvestAmount, addedItemIds, true, "harvest", character.GetCharacterId().ToInt());
		if (itemsAdded > 0) {
			int totalSkillXp = m_iXpPerItem * itemsAdded;
			int totalCharacterXp = m_iCharacterXpPerItem * itemsAdded;
			character.ServerAddSkillXpWithCharacterXp(m_eSkillCategory, totalSkillXp, totalCharacterXp);
		}

		foreach (RplId itemId : addedItemIds) {
			//Print("[RL_HarvestAction] PerformAction foreach loop");
			IEntity harvested = EPF_NetworkUtils.FindEntityByRplId(itemId);
			if (!harvested) continue;

			RL_DrugComponent drugComponent = RL_Comp<RL_DrugComponent>.Find(harvested);
			if (drugComponent) {
				drugComponent.SetDrugInfo(strainName, quality);
				//Replication.BumpMe();
			}

			RL_WeedSeedComponent harvestedSeedComponent = RL_Comp<RL_WeedSeedComponent>.Find(harvested);
			if (harvestedSeedComponent && seedComponent) {
				harvestedSeedComponent.SetIndoorOnly(seedComponent.IsIndoorOnly());
				harvestedSeedComponent.SetQuality(quality);
				harvestedSeedComponent.SetYield(seedComponent.GetYield());
				harvestedSeedComponent.SetGrowSpeedInterval(seedComponent.GetGrowSpeedInterval());
				harvestedSeedComponent.SetColor(seedComponent.GetColor());
				harvestedSeedComponent.ChangeStrainName(strainName);
				//Replication.BumpMe();
			}
		}

		Print("[DeleteDebug] RL_HarvestAction");SCR_EntityHelper.DeleteEntityAndChildren(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !user || user.IsDeleted()) return false;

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
		int harvestAmount = amount;
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(eOwner);
		if (seedComponent) harvestAmount = seedComponent.GetYield();

		outName = string.Format("Harvest %1x %2", harvestAmount, RL_ResourceUtils.GetDisplayNameFromResource(m_givenItem));
		return true;
	}
}
