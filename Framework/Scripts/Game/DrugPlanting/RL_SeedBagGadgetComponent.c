// Custom gadget component that plants seeds and spawns planting spots, do not use the old RL_SeedBagComponent.
class RL_SeedBagGadgetComponentClass : SCR_GadgetComponentClass { }

class RL_SeedBagGadgetComponent : SCR_GadgetComponent {
	[Attribute(defvalue: "5", desc: "Initial seed count"), RplProp()]
	protected int m_iSeedCount;

	[Attribute(defvalue: "{651CC1329DCACEF8}Prefabs/DrugPlanting/Weed/Planting_Spot.et", desc: "Planting spot prefab")]
	protected ResourceName m_sPlantingSpotPrefab;

	ResourceName GetPlantingSpotPrefab() { return m_sPlantingSpotPrefab; }

	[Attribute(desc: "Allowed ground materials for planting")]
	protected ref array<string> m_aAllowedMaterials;

	override void ActivateAction() {
		if (!m_CharacterOwner) return;

		ToggleActive(!m_bActivated, SCR_EUseContext.FROM_ACTION);
	}

	override void ToggleActive(bool state, SCR_EUseContext context) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_CharacterOwner) return;
		if (m_eUseMask == SCR_EUseContext.NONE || (m_eUseMask & context) == 0) return;

		RplComponent rplComponent = RplComponent.Cast(m_CharacterOwner.FindComponent(RplComponent));
		if (!rplComponent || !rplComponent.IsOwner()) return;

		rplComponent = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (rplComponent && rplComponent.IsProxy()) OnToggleActive(state);
	}

	override void OnToggleActive(bool state) {
		if (!state) return;
		if(RL_Utils.IsDedicatedServer()) return;
		if (!m_CharacterOwner) return;

		RplComponent rplComponent = RL_Comp<RplComponent>.Find(m_CharacterOwner);
		if (!rplComponent || !rplComponent.IsOwner()) return;

		PlantSeed();
	}

	protected void PlantSeed() {
		Print("RL_SeedBagGadgetComponent PlantSeed");
		IEntity eOwner = GetOwner();
		if (!m_CharacterOwner || !eOwner || eOwner.IsDeleted() || m_CharacterOwner.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_CharacterOwner);
		if (!character || character.IsSpamming()) return;

		vector groundPos;
		string groundMaterial;
		if (!IsValidPlantingGround(character.GetOrigin(), groundPos, groundMaterial)) {
			RL_Utils.Notify("You cannot plant seeds on this ground", "PLANT SEEDS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(eOwner);
		if(!seedComponent) {
			RL_Utils.Notify("Something jacked up with dez seeds man", "PLANT SEEDS", 5, RL_NotificationType.ERROR);
			return;
		}

		float plantingDistance = 3.0;
		if (seedComponent.IsIndoorOnly()) plantingDistance = 1.5;

		if (IsPlantingSpotNearby(groundPos, plantingDistance)) {
			RL_Utils.Notify("Another plant is too close", "PLANT SEEDS", 5, RL_NotificationType.ERROR);
			return;
		}

		RplId seedBagRplId = EPF_NetworkUtils.GetRplId(eOwner);
		character.SpawnPlantingSpot(seedBagRplId, groundPos, groundMaterial);
	}

	protected bool IsValidPlantingGround(vector position, out vector groundPosition, out string groundMaterial) {
		TraceParam traceParam = new TraceParam();
		traceParam.Start = position + Vector(0, 2, 0);
		traceParam.End = position + Vector(0, -100, 0);
		traceParam.LayerMask = 0xffffffff;
		traceParam.Flags = TraceFlags.DEFAULT;
		traceParam.Exclude = m_CharacterOwner;
		IEntity eOwner = GetOwner();

		float traceDistance = GetGame().GetWorld().TraceMove(traceParam, null);
		if (traceDistance <= 0 || traceDistance >= 102 || !eOwner || eOwner.IsDeleted()) {
			groundPosition = position;
			groundMaterial = string.Empty;
			return false;
		}

		groundPosition = position;
		if (traceParam.TraceMaterial)
			groundMaterial = traceParam.TraceMaterial;
		else
			groundMaterial = string.Empty;
		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(eOwner);
		if (seedComponent && seedComponent.IsIndoorOnly()) {
			if (traceParam.TraceEnt) {
				EntityPrefabData prefabData = traceParam.TraceEnt.GetPrefabData();
				if (prefabData) {
					ResourceName entityPrefab = SCR_BaseContainerTools.GetPrefabResourceName(prefabData.GetPrefab());
					if (entityPrefab.StartsWith("{F481D0D8EF127397}")) return true; // TracingFloor.et
				}
			}
			return false;
		}

		if (!traceParam.TraceMaterial || traceParam.TraceMaterial == string.Empty) return false;

		if (m_aAllowedMaterials && m_aAllowedMaterials.Count() > 0 && !m_aAllowedMaterials.Contains(groundMaterial)) return false;
		if (seedComponent) {
			array<string> suitableSoils = seedComponent.GetSuitableSoilTypes();
			if (suitableSoils && suitableSoils.Count() > 0 && !suitableSoils.Contains(groundMaterial)) return false;
		}

		return true;
	}

	protected bool IsPlantingSpotNearby(vector position, float radius) {
		m_bFoundNearbyPlantingSpot = false;
		GetGame().GetWorld().QueryEntitiesBySphere(position, radius, FilterPlantingSpots);

		return m_bFoundNearbyPlantingSpot;
	}

	protected bool m_bFoundNearbyPlantingSpot = false;

	protected bool FilterPlantingSpots(IEntity entity) {
		if (!entity) return true;

		EntityPrefabData prefabData = entity.GetPrefabData();
		if (prefabData) {
			ResourceName entityPrefab = SCR_BaseContainerTools.GetPrefabResourceName(prefabData.GetPrefab());
			if (entityPrefab == m_sPlantingSpotPrefab) {
				m_bFoundNearbyPlantingSpot = true;
				return false;
			}
		}

		return true;
	}

	bool UseSeed() {
		if (m_iSeedCount <= 0) return false;
		m_iSeedCount--;
		Replication.BumpMe();
		return true;
	}

	bool IsEmpty() { return m_iSeedCount <= 0; }

	int GetSeedCount() { return m_iSeedCount; }

	void SetSeedCount(int count) {
		m_iSeedCount = count;
		Replication.BumpMe();
	}

	override EGadgetType GetType() { return EGadgetType.SEED_BAG; }

	override bool CanBeHeld() { return true; }

	override bool IsVisibleEquipped() { return true; }
}
