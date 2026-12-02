modded class SCR_ChimeraCharacter {
	protected ref array<IEntity> m_nearbyEntitiesToInfect = new array<IEntity>;

	protected array<IEntity> GetNearbyToInfect(float radius) {
		if(m_nearbyEntitiesToInfect) m_nearbyEntitiesToInfect.Clear();
		if(!m_nearbyEntitiesToInfect) m_nearbyEntitiesToInfect = new array<IEntity>;
		vector center = GetOrigin();
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, InsertEntityToInfect, RL_Utils.FilterCharacters);
		return m_nearbyEntitiesToInfect;
	}

	protected bool InsertEntityToInfect(IEntity ent) {
		if (ent && m_nearbyEntitiesToInfect) {
			m_nearbyEntitiesToInfect.Insert(ent);
			return true;
		}
		return false;
	}

	void DoCough() {
		// todo animation?
		PlayCommonSoundWorld("SOUND_VOICE_COUGH");

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(this);
		if (metabolism && metabolism.GetSicknessLevel() >= ESicknessLevels.BARELYSICK) {
			Print("[RL_RonaCharacter] DoCough Vicinity Spread cid=" + GetCharacterId());
			array<IEntity> nearbyCharacters = GetNearbyToInfect(1.8);
			if (nearbyCharacters && nearbyCharacters.Count() > 1) {
				foreach (IEntity entity : nearbyCharacters) {
					SCR_ChimeraCharacter otherCharacter = SCR_ChimeraCharacter.Cast(entity);
					if (otherCharacter && !otherCharacter.IsDeleted() && otherCharacter != this) RonaSpread(otherCharacter);
				}
			}
		}
	}

	void DoRagdollLocal(bool push = true) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_Ragdoll, push);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Ragdoll(bool push) {
		Print("[RL_RonaCharacter] RpcDo_Ragdoll");
		if (RL_Utils.IsDedicatedServer()) return;
		CharacterControllerComponent cc = GetCharacterController();
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
		if (!cc || !dmc) return;
		if (IsInVehicle() || cc.GetLifeState() == ECharacterLifeState.DEAD || IsRestrained() || dmc.IsWaitingForCpr()) return;

		CharacterAnimationComponent animComponent = GetAnimationComponent();
		if (!animComponent) return;

		if (push) animComponent.AddRagdollEffectorDamage(Vector(0, 0, 0), Vector(0, 0, 0.5), 5, 20, 5);
	 	cc.Ragdoll();
	}

	void RonaSpread(SCR_ChimeraCharacter otherCharacter) {
		if (!Replication.IsServer() || !otherCharacter) return;
		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(this);
		RL_MetabolismComponent metabolism_other = RL_Comp<RL_MetabolismComponent>.Find(otherCharacter);
		if (!metabolism || !metabolism_other) return;

		if (metabolism.GetSicknessLevel() == 0 && metabolism_other.GetSicknessLevel() > 1) {
			float otherChanceToSpread = metabolism_other.CalculateSpreadChance();
			if (metabolism.RollSpreadChanceToPlayer(otherChanceToSpread)) {
				Print("[RL_RonaCharacter] RonaSpread infected " + GetCharacterId() + " from " + otherCharacter.GetCharacterId());
			} else {
				Print("[RL_RonaCharacter] RonaSpread not infected " + GetCharacterId() + " from " + otherCharacter.GetCharacterId());
				Print("[RL_RonaCharacter] RonaSpread Sickness Level=" + metabolism_other.GetSicknessLevel() + " chance to spread=" + otherChanceToSpread);
			}
		}

		if (metabolism_other.GetSicknessLevel() == 0 && metabolism.GetSicknessLevel() > 1) {
			float chanceToSpread = metabolism.CalculateSpreadChance();
			if (metabolism_other.RollSpreadChanceToPlayer(chanceToSpread)) {
				Print("[RL_RonaCharacter] RonaSpread infected " + otherCharacter.GetCharacterId() + " from " + GetCharacterId());
			} else {
				Print("[RL_RonaCharacter] RonaSpread not infected " + otherCharacter.GetCharacterId() + " from " + GetCharacterId());
				Print("[RL_RonaCharacter] RonaSpread Sickness Level=" + metabolism.GetSicknessLevel() + " chance to spread=" + chanceToSpread);
			}
		}
	}
}

modded class SCR_CommunicationSoundComponent {
	static const string SOUND_VOICE_COUGH = "SOUND_VOICE_COUGH";

	void DoCough() {
		Print("[SCR_CommunicationSoundComponent] DoCough");
		SoundEvent(SOUND_VOICE_COUGH);
	}
}
