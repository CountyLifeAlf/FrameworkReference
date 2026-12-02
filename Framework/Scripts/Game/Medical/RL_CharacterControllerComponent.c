modded class SCR_CharacterControllerComponent
{

	protected static const float PREVENT_DROWNING_CHECK_INTERVAL = 1.0;
	protected float m_fPreventDrowningCheckCooldown = 0;
	protected bool m_bHasPreventDrowningCached = false;

	sealed void DoRestrainPlayer() {
		SCR_ChimeraCharacter char = RL_Utils.GetLocalCharacter();
		if (char && !char.IsDeleted()) char.RpcDo_RestrainPlayer(true, true);
	}
	override void OnConsciousnessChanged(bool conscious)
	{
		Print("--------- OnConsciousnessChanged");
		//Debug.DumpStack();

		// normally it just returns
		if (GetLifeState() != ECharacterLifeState.INCAPACITATED)
		{
			SCR_ChimeraCharacter char = GetCharacter();
			if(RL_Utils.IsDedicatedServer() || !char || char.IsDeleted())
				return;
			// just call the rpc func directly since the var is already set server side
			if (char == RL_Utils.GetLocalCharacter() && (char.IsRestrained()))
				GetGame().GetCallqueue().CallLater(DoRestrainPlayer, 1000, false);

			return;
		}

		// This is the only other part changed so gun does not drop when knocked uncon
        //AIControlComponent aiControl = AIControlComponent.Cast(GetOwner().FindComponent(AIControlComponent));
		//if (!aiControl || !aiControl.IsAIActivated())
		//	return;
		
		IEntity currentWeapon;
		BaseWeaponManagerComponent wpnMan = GetWeaponManagerComponent();
		if (wpnMan && wpnMan.GetCurrentWeapon() && wpnMan.GetCurrentWeapon().GetOwner())
			currentWeapon = wpnMan.GetCurrentWeapon().GetOwner();
				
		if (currentWeapon && !currentWeapon.IsDeleted())
		{
			bool dropGrenade = false;
			
			SCR_CharacterCommandHandlerComponent handler;
			CharacterAnimationComponent animComp = GetAnimationComponent();
			if (animComp)
				handler = SCR_CharacterCommandHandlerComponent.Cast(animComp.GetCommandHandler());
			
			EWeaponType wt = wpnMan.GetCurrentWeapon().GetWeaponType();
			if (currentWeapon.FindComponent(GrenadeMoveComponent))
			{
				BaseTriggerComponent triggerComp = RL_Comp<BaseTriggerComponent>.Find(currentWeapon);
				
				if ((triggerComp && triggerComp.WasTriggered()) || (handler && handler.IsThrowingAction()))
				{
					dropGrenade = true;
				}
			}
			
			if (dropGrenade && handler)
				handler.DropLiveGrenadeFromHand(false); 
			else 
				TryEquipRightHandItem(null, EEquipItemType.EEquipTypeUnarmedContextual, true);
		}

		SCR_ChimeraCharacter char = GetCharacter();
		if (!char || char.IsDeleted()) return;
        SCR_VoNComponent vonComp = SCR_VoNComponent.Cast(char.FindComponent(SCR_VoNComponent));
		if (vonComp) vonComp.SetCapture(false);
	}

	protected bool HasPreventDrowningEquipped(IEntity character)
	{
		if (!character) return false;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(character);
		if (!clothing || clothing.IsEmpty()) return false;

		foreach (IEntity clothingItem : clothing)
		{
			if (!clothingItem) continue;
			if (clothingItem.FindComponent(RL_PreventDrowningComponent))
				return true;
		}

		return false;
	}

	protected bool GetThrottledHasPreventDrowning(float timeSlice, IEntity character)
	{
		m_fPreventDrowningCheckCooldown -= timeSlice;
		if (m_fPreventDrowningCheckCooldown <= 0)
		{
			m_bHasPreventDrowningCached = HasPreventDrowningEquipped(character);
			m_fPreventDrowningCheckCooldown = PREVENT_DROWNING_CHECK_INTERVAL;
		}
		return m_bHasPreventDrowningCached;
	}

	protected override void UpdateDrowning(float timeSlice, vector waterLevel)
	{
		if (GetLifeState() == ECharacterLifeState.DEAD)
			return;
		
		ChimeraCharacter char = GetCharacter();
		if (!char || char.IsDeleted())
			return;

		if (waterLevel[2] > 0 && Replication.IsServer())
		{
			SCR_ChimeraCharacter scrChar = SCR_ChimeraCharacter.Cast(char);
			if (scrChar && scrChar.HasGSR())
				scrChar.ClearAllGSR();
		}

		SCR_CharacterDamageManagerComponent dmgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(char);
		if(!dmgr)
			return;
		
		CompartmentAccessComponent accesComp = char.GetCompartmentAccessComponent();
		bool isInWatertightCompartment = accesComp && accesComp.GetCompartment() && accesComp.GetCompartment().GetIsWaterTight();

		//This the only custom part
		bool hasPreventDrowning = false;
		if (waterLevel[2] > 0)
			hasPreventDrowning = GetThrottledHasPreventDrowning(timeSlice, char);

		const float drowningTimeStartFX = 4;
		if (waterLevel[2] > 0 && !isInWatertightCompartment && !dmgr.IsWaitingForCpr() && !hasPreventDrowning)
		{
			if (m_fDrowningTime < drowningTimeStartFX && (m_fDrowningTime + timeSlice) > drowningTimeStartFX)
			{
				if (m_OnPlayerDrowning) m_OnPlayerDrowning.Invoke(m_fDrowningDuration, drowningTimeStartFX);
				m_bCharacterIsDrowning = true;
			}
			
			m_fDrowningTime += timeSlice;
		}
		else
		{
			if (m_fDrowningTime != 0)
			{
				if (m_OnPlayerStopDrowning) m_OnPlayerStopDrowning.Invoke();
				m_bCharacterIsDrowning = false;
			}

			m_fDrowningTime = 0;
			return;
		}

		SCR_CharacterDamageManagerComponent damageMan = SCR_CharacterDamageManagerComponent.Cast(char.GetDamageManager());
		if (!damageMan) return;
		if (m_fDrowningTime > m_fDrowningDuration)
		{
			if (!damageMan.IsWaitingForCpr())
			{
				HitZone defaultHitZone = damageMan.GetDefaultHitZone();
				if (!defaultHitZone) return;
				
				float currentHealth = defaultHitZone.GetHealth();
				if (currentHealth <= 0) return;
				
				HitZoneContainerComponent hitZoneContainer = defaultHitZone.GetHitZoneContainer();
				if (!hitZoneContainer) return;
				
				DamageManagerComponent dmgManager = DamageManagerComponent.Cast(hitZoneContainer);
				if (!dmgManager) return;
				
				vector outMat[3];
				SCR_DamageContext damageContext = new SCR_DamageContext(EDamageType.TRUE, 0, outMat, char, null, Instigator.CreateInstigator(char), null, -1, -1);
				damageContext.damageValue = currentHealth + 100;
				damageContext.struckHitZone = defaultHitZone;
				dmgManager.HandleDamage(damageContext);
			}
		}
	}
}