modded class SCR_ChimeraCharacter {
	protected static const int CPR_EMS_REVIVE_XP = 150;
	protected static const float CPR_CIV_REVIVE_CHANCE  = 0.045;
	protected static const float CPR_EMS_REVIVE_CHANCE = 0.90;
	protected static const float CPR_HEALTH_ON_REVIVE = 1;
	protected static const float CPR_BLOOD_ON_REVIVE = 1;
	protected static const int CPR_EMS_REVIVE_COST = 500;
	protected static const int CPR_EMS_REVIVE_COST_MIN_BANK = 2000;
	protected static const int CPR_ATTEMPT_COOLDOWN = 2;
	protected static const float CPR_MAX_DISTANCE = 5.0;
	protected static const int CPR_TIME_EXTENSION_SECONDS = 120;
	protected static const int m_iCPR_TIME_MIN_SECONDS = 120;

	protected static const string CPR_PREFAB = "{C0414DFFC375045F}Prefabs/RL_CPRKIt.et";

	protected int m_iLastCprAttemptTime = 0;

	void CprSkillCheckSuccess(RplId ownerRplId) {
		Rpc(RpcAsk_CprSkillCheckSuccess, ownerRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CprSkillCheckSuccess(RplId ownerRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_CprSkillCheckSuccess", this);
		if (IsDeleted()) return;

		int now = System.GetUnixTime();
		if (now - m_iLastCprAttemptTime < CPR_ATTEMPT_COOLDOWN) return;
		m_iLastCprAttemptTime = now;

		IEntity ownerEntity = EPF_NetworkUtils.FindEntityByRplId(ownerRplId);
		if (!ownerEntity) return;
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(ownerEntity);
		if (!ownerCharacter || ownerCharacter == this) return;

		if (vector.Distance(GetOrigin(), ownerEntity.GetOrigin()) > CPR_MAX_DISTANCE) return;

		SCR_CharacterControllerComponent ownerController = RL_Comp<SCR_CharacterControllerComponent>.Find(ownerEntity);
		if (!ownerController || ownerController.GetLifeState() != ECharacterLifeState.INCAPACITATED) return;

		SCR_CharacterDamageManagerComponent ownerDmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(ownerEntity);
		if (!ownerDmc || !ownerDmc.IsWaitingForCpr()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(this);
		if (!userCharacter) return;

		bool isMedic = IsMedic();
		int emsOnline = RL_Utils.GetEMSOnlineCount();
		float reviveChance = CPR_CIV_REVIVE_CHANCE;
		if (isMedic)
			reviveChance = CPR_EMS_REVIVE_CHANCE;
		else if (emsOnline == 0)
			reviveChance = 0.1;

		reviveChance += RL_PerksUtils.GetFlatBonus(this, "CPR_TRAINING", {0.01, 0.02, 0.03});

		if (!isMedic && now - ownerDmc.GetDeathTime() < m_iCPR_TIME_MIN_SECONDS) reviveChance = 0.00001;

		userCharacter.RonaSpread(ownerCharacter);

		float roll = Math.RandomFloat01();
		if (roll > reviveChance) {
			Notify("Failed to perform CPR, try again", "CPR", 5, RL_NotificationType.ERROR);
			return;
		}

		bool shouldRevive = isMedic || emsOnline == 0;
		bool consumedCprPrefab = false;

		if (!shouldRevive) {
			consumedCprPrefab = TryConsumeCprPrefab(this);
			shouldRevive = consumedCprPrefab;
		}

		if (!shouldRevive) {
			if (!ownerDmc.ExtendCprTime(CPR_TIME_EXTENSION_SECONDS)) {
				Notify("CPR failed - patient cannot be stabilized any longer", "CPR", 5, RL_NotificationType.ERROR);
				return;
			}

			Notify("CPR successful - patient downed time extended", "CPR", 5, RL_NotificationType.SUCCESS);
			ownerCharacter.Notify("CPR was performed - your downed time was extended", "CPR", 5, RL_NotificationType.SUCCESS);
			return;
		}

		RL_MedicalUtils.Heal(ownerDmc, CPR_HEALTH_ON_REVIVE, CPR_BLOOD_ON_REVIVE, true, false, IsMedic());

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(ownerEntity);
		if (metabolism && metabolism.GetFoodLevel() < 0.1) metabolism.SetFoodLevel(0.1);
		if (metabolism && metabolism.GetThirstLevel() < 0.1) metabolism.SetThirstLevel(0.1);

		ownerCharacter.ResetStunValue();

		if (ownerDmc.GetDeathId() != "") {
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("death_id", ownerDmc.GetDeathId());
			jsonData.WriteValue("revive_cid", GetCharacterId());
			jsonData.WriteValue("revive_name", GetCharacterName());
			PlayerLog("Revive", jsonData.SaveToString());
			ownerDmc.ResetDeathId();
		}

		if (IsMedic() && ownerCharacter.GetBank() >= CPR_EMS_REVIVE_COST_MIN_BANK && CPR_EMS_REVIVE_COST > 0) {
			ownerCharacter.ServerTransactMoney(ownerCharacter.GetCharacterId(), 0, -CPR_EMS_REVIVE_COST, this, "ReviveCost");
			ServerTransactMoney(GetCharacterId(), 0, CPR_EMS_REVIVE_COST, this, "ReviveBonus");
			ownerCharacter.Notify(string.Format("You have been charged $%1 for a medical revive", CPR_EMS_REVIVE_COST), "CPR", 5, RL_NotificationType.WARNING);
			Notify(string.Format("You have received $%1 for reviving", CPR_EMS_REVIVE_COST), "CPR", 5, RL_NotificationType.SUCCESS);
		}

		if (IsMedic()) ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, CPR_EMS_REVIVE_XP);

		if (consumedCprPrefab) Notify("CPR kit consumed for full revive", "CPR", 5, RL_NotificationType.SUCCESS);

		if (metabolism && metabolism.HasMissingKidney()) ownerCharacter.Notify("You are missing a kidney", "MEDICAL", 5, RL_NotificationType.WARNING);
	}

	protected bool TryConsumeCprPrefab(SCR_ChimeraCharacter character) {
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;
		if (RL_InventoryUtils.GetAmount(inventoryManager, CPR_PREFAB, true) <= 0) return false;

		return RL_InventoryUtils.RemoveAmount(inventoryManager, CPR_PREFAB, 1, "cpr", true) >= 1;
	}

	void Heal(float newHealth = 1, float newBlood = 1) {
		Rpc(RpcAsk_Heal, newHealth, newBlood);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Heal(float newHealth, float newBlood) {
		RL_Utils.LogRpcAsk("RpcAsk_Heal", this);
		if (newHealth < 0.02 || newBlood < 0.02) return;
		if (IsDeleted()) return;
		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if(!damageMgr) return;
		RL_MedicalUtils.Heal(damageMgr, newHealth, newBlood);
	}

	void AskOwnerToHeal(float newHealth = 1, float newBlood = 1, bool revive = false, bool localonly = false) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_Heal, newHealth, newBlood, revive, localonly);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Heal(float newHealth, float newBlood, bool revive, bool localonly) {
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_Heal");
		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if (!damageMgr) return;
		if (revive && damageMgr) damageMgr.SetRespawned(true);
		RL_MedicalUtils.Heal(damageMgr, newHealth, newBlood, false, localonly);
	}

	void AskForceUnconsciousness() {
		Rpc(RpcAsk_ForceUnconsciousness);
	}

	protected static const int m_iMaxForceUnconCalls = 10, m_iMaxForceUnconCallsResetTime = 3;
	protected int m_iCurrentUnconCalls = 0;
	protected int m_iNextAllowedUnconTimestamp = 0;

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ForceUnconsciousness() {
		if (IsDeleted()) return;
		int timestamp = System.GetUnixTime();
		if (timestamp > m_iNextAllowedUnconTimestamp) {
			m_iNextAllowedUnconTimestamp = timestamp + m_iMaxForceUnconCallsResetTime;
			m_iCurrentUnconCalls = 0;
		}

		m_iCurrentUnconCalls++;
		if (m_iCurrentUnconCalls > m_iMaxForceUnconCalls) return;
		Print("[RpcAsk_ForceUnconsciousness] Call #" + m_iCurrentUnconCalls + " for cid=" + GetCharacterId() + " name=" + GetCharacterName());
		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if (damageMgr) damageMgr.ForceUnconsciousness();
	}
}
