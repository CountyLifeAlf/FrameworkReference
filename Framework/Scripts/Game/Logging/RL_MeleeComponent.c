modded class SCR_MeleeComponent
{
	private const string KNOCKOUT_SPECIALIST_PERK_ID = "KNOCKOUT_SPECIALIST";
	private const int RANDOM_AXE_DAMAGE_DIFF = 15;

    //override just to hijack tree destruction
    override protected void HandleDamageDelayed()
	{
		if (!m_MeleeHitData) return;

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		SCR_ChimeraCharacter attackerCharacter = SCR_ChimeraCharacter.Cast(eOwner);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(m_MeleeHitData.m_Entity);
		if (!RL_Utils.WithinDistance(attackerCharacter, targetCharacter, 2)) return;

		if (targetCharacter && targetCharacter != eOwner && !targetCharacter.IsDeleted())
		{
			if (CanMeleeStun(attackerCharacter))
			{
				HandleCharacterMeleeStun(targetCharacter);
				return;
			}
		}

		if (m_MeleeHitData.m_Bayonet && m_MeleeHitData.m_Entity)
		{
			SCR_BayonetComponent bayonet = RL_Comp<SCR_BayonetComponent>.Find(m_MeleeHitData.m_Bayonet);
			if (bayonet && SCR_ChimeraCharacter.Cast(m_MeleeHitData.m_Entity))
				bayonet.AddBloodToBayonet();
			
			SCR_BayonetEffectComponent effectComponent = RL_Comp<SCR_BayonetEffectComponent>.Find(m_MeleeHitData.m_Bayonet);
			if (effectComponent)
				effectComponent.OnImpact(
					m_MeleeHitData.m_Entity,
					m_MeleeHitData.m_fDamage,
					m_MeleeHitData.m_vHitPosition,
					m_MeleeHitData.m_vHitNormal,
					m_MeleeHitData.m_SurfaceProps);
		}
		
		vector hitPosDirNorm[3];
		hitPosDirNorm[0] = m_MeleeHitData.m_vHitPosition;
		hitPosDirNorm[1] = m_MeleeHitData.m_vHitDirection;
		hitPosDirNorm[2] = m_MeleeHitData.m_vHitNormal;
		
		RL_MeleeWeaponType meleeType = RL_MeleeWeaponType.GENERIC;
		if(m_MeleeWeaponProperties)
		{
			meleeType = m_MeleeWeaponProperties.GetMeleeWeaponType();
		}

		// hijack melee to logging trees
		SCR_DestructibleEntity destructibleEntity = SCR_DestructibleEntity.Cast(m_MeleeHitData.m_Entity);
		if(meleeType == RL_MeleeWeaponType.AXE || meleeType == RL_MeleeWeaponType.PICKAXE)
		{
			if (!destructibleEntity || !m_MeleeHitData.m_Weapon) return;
			RL_LoggingTree loggingTree = RL_LoggingTree.Cast(destructibleEntity);
			if(loggingTree && meleeType == RL_MeleeWeaponType.AXE)
			{
				float axeDamage = CalculateAxeDamage(loggingTree);
				if(axeDamage < 1) return;
				destructibleEntity.HandleDamage(EDamageType.MELEE, axeDamage, hitPosDirNorm);
			}
			return;
		}
		
		// check if the entity is destructible entity
		if (destructibleEntity)
		{
			destructibleEntity.HandleDamage(EDamageType.MELEE, m_MeleeHitData.m_fDamage, hitPosDirNorm);
			return;
		}

		// check if the entity has the damage manager component
		HitZone hitZone;
		SCR_DamageManagerComponent damageManager = SearchHierarchyForDamageManager(m_MeleeHitData.m_Entity, hitZone);
		if (!hitZone || !damageManager)
			return;
		IEntity eDmOwner = damageManager.GetOwner();
		if (!eDmOwner || eDmOwner.IsDeleted()) return;

		SCR_DamageContext context = new SCR_DamageContext(EDamageType.MELEE, m_MeleeHitData.m_fDamage, hitPosDirNorm, 
			eDmOwner, hitZone, Instigator.CreateInstigator(eOwner), 
			m_MeleeHitData.m_SurfaceProps, m_MeleeHitData.m_iColliderIndex, m_MeleeHitData.m_iNodeIndex);

		if (m_MeleeHitData.m_Bayonet)
			context.damageSource = m_MeleeHitData.m_Bayonet;
		else
			context.damageSource = m_MeleeHitData.m_Weapon;

		if (m_MeleeHitData.m_Bayonet)
			context.damageSource = m_MeleeHitData.m_Bayonet;
		else
			context.damageSource = m_MeleeHitData.m_Weapon;
		
		context.damageEffect = new SCR_MeleeDamageEffect();
		damageManager.HandleDamage(context);
	}

	protected bool CanMeleeStun(SCR_ChimeraCharacter attacker)
	{
		if (!attacker || RL_PerksUtils.GetTier(attacker, KNOCKOUT_SPECIALIST_PERK_ID) < 1)
			return false;

		return IsMeleeStunFromPrimarySlotWeapon();
	}

	protected bool IsMeleeStunFromPrimarySlotWeapon()
	{
		if (!m_MeleeHitData || !m_MeleeHitData.m_Weapon) return false;
		WeaponComponent weapon = WeaponComponent.Cast(m_MeleeHitData.m_Weapon.FindComponent(WeaponComponent));
		if (!weapon) return false;
		return weapon.GetWeaponSlotType() == "primary";
	}

	protected void HandleCharacterMeleeStun(notnull SCR_ChimeraCharacter target)
	{
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(target.FindComponent(SCR_CharacterControllerComponent));
		if (controller && controller.GetLifeState() == ECharacterLifeState.DEAD || target.IsInVehicle()) return;

		SCR_CharacterDamageManagerComponent targetDmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(target);
		if (!targetDmc || targetDmc.IsWaitingForCpr()) return;

		target.ApplyStunDamage(RL_StunType.MELEE_KNOCKOUT);
	}

	protected float CalculateAxeDamage(RL_LoggingTree loggingTree)
	{
		IEntity owner = GetOwner();
		if(!owner || !loggingTree || owner.IsDeleted()) return 0;

		// Check if player has required skills
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if(!character || !character.IsValidCharacter()) return 0;

		ResourceName axePrefab = SCR_ResourceNameUtils.GetPrefabName(m_MeleeHitData.m_Weapon);
		if(!loggingTree.IsAllowedAxe(axePrefab))
		{
			Print(string.Format("[AxeDebug] Axe Not Allowed axePrefab=%1 loggingTree=%2", axePrefab, loggingTree));
			character.Notify("Axe Not Allowed", "LOGGING");

			return 0;
		}

		array<ref RL_CraftingSkillRequirement> requiredSkills = loggingTree.GetRequiredSkills();
		if (!RL_SkillsUtils.CheckSkillRequirements(character, requiredSkills))
		{
			Print(string.Format("[AxeDebug] Skill Requirements Not Met for axePrefab=%1", axePrefab));
			character.Notify("Skill Requirements Not Met", "LOGGING");

			return 0;
		}
		
		float baseDamage = m_MeleeHitData.m_fDamage;
		baseDamage *= RL_PerksUtils.GetBonusMultiplier(character, "CLEAN_SWING", {0.10, 0.20});
		float randomDiff = Math.Round(Math.RandomFloat(-RANDOM_AXE_DAMAGE_DIFF,RANDOM_AXE_DAMAGE_DIFF));
		float finalDamage = baseDamage + randomDiff;
		float newHealth = loggingTree.GetCurrentHealth() - finalDamage;
		if(newHealth <= 0 && loggingTree.GetCurrentHealth() > 0)
		{
			loggingTree.GiveLogs(character);
		} else {
			character.Notify(string.Format("Damage %1 of %2 remaining", loggingTree.GetCurrentHealth(), loggingTree.GetMaxHealth()), "LOGGING");
		}

		PrintFormat("[AxeDebug] Health %1/%2, Damage Base %3 + %4 = Final  %5", loggingTree.GetCurrentHealth(), loggingTree.GetMaxHealth(), baseDamage, randomDiff, finalDamage );

		return baseDamage;
	}
}
