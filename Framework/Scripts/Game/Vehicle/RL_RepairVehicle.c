class RL_RepairVehicleAction : RL_ProgressBarAction {
	protected Vehicle m_Vehicle;
	protected SCR_VehicleDamageManagerComponent m_VehicleDamageManager;
	protected SCR_BaseCompartmentManagerComponent m_CompartmentManager;

	protected static const string REPAIR_KIT_PREFAB = "{33B2DFDCD0EBA3DB}Prefabs/Items/Equipment/Kits/RepairKit_01/RepairKit_01_wrench.et";
	protected static const string m_sDPWRepairKit = "{C04FC9152F073A4F}Prefabs/Items/Equipment/DPW/DPW_Drill.et", m_sDPWRepairSound = "SOUND_IMPACTGUN";
	protected static const int REPAIR_TIME_WITH_DPWKIT = 1500;
	protected static const int REPAIR_TIME_WITH_KIT = 30000; // 30 seconds
	protected static const int REPAIR_TIME_WITHOUT_KIT = 360000; // 6 minutes
	protected static const int REPAIR_CHARACTER_XP_WITH_DPWKIT = 10;
	protected static const int REPAIR_CHARACTER_XP_WITH_KIT = 20;
	protected static const int REPAIR_CHARACTER_XP_WITHOUT_KIT = 150;

	protected int GetRepairTime(bool hasRepairKit, SCR_ChimeraCharacter character = null) {
		if (HasRequiredRepairKitInHandDPW(character)) return REPAIR_TIME_WITH_DPWKIT;

		int baseTime;
		string perkId;
		if (hasRepairKit) {
			baseTime = REPAIR_TIME_WITH_KIT;
			perkId = "REPAIR_KIT_EXPERT";
		} else {
			baseTime = REPAIR_TIME_WITHOUT_KIT;
			perkId = "EFFICIENT_REPAIRS";
		}

		float multiplier = RL_PerksUtils.GetReductionMultiplier(character, perkId, {0.20});
		return Math.Round(baseTime * multiplier);
	}

	protected int GetRepairCharacterXp(bool hasRepairKit, bool hasDPWRepairKit) {
		if (hasDPWRepairKit) return REPAIR_CHARACTER_XP_WITH_DPWKIT;
		if (hasRepairKit) return REPAIR_CHARACTER_XP_WITH_KIT;

		return REPAIR_CHARACTER_XP_WITHOUT_KIT;
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		super.Init(pOwnerEntity, pManagerComponent);

		m_Vehicle = Vehicle.Cast(pOwnerEntity);
		if (m_Vehicle) {
			m_VehicleDamageManager = RL_Comp<SCR_VehicleDamageManagerComponent>.Find(m_Vehicle);
			m_CompartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(m_Vehicle);
		}

		m_fProgressTime = REPAIR_TIME_WITHOUT_KIT;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Repairing Vehicle";
	}

	override void OnActionStart(IEntity pUserEntity) {
		super.OnActionStart(pUserEntity);

		if (Replication.IsServer()) {
			SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
			if (userCharacter && HasRequiredRepairKitInHandDPW(userCharacter)) userCharacter.PlayCommonSoundWorld(m_sDPWRepairSound);
		}
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Repair Vehicle", pUserEntity);
		if (!Replication.IsServer()) return;
		if (!m_Vehicle) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;

		bool hasDPWRepairKit = HasRequiredRepairKitInHandDPW(userCharacter);
		bool hasRepairKit = HasRequiredRepairKit(userCharacter);
		if (!hasDPWRepairKit && hasRepairKit && Math.RandomFloat01() <= 0.3) {
			if (!ConsumeRepairKit(userCharacter)) {
				userCharacter.Notify("Failed to use repair kit", "REPAIR", 5, RL_NotificationType.ERROR);
				return;
			}

			if (RL_PerksUtils.RollPerkChance(userCharacter, "REPAIR_KIT_SAVER", {0.20})) {
				RL_InventoryUtils.AddAmount(userCharacter, REPAIR_KIT_PREFAB, 1, true, "perk_repair_kit_saver", userCharacter.GetCharacterId().ToInt());
				userCharacter.Notify("Frugal Mechanic - kit refunded", "REPAIR", 5, RL_NotificationType.SUCCESS);
			}
		}

		if (m_VehicleDamageManager) {
			m_VehicleDamageManager.FullHeal(true);
			userCharacter.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, GetRepairCharacterXp(hasRepairKit, hasDPWRepairKit));
			if (hasRepairKit || hasDPWRepairKit)
				userCharacter.Notify("Vehicle successfully repaired with repair kit", "REPAIR", 5, RL_NotificationType.SUCCESS);
			else
				userCharacter.Notify("Vehicle successfully repaired manually", "REPAIR", 5, RL_NotificationType.SUCCESS);
		} else {
			userCharacter.Notify("Could not repair vehicle", "REPAIR", 5, RL_NotificationType.ERROR);
		}
	}

	protected bool HasRequiredRepairKitInHandDPW(SCR_ChimeraCharacter character) {
		if (character && !character.IsDeleted() && character.IsDpw()) {
			CharacterControllerComponent characterController = character.GetCharacterController();
			if (characterController) {
				IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
				if (leftHandItem && SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == m_sDPWRepairKit) return true;
			}
		}
		return false;
	}

	protected bool HasRequiredRepairKit(SCR_ChimeraCharacter character) {
		if (!character || character.IsDeleted()) return false;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;

		int amountInInventory = RL_InventoryUtils.GetAmount(inventoryManager, REPAIR_KIT_PREFAB);
		return (amountInInventory >= 1);
	}

	protected bool ConsumeRepairKit(SCR_ChimeraCharacter character) {
		if (!character || character.IsDeleted()) return false;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;

		int removedAmount = RL_InventoryUtils.RemoveAmount(inventoryManager, REPAIR_KIT_PREFAB, 1);
		return (removedAmount >= 1);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Repair Vehicle";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		if (!m_Vehicle) {
			SetCannotPerformReason("Vehicle component not found");
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) {
			SetCannotPerformReason("No user");
			return false;
		}

		if (!RL_Utils.CanPerformAction(user)) {
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}

		if (!m_VehicleDamageManager || !m_VehicleDamageManager.CanBeHealed()) {
			SetCannotPerformReason("Vehicle cannot be repaired");
			return false;
		}

		bool hasRepairKit = HasRequiredRepairKit(userCharacter);
		bool hasDPWRepairKit = HasRequiredRepairKitInHandDPW(userCharacter);
		m_fProgressTime = GetRepairTime(hasRepairKit, userCharacter);

		if (hasRepairKit || hasDPWRepairKit) {
			m_sProgressText = "Repairing Vehicle";
		} else {
			m_sProgressText = "Repairing Vehicle (no repair kit)";
		}

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
}
