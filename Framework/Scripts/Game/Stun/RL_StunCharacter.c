modded class SCR_ChimeraCharacter
{
	[RplProp()]
	protected float m_fStunValue = 100;
	
	protected static const float STUN_MAX = 100;
	protected static const float STUN_RECOVERY_RATE = 10.0;
	protected static const int STUN_TICK_INTERVAL = 6;
	protected static const int STUN_DURATION_DEFAULT = 30;
	protected static const float BEANBAG_BROKEN_LEGS_THRESHOLD = 50;
	protected bool m_bStunTickRunning = false;
	[RplProp()]
	protected bool m_bIsStunned = false;
	protected bool m_bInStunDuration = false;
	protected Widget m_StunWidgetRoot;
	protected BlurWidget m_StunBlurWidget;
	protected static const ResourceName STUN_BLUR_LAYOUT = "{60484CBDC28CC985}UI/Layouts/stun_blur.layout";
	protected static const float STUN_BLUR_INTENSITY = 1;
	
	float GetStunValue()
	{
		return m_fStunValue;
	}
	
	void SetStunValue(float value, RL_StunType stunType)
	{
		if (!Replication.IsServer()) return;
		
		float oldValue = m_fStunValue;
		m_fStunValue = Math.Clamp(value, 0, STUN_MAX);
		Replication.BumpMe();
		
		if (m_fStunValue <= 0 && oldValue > 0)
		{
			m_bIsStunned = true;
			OnStunned(stunType);
		}
		
		StartStunRecoveryIfNeeded();
	}
	
	void ApplyStunDamage(RL_StunType stunType)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		
		if (!RL_MedicalUtils.IsAlive(this))
			return;
		
		float damage = RL_StunConfig.GetStunDamage(stunType);
		
		float buffMultiplier = 1; //RL_FoodEffectUtils.GetStunDamageMultiplier(this);
		damage *= buffMultiplier;
		
		float oldValue = m_fStunValue;
		float newValue = Math.Clamp(m_fStunValue - damage, 0, STUN_MAX);
		OnStunDamageApplied(stunType, oldValue, newValue);
		SetStunValue(newValue, stunType);
	}
	
	void ResetStunValue()
	{
		if (!Replication.IsServer()) return;
		
		CancelStunDuration();
		
		if (m_bIsStunned)
		{
			m_bIsStunned = false;
			OnStunRecovered();
		}
		
		SetStunValue(STUN_MAX, RL_StunType.BEANBAG);
	}
	
	bool IsStunned()
	{
		return m_bIsStunned;
	}
	
	protected void OnStunned(RL_StunType stunType)
	{
		ApplyStunEffects();
		StartStunDuration(stunType);
	}
	
	protected void OnStunRecovered()
	{
		RemoveStunEffects();
	}
	
	protected void OnStunDamageApplied(RL_StunType stunType, float oldValue, float newValue)
	{
		// Beanbag: broken legs on first hit
		if (stunType == RL_StunType.BEANBAG && oldValue > BEANBAG_BROKEN_LEGS_THRESHOLD && newValue <= BEANBAG_BROKEN_LEGS_THRESHOLD)
		{
			ApplyBrokenLegs();
		}
	}
	
	protected void StartStunRecoveryIfNeeded()
	{
		if (!Replication.IsServer()) return;
		if (m_bStunTickRunning) return;
		if (m_bInStunDuration) return;
		if (m_fStunValue >= STUN_MAX) return;
		
		m_bStunTickRunning = true;
		GetGame().GetCallqueue().CallLater(StunRecoveryTick, STUN_TICK_INTERVAL * 1000, true);
	}
	
	protected void StopStunRecovery()
	{
		if (!m_bStunTickRunning) return;
		m_bStunTickRunning = false;
		GetGame().GetCallqueue().Remove(StunRecoveryTick);
	}
	
	protected void StunRecoveryTick()
	{
		if (!Replication.IsServer()) return;
		
		SCR_CharacterDamageManagerComponent damageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if (damageManager && damageManager.IsWaitingForCpr())
			return;
		
		SCR_CharacterControllerComponent controller = RL_Comp<SCR_CharacterControllerComponent>.Find(this);
		if (controller && controller.GetLifeState() == ECharacterLifeState.DEAD)
		{
			StopStunRecovery();
			return;
		}
		
		if (m_fStunValue >= STUN_MAX)
		{
			StopStunRecovery();
			return;
		}
		
		float newValue = m_fStunValue + STUN_RECOVERY_RATE;
		m_fStunValue = Math.Clamp(newValue, 0, STUN_MAX);
		Replication.BumpMe();
		
		if (m_fStunValue >= STUN_MAX)
		{
			StopStunRecovery();
		}
	}
	
	protected void StartStunDuration(RL_StunType stunType)
	{
		if (!Replication.IsServer()) return;
		
		float duration = RL_StunConfig.GetStunDuration(stunType);
		m_bInStunDuration = true;
		GetGame().GetCallqueue().CallLater(OnStunDurationEnd, duration * 1000, false);
	}
	
	protected void OnStunDurationEnd()
	{
		if (!Replication.IsServer()) return;
		
		m_bInStunDuration = false;
		m_bIsStunned = false;
		OnStunRecovered();
		StartStunRecoveryIfNeeded();
	}
	
	protected void CancelStunDuration()
	{
		if (!Replication.IsServer()) return;
		if (!m_bInStunDuration) return;
		
		m_bInStunDuration = false;
		GetGame().GetCallqueue().Remove(OnStunDurationEnd);
	}
	
	protected void ApplyStunEffects()
	{
		if (!Replication.IsServer()) return;
		CharacterControllerComponent controller = GetCharacterController();
		if (controller) {
			controller.SetUnconscious(true);
		}
		
		Rpc(RpcDo_ApplyStunEffects);
	}
	
	protected void RemoveStunEffects()
	{
		if (!Replication.IsServer()) return;
		CharacterControllerComponent controller = GetCharacterController();
		if (controller) {
			controller.SetUnconscious(false);
		}
		
		Rpc(RpcDo_RemoveStunEffects);
	}
	
	protected void ApplyBrokenLegs()
	{
		if (!Replication.IsServer()) return;
		
		SCR_CharacterDamageManagerComponent damageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if (!damageManager) return;
		
		array<HitZone> legHitZones = {};
		damageManager.GetHitZonesOfGroup(ECharacterHitZoneGroup.LEFTLEG, legHitZones, true);
		damageManager.GetHitZonesOfGroup(ECharacterHitZoneGroup.RIGHTLEG, legHitZones, false);
		
		foreach (HitZone hitZone : legHitZones)
		{
			if (hitZone)
				hitZone.SetHealth(0);
		}
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ApplyStunEffects()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		CharacterControllerComponent controller = GetCharacterController();
		if (controller) {
			controller.SetUnconscious(true);
		}

		ShowStunBlur();
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_RemoveStunEffects()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		CharacterControllerComponent controller = GetCharacterController();
		if (controller) {
			controller.SetUnconscious(false);
		}

		HideStunBlur();
	}
	
	protected void ShowStunBlur()
	{
		if (!m_StunWidgetRoot)
		{
			if (!GetGame()) return;
			
			WorkspaceWidget workspace = GetGame().GetWorkspace();
			if (!workspace) return;
			
			m_StunWidgetRoot = workspace.CreateWidgets(STUN_BLUR_LAYOUT);
			if (!m_StunWidgetRoot) return;
			
			m_StunBlurWidget = BlurWidget.Cast(m_StunWidgetRoot.FindAnyWidget("StunBlur"));
		}
		
		m_StunWidgetRoot.SetVisible(true);
		
		if (m_StunBlurWidget)
			m_StunBlurWidget.SetIntensity(STUN_BLUR_INTENSITY);
	}
	
	protected void HideStunBlur()
	{
		if (!m_StunWidgetRoot) return;
		
		m_StunWidgetRoot.SetVisible(false);
		
		if (m_StunBlurWidget)
			m_StunBlurWidget.SetIntensity(0);
	}
	
	protected void DestroyStunBlur()
	{
		if (m_StunWidgetRoot)
		{
			m_StunWidgetRoot.RemoveFromHierarchy();
			m_StunWidgetRoot = null;
			m_StunBlurWidget = null;
		}
	}
	
	void ~SCR_ChimeraCharacter()
	{
		StopStunRecovery();
		CancelStunDuration();
		DestroyStunBlur();
	}

}
