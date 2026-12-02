enum ESicknessLevels {
	NOTSICK = 0,
	BARELYSICK = 5,
	KINDOFSICK = 15,
	SICK = 30,
	VERYSICK = 70,
	DYINGSICK = 90
}

modded class RL_MetabolismComponent {
	[Attribute(defvalue: "0.41", UIWidgets.Slider, params: "0 100 0.01", category: "Sickness")]
	protected float m_fSicknessIncreaseRate;

	[Attribute(defvalue: "7", UIWidgets.Slider, params: "0 100 0.1", category: "Sickness")]
	protected float m_fSicknessDamage;

	[Attribute(defvalue: "10", UIWidgets.Slider, params: "0 100 0.1", category: "Sickness")]
	protected float m_fChanceToBecomeSuperSpreader;

	[Attribute(defvalue: "30", UIWidgets.Slider, params: "0 100 0.1", category: "Sickness")]
	protected float m_fSuperSpreaderChance;

	[Attribute(defvalue: "25", UIWidgets.Slider, params: "0 100 0.1", category: "Sickness"), RplProp()]
	protected float m_fSpreadChance;

	[Attribute(defvalue: "0", UIWidgets.Slider, params: "0 100 0.1", category: "State"), RplProp()]
	protected float m_fSicknessLevel;

	[RplProp()]
	protected bool m_bSuperSpreader = false;

	[RplProp()]
	protected bool m_bSicknessCured = false;

	static const int m_iMinEMSToSpread = 2;

	protected override void Tick() {
		TickSickness();
		super.Tick();
		//Print("[RonaMetabolismComponent] Tick CalculateSpreadChance=" + CalculateSpreadChance() + " cid=" + m_character.GetCharacterId());
	}

	protected void TickSickness() {
		if (!m_DamageManager || m_DamageManager.IsWaitingForCpr()) return;
		if (RL_Utils.GetEMSOnlineCount() < m_iMinEMSToSpread) return;

		if (m_bSicknessCured && m_fSicknessLevel <= 0 && Math.RandomFloat01() < 0.00002 && m_character) {
			if (!m_character.IsInVehicle()) {
				m_DamageManager.ForceUnconsciousnessAndCpr();
				m_character.Notify("You have died suddenly from the vaccine", "HEALTH", 30, RL_NotificationType.WARNING);
			}
		}

		if (m_fSicknessLevel <= 0) return;
		if (m_fSicknessLevel < 100) m_fSicknessLevel += m_fSicknessIncreaseRate;
		if (m_bDebugPrints && m_character) Print("TickSickness on cid " + m_character.GetCharacterId() + " " + m_fSicknessLevel);

		if (!m_bSuperSpreader && (m_fSicknessLevel >= ESicknessLevels.BARELYSICK && m_fSicknessLevel < ESicknessLevels.KINDOFSICK)) {
			if (m_character && Math.RandomFloat01() < 0.05) m_character.DoCough();
			return;
		}

		if (!m_bSuperSpreader && (m_fSicknessLevel >= ESicknessLevels.KINDOFSICK && m_fSicknessLevel < ESicknessLevels.SICK)) {
			if (m_character) {
				if (Math.RandomFloat01() < 0.25) m_character.DoCough();
				if (Math.RandomFloat01() < 0.1) m_character.Notify("You're starting to feel sick", "HEALTH", 5, RL_NotificationType.WARNING);
			}
			return;
		}

		if (m_fSicknessLevel >= ESicknessLevels.SICK && m_fSicknessLevel < ESicknessLevels.VERYSICK) {
			if (m_fThirstLevel > 0) m_fThirstLevel - m_fWalkingThirstDepletionRate;
			if (m_character) {
				if (Math.RandomFloat01() < 0.5) m_character.DoCough();
				if (Math.RandomFloat01() < 0.2) m_character.Notify("You're feeling sick. Get to a hospital", "HEALTH", 10, RL_NotificationType.WARNING);
			}
			return;
		}

		if (m_fSicknessLevel >= ESicknessLevels.VERYSICK && m_fSicknessLevel < ESicknessLevels.DYINGSICK) {
			if (m_fThirstLevel > 0) m_fThirstLevel - m_fSprintingThirstDepletionRate;
			if (m_character) {
				if (Math.RandomFloat01() < 0.8) m_character.DoCough();
				if (Math.RandomFloat01() < 0.5) {
					m_character.Notify("You're feeling very sick. Get to a hospital", "HEALTH", 10, RL_NotificationType.WARNING);
					if (Math.RandomFloat01() < 0.06) m_character.Flashed(1, true, true);
				}
			}
			return;
		}

		if (m_fSicknessLevel >= ESicknessLevels.DYINGSICK) {
			// todo puke/shit self animation?
			if (m_fThirstLevel > 0) m_fThirstLevel - m_fSprintingThirstDepletionRate;
			bool showMessage = false;
			if (Math.RandomFloat01() < 0.1) {
				m_character.Flashed(2, true, true);
				m_character.DoRagdollLocal(false);
				showMessage = true;
			} else {
				if (Math.RandomFloat01() < 0.9) m_character.DoCough();
				if (Math.RandomFloat01() < 0.09) {
					m_character.Flashed(1, true, true);
					showMessage = true;
				}
			}
   			if (Math.RandomFloat01() < 0.5) {
				ApplySicknessDamage(m_fSicknessDamage);
				showMessage = true;
			}
			if (m_character && showMessage) m_character.Notify("You're very sick and need immediate medical attention. Get to a hospital", "HEALTH", 10, RL_NotificationType.WARNING);
			return;
		}
	}

	protected void ApplySicknessDamage(float damageValue) {
		ApplyDamage(damageValue);
	}

	float GetSicknessLevel() { return m_fSicknessLevel; }
	float GetSicknessCured() { return m_bSicknessCured; }
	float GetSpreadChance() { return m_fSpreadChance; }
	bool IsSuperSpreader() { return m_bSuperSpreader; }

	void SetSicknessCured(bool newValue, bool doBump = true) {
		m_bSicknessCured = newValue;
		if (doBump) Replication.BumpMe();
	}

	float CalculateSpreadChance() {
		float fAdjusted = m_fSpreadChance;
		if (m_bSuperSpreader) fAdjusted += m_fSuperSpreaderChance;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(m_character);
		if (!clothing) return fAdjusted;
		foreach (IEntity clothingItem : clothing) {
			if (!clothingItem) continue;

			RL_RonaProtectionComponent protectionComp = RL_Comp<RL_RonaProtectionComponent>.Find(clothingItem);
			if (!protectionComp) continue;

			float reductionValue = protectionComp.GetProtectionValue();
			Print("[RL_RonaMetabolismComponent] CalculateSpreadChance ProtectionItem " + reductionValue + " ent=" + clothingItem);
			fAdjusted -= reductionValue;
		}

		return fAdjusted;
	}

	void SetSpreadChance(float fChanceToSpread, bool doBump = true) {
		m_fSpreadChance = fChanceToSpread;
		if (doBump) Replication.BumpMe();
		if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] SetSpreadChance " + fChanceToSpread + " on cid " + m_character.GetCharacterId());
	}

	void SetSicknessLevel(float fLevel, bool doBump = true) {
		if (fLevel < 0) return;
		m_fSicknessLevel = fLevel;
		if (doBump) Replication.BumpMe();
		if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] SetSicknessLevel " + fLevel + " on cid " + m_character.GetCharacterId());
	}

	void SetSuperSpreader(bool bState, bool doBump = true) {
		m_bSuperSpreader = bState;
		if (doBump) Replication.BumpMe();
		if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] SetSuperSpreader " + bState + " on cid " + m_character.GetCharacterId());
	}

	void InfectPlayer(bool bForceSuperSpreader = false, bool force = false, float forceSicknessLevel = 0) {
		if (m_fSicknessLevel == 0 && !m_bSicknessCured || force) {
			if (forceSicknessLevel == 0) {
				SetSicknessLevel(m_fSicknessIncreaseRate, false);
			} else {
				SetSicknessLevel(forceSicknessLevel, false);
			}
			m_bSicknessCured = false;
			if (Math.RandomFloat(1, 100) < m_fChanceToBecomeSuperSpreader || bForceSuperSpreader) SetSuperSpreader(true, false);
			Replication.BumpMe();
		}
	}

	void UnInfectPlayer(bool vaccinated = true) {
		bool doBump = false;

		if (m_fSicknessLevel != 0) doBump = true;
		m_fSicknessLevel = 0;

		if (m_bSuperSpreader != false) doBump = true;
		m_bSuperSpreader = false;

		if (m_bSicknessCured != vaccinated) doBump = true;
		m_bSicknessCured = vaccinated;

		if (doBump) Replication.BumpMe();
	}

	bool RollSpreadChanceToPlayer(float fChanceToSpread = 0) {
		if (RL_Utils.GetEMSOnlineCount() < m_iMinEMSToSpread) return false;

		float finalSpreadChance = CalculateSpreadChance();
		if (fChanceToSpread != 0) finalSpreadChance += fChanceToSpread;

		float rng = Math.RandomFloat(1, 100);
		if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] RollSpreadChanceToPlayer rng=" + rng + " chance=" + finalSpreadChance + " on cid " + m_character.GetCharacterId());

		if (rng < finalSpreadChance) {
			if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] Infected cid " + m_character.GetCharacterId());
			InfectPlayer();
			return true;
		}

		return false;
	}

	bool RollSpreadChanceFromPlayer() {
		if (RL_Utils.GetEMSOnlineCount() < m_iMinEMSToSpread) return false;

		float finalSpreadChance = CalculateSpreadChance();

		float rng = Math.RandomFloat(1, 100);
		if (m_character && m_character.GetCharacterId() != "-1") Print("[RL_RonaMetabolismComponent] RollSpreadChanceFromPlayer rng=" + rng + " chance=" + finalSpreadChance + " on cid " + m_character.GetCharacterId());

		if (rng < finalSpreadChance) return true;

		return false;
	}

}
