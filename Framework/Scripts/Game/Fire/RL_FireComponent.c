class RL_FireComponentClass : SCR_DestructibleBuildingEntityClass {}

class RL_FireComponent : SCR_DestructibleBuildingEntity {
	[Attribute("", UIWidgets.Auto, "Usable ammo to put out the fire", category: "Fire")]
	protected ref array<ref ResourceName> m_aAllowedAmmo;

	[Attribute("{E0551F93CF686536}Prefabs/Fire/Fire_Large.et", UIWidgets.Auto, "Large Fire Prefab", category: "Fire")]
	protected ResourceName m_sLargeFirePrefab;
	[Attribute("{A89BDA62F5529E71}Prefabs/Fire/Fire_Medium.et", UIWidgets.Auto, "Medium Fire Prefab", category: "Fire")]
	protected ResourceName m_sMediumFirePrefab;
	[Attribute("{BD82FCAF3984BFEA}Prefabs/Fire/Fire_Small.et", UIWidgets.Auto, "Small Fire Prefab", category: "Fire")]
	protected ResourceName m_sSmallFirePrefab;

	protected static const int m_iEmsReward = 5000, m_iEmsRewardXP = 250;
	protected static const string m_sMapMarkerPrefab = "{FB0BFBD41578BDCB}Prefabs/World/Locations/Common/RL_MapMarker_EmsFireEmergency.et";
	protected static const int m_iFireGrowTickRate = 60000, m_iFireDeathTickRate = 600000, m_iFireSwitchDelay = 15000, m_iMaxFireCount = 5;
	protected static const int m_iFireMarkerLength = (m_iFireGrowTickRate * 2) + (m_iFireDeathTickRate * 3);
	protected static const float m_fFireTotalHealthPerState = 2.5;
	protected static int m_iActiveFireCount;
	protected int m_iFireState;
	protected float m_fFireDamageHealth;
	protected IEntity m_eOwner, m_emsEmergencyMarker;
	protected ParticleEffectEntity m_eFireSmall, m_eFireMedium, m_eFireLarge;
	protected bool m_bRewardPaid;

	override protected void EOnInit(IEntity owner) {
		if (!owner) return;
		Print("[RL_FireComponent] OnPostInit " + owner);
		m_eOwner = owner;
		if (!Replication.IsServer()) return;
		if (!GetGame().InPlayMode() || !m_eOwner) return;

		string dumpstring = string.Empty;
		//Debug.DumpStack();
		Debug.DumpStack(dumpstring);

		if (!dumpstring.Contains("RL_Utils.c")) {
			BaseWorld world = GetGame().GetWorld();
			if (!world) return;

			float currentTime = world.GetWorldTime();
			//Print("[RL_FireComponent] ServerTime = " + currentTime);
			if (currentTime > 1000) {
				Print(dumpstring);
				Print("[RL_FireComponent] SUS SPAWN DELETING " + this);
				GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 2, false, owner);
			}
//		} else {
//			Print(dumpstring);
		}

		m_eFireSmall = null;
		m_eFireMedium = null;
		m_eFireLarge = null;

		GetGame().GetCallqueue().CallLater(DelayedInit, 1000, false);
	}

	protected void DelayedInit() {
		if (!Replication.IsServer()) return;
		if (!CanStartFire()) {
			if (m_eOwner) RL_Utils.DeleteEntity(m_eOwner, 100);
			return;
		}
		m_iActiveFireCount += 1;
		SetFireState(1);
		GetGame().GetCallqueue().CallLater(TickFireState, m_iFireGrowTickRate, true);

		vector origin = GetOrigin();
		if (!m_emsEmergencyMarker) m_emsEmergencyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(origin, m_sMapMarkerPrefab, "Fire", m_iFireMarkerLength);
		RL_Utils.NotifyAllEMS("A fire has been reported and has been marked on the map", "DISPATCH");
	}

	void ~RL_FireComponent() {
		Print("[RL_FireComponent] OnDelete " + m_eOwner);
		m_iActiveFireCount -= 1;
		if (m_eFireSmall) RL_Utils.DeleteEntity(m_eFireSmall, 1);
		if (m_eFireMedium) RL_Utils.DeleteEntity(m_eFireMedium, 1);
		if (m_eFireMedium) RL_Utils.DeleteEntity(m_eFireMedium, 1);
		if (m_emsEmergencyMarker) RL_MapUtils.DeleteMarkerEntity(m_emsEmergencyMarker);
		GetGame().GetCallqueue().Remove(TickFireState);
	}

	static int GetActiveFireCount() { return m_iActiveFireCount; }
	static bool CanStartFire() { return m_iMaxFireCount > m_iActiveFireCount; }

	bool IsAllowedAmmo(ResourceName resourceName) {
		if (!resourceName || resourceName.IsEmpty()) return false;
		if (!m_aAllowedAmmo || m_aAllowedAmmo.Count() < 1) return false;
		if (m_aAllowedAmmo.Contains(resourceName)) return true;
		return false;
	}

	override void OnDamage(float damage, EDamageType type, IEntity pHitEntity, inout vector outMat[3], IEntity damageSource, notnull Instigator instigator, int colliderID, float speed) {
		//Print("[RL_FireComponent] OnDamage t=" + type + " d=" + damage + " ds=" + damageSource + " i=" + instigator);
		if (!Replication.IsServer()) return;
		if (m_iFireState < 1 || m_iFireState > 5) return;
		ResourceName resourceName = SCR_ResourceNameUtils.GetPrefabName(damageSource);
		if (!type || !(type == 3 || type == 10) || !damageSource || !instigator || !IsAllowedAmmo(resourceName)) return;
		//Print("[RL_FireComponent] OnDamage goodt " + resourceName);
		m_fFireDamageHealth += Math.Clamp(damage, 0.01, 0.2);

		if (m_fFireDamageHealth >= m_fFireTotalHealthPerState) {
			if (m_iFireState == 1) m_iFireState = 5;
			if (m_iFireState == 2) m_iFireState = 4;
			m_fFireDamageHealth = 0;

			if (m_iFireState == 5) {
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(instigator.GetInstigatorEntity());
				if (character && character.IsMedic() && !m_bRewardPaid) {
					m_bRewardPaid = true;
					if (m_iEmsReward > 0 && m_iEmsRewardXP > 0) {
						character.ServerTransactMoney(character.GetCharacterId(), 0, m_iEmsReward, this, "FireBonus");
						character.Notify(string.Format("You have received $%1 for putting out the fire", m_iEmsReward), "DISPATCH", 5, RL_NotificationType.SUCCESS);
						character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, m_iEmsRewardXP);
					}
				}
			}

			SetFireState(m_iFireState + 1);
		}
	}

	protected void SetFireState(int state) {
		if (!Replication.IsServer() || m_iFireState < 0 || !m_eOwner) return;
		Print("[RL_FireComponent] SetFireState " + state + " " + m_eOwner);
		if (state < 1 || state > 5) {
			m_iFireState = -2;
			GetGame().GetCallqueue().Remove(TickFireState);
			if (m_eOwner && !m_eOwner.IsDeleted()) RL_Utils.DeleteEntity(m_eOwner, 100);
			if (m_emsEmergencyMarker) RL_MapUtils.DeleteMarkerEntity(m_emsEmergencyMarker);
			return;
		}

		if (m_iFireState == state) return;
		m_iFireState = state;

		ParticleEffectEntitySpawnParams particleSpawnParams = new ParticleEffectEntitySpawnParams();
		particleSpawnParams.TransformMode = ETransformMode.WORLD;
		m_eOwner.GetWorldTransform(particleSpawnParams.Transform);
		particleSpawnParams.Transform[3][1] = particleSpawnParams.Transform[3][1] - 0.25;

		if (m_iFireState == 1 || m_iFireState == 5) {
			if (!m_eFireSmall) {
				Print("[RL_FireComponent] SetFireState spawning small fire " + m_eOwner);
				m_eFireSmall = ParticleEffectEntity.SpawnParticleEffect(m_sSmallFirePrefab, particleSpawnParams);
				if (m_eFireSmall) m_eOwner.AddChild(m_eFireSmall, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			}
			if (m_eFireMedium) RL_Utils.DeleteEntity(m_eFireMedium, m_iFireSwitchDelay);
			if (m_eFireLarge) RL_Utils.DeleteEntity(m_eFireLarge, m_iFireSwitchDelay);
		} else if (m_iFireState == 2 || m_iFireState == 4) {
			if (m_eFireSmall) RL_Utils.DeleteEntity(m_eFireSmall, m_iFireSwitchDelay);
			if (!m_eFireMedium) {
				Print("[RL_FireComponent] SetFireState spawning medium fire " + m_eOwner);
				m_eFireMedium = ParticleEffectEntity.SpawnParticleEffect(m_sMediumFirePrefab, particleSpawnParams);
				if (m_eFireMedium) m_eOwner.AddChild(m_eFireMedium, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			}
			if (m_eFireLarge) RL_Utils.DeleteEntity(m_eFireLarge, m_iFireSwitchDelay);
		} else if (m_iFireState == 3) {
			if (m_eFireSmall) RL_Utils.DeleteEntity(m_eFireSmall, m_iFireSwitchDelay);
			if (m_eFireMedium) RL_Utils.DeleteEntity(m_eFireMedium, m_iFireSwitchDelay);
			if (!m_eFireLarge) {
				Print("[RL_FireComponent] SetFireState spawning large fire " + m_eOwner);
				m_eFireLarge = ParticleEffectEntity.SpawnParticleEffect(m_sLargeFirePrefab, particleSpawnParams);
				if (m_eFireLarge) m_eOwner.AddChild(m_eFireLarge, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			}
		} 
	}

	protected void TickFireState() {
		//Print("[RL_FireComponent] TickFireState " + m_iFireState);
		if (m_iFireState < 1 || m_iFireState > 5) {
			GetGame().GetCallqueue().Remove(TickFireState);
			RL_Utils.DeleteEntity(this, 5000);
			if (m_emsEmergencyMarker) RL_MapUtils.DeleteMarkerEntity(m_emsEmergencyMarker);
			return;
		}

		if (m_iFireState == 2) {
			GetGame().GetCallqueue().Remove(TickFireState);
			GetGame().GetCallqueue().CallLater(TickFireState, m_iFireDeathTickRate, true);
		}

		SetFireState(m_iFireState + 1);
	}
}
