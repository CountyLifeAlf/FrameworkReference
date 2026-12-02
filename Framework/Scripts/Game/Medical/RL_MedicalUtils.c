sealed class RL_MedicalUtils
{
	static bool IsAlive(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return false;
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return false;
		if (controller.GetLifeState() != ECharacterLifeState.ALIVE) return false;
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(entity);
		if (dmc && dmc.IsWaitingForCpr()) return false;
		return true;
	}

	static bool IsWaitingForCpr(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return false;
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return false;
		if (controller.GetLifeState() == ECharacterLifeState.DEAD) return false;
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(entity);
		if (dmc && dmc.IsWaitingForCpr()) return true;
		return false;
	}

	static void Heal(SCR_CharacterDamageManagerComponent damageMgr, float newHealth = 1, float newBlood = 1, bool revive = false, bool localonly = false, bool medicRevive = false, bool force = false)
	{
		if (!damageMgr)
			return;

		if (force && damageMgr.DontAllowRevive()) return;

		damageMgr.RemoveAllBleedings();

		if (Replication.IsServer()) {
			RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(damageMgr.GetOwner());
			if (metabolism && metabolism.HasMissingKidney() && newHealth > 0.75) newHealth = 0.75;
		}

		HitZone healthZone = damageMgr.GetHitZoneByName("Health");
		if (healthZone)
			healthZone.SetHealth(newHealth);

		SCR_CharacterBloodHitZone bloodZone = SCR_CharacterBloodHitZone.Cast(damageMgr.GetHitZoneByName("Blood"));
		if (bloodZone)
			bloodZone.SetHealth(newBlood);

		// Heal remaining damage over time
		array<EDamageType> damageTypes = {};
		SCR_Enum.GetEnumValues(EDamageType, damageTypes);

		foreach (EDamageType type : damageTypes)
		{
			//Print("[RL_MedicalUtils] Heal foreach loop");

			if (damageMgr.IsDamagedOverTime(type))
				damageMgr.RemoveDamageOverTime(type);
		}
		array<HitZone> hitZones = {};
		damageMgr.GetAllHitZonesInHierarchy(hitZones);

		// Fix hitzones
		//ECharacterHitZoneGroup group;
		foreach (HitZone hitZone : hitZones)
		{
			//Print("[RL_MedicalUtils] Heal foreach loop 2");
			//group = hitZone.GetHitZoneGroup();
			//if (group == ECharacterHitZoneGroup.LEFTLEG || group == ECharacterHitZoneGroup.RIGHTLEG)
			//	continue;
			if (hitZone && hitZone.GetDamageState() != EDamageState.UNDAMAGED && hitZone.GetHealthScaled() < newHealth)
				hitZone.SetHealthScaled(newHealth);
		}
		if(!revive || !damageMgr.GetOwner())
			return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(damageMgr.GetOwner());
		if(!character || character.IsDeleted()) return;

		if(Replication.IsServer() && !localonly)
		{
			Print("Medic Utils Heal Server");
			damageMgr.ServerResetCprProps(false, medicRevive);
			character.AskOwnerToHeal(newHealth, newBlood, revive, true);
			character.HideInjuryBlurFromServer();

		}
		ForceConsciousness(character, damageMgr);

	}
	static void ForceConsciousness(SCR_ChimeraCharacter character, SCR_CharacterDamageManagerComponent damageMgr)
	{
		if (!character || character.IsDeleted()) return;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || !damageMgr) return;

		if (controller.GetLifeState() == ECharacterLifeState.ALIVE) return;

		SCR_CharacterResilienceHitZone resilienceHZ = damageMgr.GetResilienceHitZone();
		if (resilienceHZ) resilienceHZ.SetHealthScaled(1.0);

		controller.SetUnconscious(false);
		//B_ResetBleedoutTimer();
		damageMgr.UpdateConsciousness();
	}
}
