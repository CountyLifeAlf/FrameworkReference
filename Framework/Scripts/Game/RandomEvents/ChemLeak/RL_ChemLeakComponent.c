class RL_ChemLeakComponentClass: ScriptComponentClass {}

class RL_ChemLeakComponent : ScriptComponent {
	[Attribute(category: "Chemical Leak", defvalue: "1", desc: "Allow random chemical leaks to happen")]
	protected bool m_bChemicalLeakEnabled;

	[Attribute(category: "Chemical Leak", desc: "Smoke Location")]
	protected ref PointInfo m_SmokeLocation;

	[Attribute(category: "Chemical Leak", desc: "Smoke Location 2")]
	protected ref PointInfo m_SmokeLocation2;

	[Attribute(category: "Chemical Leak", desc: "Damage Location Center")]
	protected ref PointInfo m_DamageLocationCenter;

	[Attribute(category: "Chemical Leak", defvalue: "6", desc: "Damage Location Center")]
	protected float m_fChemDamageDiameter;

	[RplProp()]
	bool m_bIsLeakingChemical;

	protected static ref array<RL_ChemLeakComponent> m_aChemTanks = {};
	protected static const string m_sChemParticle = "{8543716671717AB5}Prefabs/RandomEvents/ChemSmoke.et";
	protected static const string m_sMapMarkerPrefab = "{EA7AF5974B6EE591}Prefabs/World/Locations/Common/RL_MapMarker_EmsToxicEmergency.et";

	protected static const ref array<string> m_sHazmatSuitPrefabs = {
		"{35028BDF969D3E23}Prefabs/EMS/Hazmat_suit.et",
		"{44FCFBC3078FF5DE}Prefabs/EMS/Hazmat_Black.et",
		"{7DE672FCFF11E28D}Prefabs/LVFR/Hazmat_Mask.et"
	};
	protected static const float m_fDamagePerTick = 22;
	protected static const int m_iLeakLength = 60 * 60; // 60 minutes
	protected static const int m_iLeakMarkerLength = m_iLeakLength * 1000;
	protected static const int m_iMaxLeaks = 2;

	static const int m_iEMS_REPAIR_REWARD_XP = 250;
	static const int m_iEMS_REPAIR_REWARD = 5000;

	protected static int m_iCurrentLeaks = 0;
	protected static int m_iHazmatSuitPrefabsCount = 0;
	protected static float m_fDamageReductionPerPrefab = 0;
	protected int m_iLeakTicks = 0;

	protected ref array<IEntity> m_nearbyEntities = new array<IEntity>;
	protected ParticleEffectEntity m_ParticleEntity, m_ParticleEntity2;
	protected vector m_vDamageCenter;
	protected IEntity m_eOwnerTank, m_emsEmergencyMarker;

	override void OnPostInit(IEntity owner) {
		if (!Replication.IsServer()) return;

		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[RL_ChemLeakComponent] SUS SPAWN " + this);
			return;
		}

		if (!m_SmokeLocation || !m_SmokeLocation2 || !m_DamageLocationCenter) return;
		m_eOwnerTank = GetOwner();
		if (m_iHazmatSuitPrefabsCount == 0) {
			m_iHazmatSuitPrefabsCount = m_sHazmatSuitPrefabs.Count();
			if (m_iHazmatSuitPrefabsCount > 0) m_fDamageReductionPerPrefab = m_fDamagePerTick / m_iHazmatSuitPrefabsCount;
		}

		m_bIsLeakingChemical = false;
		if (GetGame().InPlayMode() && m_bChemicalLeakEnabled && m_aChemTanks) m_aChemTanks.Insert(this);
	}

	override void OnDelete(IEntity owner) {
		if (Replication.IsServer()) RemoveLeak();
		super.OnDelete(owner);
	}

	static RL_ChemLeakComponent GetRandomChemTank() {
		if (!Replication.IsServer() || !m_aChemTanks) return null;
		return m_aChemTanks.GetRandomElement();
	}

	void StartLeak() {
		if (!Replication.IsServer() || m_bIsLeakingChemical) return;
		ParticleEffectEntitySpawnParams m_ParticleSpawnParams = new ParticleEffectEntitySpawnParams();
		if (!m_eOwnerTank || m_eOwnerTank.IsDeleted()) return;

		if (m_iCurrentLeaks >= m_iMaxLeaks) return;
		m_iCurrentLeaks++;
		m_iLeakTicks = 0;

		if (!m_vDamageCenter) {
			EntitySpawnParams eSpawnParams = new EntitySpawnParams();
			eSpawnParams.TransformMode = ETransformMode.WORLD;
			m_DamageLocationCenter.GetModelTransform(eSpawnParams.Transform);
			m_vDamageCenter = m_eOwnerTank.CoordToParent(eSpawnParams.Transform[3]);
		}
		m_ParticleSpawnParams.Parent = m_eOwnerTank;
		Print("[RL_ChemLeakComponent] StartLeak " + m_vDamageCenter);

		m_SmokeLocation.GetModelTransform(m_ParticleSpawnParams.Transform);
		m_ParticleEntity = ParticleEffectEntity.SpawnParticleEffect(m_sChemParticle, m_ParticleSpawnParams);
		//Print("[RL_ChemLeakComponent] StartLeak " + m_ParticleSpawnParams.Transform + " " + m_ParticleEntity);

		m_SmokeLocation2.GetModelTransform(m_ParticleSpawnParams.Transform);
		m_ParticleEntity2 = ParticleEffectEntity.SpawnParticleEffect(m_sChemParticle, m_ParticleSpawnParams);
		//Print("[RL_ChemLeakComponent] StartLeak2 " + m_ParticleSpawnParams.Transform + " " + m_ParticleEntity2);

		m_bIsLeakingChemical = true;
		Replication.BumpMe();

		GetGame().GetCallqueue().CallLater(ChemLeakLoop, 1000, true);

		if (!m_emsEmergencyMarker) m_emsEmergencyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(m_vDamageCenter, m_sMapMarkerPrefab, "Chemical Leak", m_iLeakMarkerLength);
		RL_Utils.NotifyAllEMS("A Chemical leak has been reported and has been marked on the map", "DISPATCH");
	}

	void RemoveLeak(bool delaySmokeDelete = false) {
		if (!Replication.IsServer() || !m_bIsLeakingChemical) return;
		Print("[RL_ChemLeakComponent] RemoveLeak");
		m_iCurrentLeaks--;
		GetGame().GetCallqueue().Remove(ChemLeakLoop);

		if (delaySmokeDelete) {
			GetGame().GetCallqueue().CallLater(DeleteSmoke, 2000);
		} else {
			DeleteSmoke();
		}

		m_bIsLeakingChemical = false;
		Replication.BumpMe();

		if (m_emsEmergencyMarker) RL_MapUtils.DeleteMarkerEntity(m_emsEmergencyMarker);
		m_emsEmergencyMarker = null;
	}

	protected void DeleteSmoke() {
		if (m_ParticleEntity) RL_Utils.DeleteEntity(m_ParticleEntity);
		if (m_ParticleEntity2) RL_Utils.DeleteEntity(m_ParticleEntity2);
	}

	protected void ChemLeakLoop() {
		if (!Replication.IsServer() || !m_bIsLeakingChemical || m_iLeakTicks >= m_iLeakLength) {
			RemoveLeak();
			return;
		}
		m_iLeakTicks++;
		//Print("[RL_ChemLeakComponent] ChemLeakLoop " + m_vDamageCenter + " " + m_fChemDamageDiameter);

		if (m_nearbyEntities) m_nearbyEntities.Clear();
		if (!m_nearbyEntities) m_nearbyEntities = new array<IEntity>;

		GetGame().GetWorld().QueryEntitiesBySphere(m_vDamageCenter, m_fChemDamageDiameter, InsertEntity, RL_Utils.FilterCharacters);
		if (m_nearbyEntities.Count() < 1) return;

		foreach (IEntity character : m_nearbyEntities) {
			//Print("[RL_ChemLeakComponent] ChemLeakLoop damage " + character);
			if (!character || character.IsDeleted()) continue;

			float damageToDo = m_fDamagePerTick;
			if (m_iHazmatSuitPrefabsCount > 0) CalculateDamageReduction(character, damageToDo);
			if (damageToDo < 1) continue;

			SCR_CharacterDamageManagerComponent characterDamageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
			if (!characterDamageManager) continue;

			vector outMat[3];
			SCR_DamageContext damageContext = new SCR_DamageContext(EDamageType.TRUE, 0, outMat, character, null, Instigator.CreateInstigator(character), null, -1, -1);
			HitZone hitZone = characterDamageManager.GetDefaultHitZone();
			if (!damageContext || !hitZone) continue;
			damageContext.damageValue = damageToDo;
			damageContext.struckHitZone = hitZone;
			DamageManagerComponent dmgManager = DamageManagerComponent.Cast(hitZone.GetHitZoneContainer());
			if (!dmgManager) continue;
			dmgManager.HandleDamage(damageContext);

			SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(character);
			if (char) {
				SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(char.GetCharacterController());
				if (cCtrl && !cCtrl.IsUnconscious()) char.Notify("RUN AWAY!!!", "CHEMICAL LEAK", 3, RL_NotificationType.PRIMARY);
			}
		}
	}

	protected bool InsertEntity(IEntity ent) {
		if (ent && m_nearbyEntities) {
			m_nearbyEntities.Insert(ent);
			return true;
		}
		return false;
	}

	protected static void CalculateDamageReduction(notnull IEntity character, out float damageToDo) {
		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(character);
		foreach (IEntity clothingItem : clothing) {
			if (!clothingItem || clothingItem.IsDeleted()) continue;

			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(clothingItem);
			if (prefab.IsEmpty()) continue;

			if (m_sHazmatSuitPrefabs.Contains(prefab)) damageToDo -= m_fDamageReductionPerPrefab;
		}
	}
}
