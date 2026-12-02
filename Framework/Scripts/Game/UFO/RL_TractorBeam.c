class RL_TractorBeamClass: ScriptComponentClass {}

class RL_TractorBeam : ScriptComponent {
	protected static const string m_sRewardPrefab = "{77166515F2DA86AC}Prefabs/Headgear/TinfoilHat/TinfoilHat.et";
	protected static const string m_sRewardPrefab2 = "{50D44F105396AB73}Prefabs/Core/Building/RL_PBUFOstand.et";
	protected static const int m_iLoopDelay = 250;
	protected static const float m_fUFOBoostMaxKmh = 1100, m_fUFOBoostForce = 20;
	protected static const float m_fBoxSize = 12, m_fTpTriggerDistance = 4.4;
	protected static const float m_fHeightMax = 110, m_fHeightMin = 13;
	static const float m_fForceLift = 5, m_fForceCorrectionMultiplier = 3, m_fForceCorrectionMax = 4;
	static const float m_fForceCorrectionMin = m_fForceCorrectionMax * -1;
	static const float m_fRagdollDelay = 160, m_fRagdollLength = 6, m_fFlashIntensity = 1;

	[RplProp()]
	protected bool m_bBeamActive = false;
	[RplProp()]
	protected int m_iCountInBeam = 0;

	protected bool m_bIsHeightValid = false;

	protected IEntity m_eOwner;
	protected Vehicle m_vVehicleOwner;
	protected RplComponent m_RplComponent;

	protected const bool m_bDebugPrints = false;

	override void OnPostInit(IEntity owner) {
		if (m_bDebugPrints) Print("[RL_TractorBeam] OnPostInit");
		m_eOwner = owner;
		m_vVehicleOwner = Vehicle.Cast(owner);
		m_RplComponent = RL_Comp<RplComponent>.Find(owner);
		if (!m_RplComponent || !m_vVehicleOwner) return;

		EventHandlerManagerComponent ev = RL_Comp<EventHandlerManagerComponent>.Find(owner);
		if (ev) {
			ev.RegisterScriptHandler("OnDamageStateChanged", this, OnDamageStateChanged);
			ev.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
			ev.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}
	}

	void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID) {
		if (RL_Utils.IsDedicatedServer()) {
			if (m_bDebugPrints) Print("[RL_TractorBeam] OnCompartmentEntered");
		} else {
			if (occupant != RL_Utils.GetLocalCharacterEntity()) return;
			if (m_bDebugPrints) Print("[RL_TractorBeam] OnCompartmentEntered 2");
			GetGame().GetInputManager().AddActionListener("RL_TractorBeamAction", EActionTrigger.DOWN, OnTractorBeamActive);
			GetGame().GetInputManager().AddActionListener("RL_TractorBeamSteadyAction", EActionTrigger.DOWN, OnTractorBeamSteadyActive);
			GetGame().GetInputManager().AddActionListener("RL_TractorBeamBoostAction", EActionTrigger.DOWN, OnTractorBeamBoostActive);
		}
	}

	void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID) {
		if (RL_Utils.IsDedicatedServer()) {
			if (m_bDebugPrints) Print("[RL_TractorBeam] OnCompartmentLeft");
			if (m_bBeamActive && (m_vVehicleOwner && !m_vVehicleOwner.IsOccupied())) {
				EndBeamLoop();
			}
		} else {
			if (occupant != RL_Utils.GetLocalCharacterEntity()) return;
			if (m_bDebugPrints) Print("[RL_TractorBeam] OnCompartmentLeft 2");
			GetGame().GetInputManager().RemoveActionListener("RL_TractorBeamAction", EActionTrigger.DOWN, OnTractorBeamActive);
			GetGame().GetInputManager().RemoveActionListener("RL_TractorBeamSteadyAction", EActionTrigger.DOWN, OnTractorBeamSteadyActive);
			GetGame().GetInputManager().RemoveActionListener("RL_TractorBeamBoostAction", EActionTrigger.DOWN, OnTractorBeamBoostActive);
		}
	}

	void OnDamageStateChanged(EDamageState state) {
		if (m_bDebugPrints) Print("[RL_TractorBeam] OnDamageStateChanged " + state);
		if (state == EDamageState.DESTROYED) {
			if (RL_Utils.IsDedicatedServer()) {
				EndBeamLoop();
			}
		}
	}

	protected void OnTractorBeamSteadyActive() {
		if (m_bDebugPrints) Print("[RL_TractorBeam] OnTractorBeamSteadyActive");
		Rpc(Rpc_AskTractorBeamTricks, false);
	}

	protected void OnTractorBeamBoostActive() {
		if (m_bDebugPrints) Print("[RL_TractorBeam] OnTractorBeamBoostActive");
		Rpc(Rpc_AskTractorBeamTricks, true);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void Rpc_AskTractorBeamTricks(bool orBoost) {
		if (!m_eOwner || m_eOwner.IsDeleted() || !m_vVehicleOwner) return;
		Print("[RL_TractorBeam] Rpc_AskTractorBeamTricks " + orBoost);
		Physics entPhys = m_eOwner.GetPhysics();
		if (entPhys) {
			if (orBoost) {
				VehicleHelicopterSimulation simulation = RL_Comp<VehicleHelicopterSimulation>.Find(m_eOwner);
				if (simulation && simulation.GetSpeedKmh() > m_fUFOBoostMaxKmh) return;
				vector boostDirection = vector.Zero;
				boostDirection[2] = m_fUFOBoostForce;
				entPhys.SetVelocity(entPhys.GetVelocity() + m_eOwner.VectorToParent(boostDirection));
				return;
			}
			entPhys.SetVelocity(vector.Zero);
			entPhys.ClearForces();
		}
/*
		HelicopterControllerComponent helicopterControllerComponent = HelicopterControllerComponent.Cast(m_vVehicleOwner.GetVehicleController());
		if (!helicopterControllerComponent) return;

		if (!helicopterControllerComponent.GetAutohoverEnabled()) {
			helicopterControllerComponent.SetAutohoverEnabled(true);

			SoundComponent soundComponent = SoundComponent.Cast(m_eOwner.FindComponent(SoundComponent));
			if (!soundComponent) return;
			soundComponent.SoundEvent(SCR_SoundEvent.SOUND_AUTOHOVER_ON);
		}
*/
	}

	protected void OnTractorBeamActive() {
		if (!m_bBeamActive) {
			if (IsLevel() && m_bIsHeightValid) {
				if (m_bDebugPrints) Print("[RL_TractorBeam] OnTractorBeamActive Toggle On");
				Rpc(Rpc_AskToggleBeam);
			}
		} else {
			if (m_bDebugPrints) Print("[RL_TractorBeam] OnTractorBeamActive Toggle Off");
			Rpc(Rpc_AskToggleBeam);
		}
	}

	bool IsBeamActive() { return m_bBeamActive; }
	int GetCountInBeam() { return m_iCountInBeam; }

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void Rpc_AskToggleBeam() {
		if (!m_eOwner || m_eOwner.IsDeleted() || !m_vVehicleOwner) return;
		if (m_bBeamActive) {
			m_bBeamActive = !m_bBeamActive;
			if (m_bDebugPrints) Print("[RL_TractorBeam] Rpc_AskToggleBeam Toggle Off");
			GetGame().GetCallqueue().Remove(BeamLoop);
		} else {
			m_bBeamActive = !m_bBeamActive;
			if (m_bDebugPrints) Print("[RL_TractorBeam] Rpc_AskToggleBeam Toggle On");
			GetGame().GetCallqueue().CallLater(BeamLoop, m_iLoopDelay, true);
		}
		Replication.BumpMe();
	}

	bool IsLevel() {
		if (!m_eOwner || m_eOwner.IsDeleted() || !m_vVehicleOwner) return false;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		m_vVehicleOwner.GetTransform(mat);

		EntitySpawnParams spawnParams = new EntitySpawnParams;
		spawnParams.Transform = mat;
		SCR_TerrainHelper.SnapToTerrain(spawnParams.Transform, GetGame().GetWorld(), true);

		bool isLevel0 = mat[1][0] >= -0.25 && mat[1][0] <= 0.25;
		bool isLevel1 = mat[1][1] >= 0.8 && mat[1][1] <= 1.2;
		bool isLevel2 = mat[1][2] >= -0.25 && mat[1][2] <= 0.25;

		float distanceFromTerrian = mat[3][1] - spawnParams.Transform[3][1];
		m_bIsHeightValid = distanceFromTerrian >= m_fHeightMin && distanceFromTerrian <= m_fHeightMax;

		//if (m_bDebugPrints) PrintFormat("[RL_TractorBeam] IsLevel %1 %2 %3 %4 %5 %6", isLevel0, isLevel1, isLevel2, mat[1], m_bIsHeightValid, distanceFromTerrian);
		return isLevel0 && isLevel1 && isLevel2;
	}

	bool IsHeightValid() { return m_bIsHeightValid; }

	protected void EndBeamLoop() {
		if (m_bDebugPrints) Print("[RL_TractorBeam] EndBeamLoop");
		GetGame().GetCallqueue().Remove(BeamLoop);
		m_bBeamActive = false;
		Replication.BumpMe();
	}

	protected void BeamLoop() {
		if (!m_eOwner || m_eOwner.IsDeleted() || !IsLevel() || !m_bIsHeightValid || (m_vVehicleOwner && !m_vVehicleOwner.IsOccupied())) {
			EndBeamLoop();
			return;
		}

		// todo maybe make this client side, send m_playersInBounds to server? ping could cause problems though
		EntitySpawnParams spawnParams = new EntitySpawnParams;
		vector vEOrigin = m_eOwner.GetOrigin();
		spawnParams.Transform[3] = vEOrigin;

		SCR_TerrainHelper.SnapToTerrain(spawnParams.Transform, GetGame().GetWorld(), true);

		vector mins, maxs;
		mins = spawnParams.Transform[3];
		mins[0] = mins[0] - (m_fBoxSize / 2);
		mins[2] = mins[2] - (m_fBoxSize / 2);
		maxs = mins;
		maxs[0] = maxs[0] + m_fBoxSize;
		maxs[1] = vEOrigin[1];
		maxs[2] = maxs[2] + m_fBoxSize;

		m_playersInBounds.Clear();
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, InsertPlayerInBounds, RL_Utils.FilterCharactersNotInVehicle);
		LiftPlayers();
	}

	static ref array<IEntity> m_playersInBounds = new array<IEntity>;

	protected bool InsertPlayerInBounds(IEntity entity) {
		if (entity) {
			m_playersInBounds.Insert(entity);
			return true;
		}
		return false;
	}

	protected void LiftPlayers() {
		if (!m_playersInBounds || !m_RplComponent || !m_eOwner) return;
		int playersInBeam = m_playersInBounds.Count();
		if (m_bDebugPrints) Print("[RL_TractorBeam] LiftPlayers moving players " + playersInBeam);

		if (m_iCountInBeam != playersInBeam) {
			m_iCountInBeam = playersInBeam;
			Replication.BumpMe();
		}

		vector vEOrigin = m_eOwner.GetOrigin();
		RplId ownerRplId = m_RplComponent.Id();
		foreach (IEntity entity : m_playersInBounds) {
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || character.IsDeleted() || Vehicle.Cast(character.GetParent())) continue;
			vector characterOrigin = entity.GetOrigin();
			if (characterOrigin[1] >= (vEOrigin[1] - m_fTpTriggerDistance)) {
				if (m_bDebugPrints) Print("[RL_TractorBeam] LiftPlayers sending to probe spawn! cid=" + character.GetCharacterId());
				character.DoTractorBeamTeleport(ownerRplId);

				if (m_sRewardPrefab != string.Empty) GetGame().GetCallqueue().CallLater(AbductedReward, 1000, false, entity);
			} else {
				character.DoTractorBeamLocal(ownerRplId);
			}
		}
	}

	protected void AbductedReward(IEntity entity) {
		if (entity && !entity.IsDeleted()) {
			RL_InventoryUtils.AddAmount(entity, m_sRewardPrefab, 1, true, "ufo_item");
			RL_InventoryUtils.AddAmount(entity, m_sRewardPrefab2, 1, true, "ufo_item");
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character) return;
		if (!RL_MedicalUtils.IsWaitingForCpr(character)) return;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(entity);
		if (!damageMgr) return;

		Print("[RL_TractorBeam] AbductedReward Revive cid=" + character.GetCharacterId());

		RL_MedicalUtils.Heal(damageMgr, 1, 1, true);

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(entity);
		if (metabolism) {
			metabolism.SetFoodLevel(1.0);
			metabolism.SetThirstLevel(1.0);
		}
	}

	override void OnDelete(IEntity owner) {
		if (RL_Utils.IsDedicatedServer()) {
			GetGame().GetCallqueue().Remove(BeamLoop);
		}
	}

	static bool FindHatOnCharacter(IEntity character) {
		if (!character || character.IsDeleted()) return false;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(character);
		foreach (IEntity clothingItem : clothing) {
			if (!clothingItem) continue;

			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(clothingItem);
			if (prefab.IsEmpty()) continue;

			if (prefab == m_sRewardPrefab) return true;
		}
		return false;
	}
}
