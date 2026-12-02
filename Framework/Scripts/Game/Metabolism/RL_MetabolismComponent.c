class RL_MetabolismComponentClass : ScriptComponentClass {}

class RL_MetabolismComponent : ScriptComponent {
	[Attribute("0.003", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fIdleFoodDepletionRate;

	[Attribute("0.004", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fIdleThirstDepletionRate;

	[Attribute("0.004", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fWalkingFoodDepletionRate;

	[Attribute("0.005", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fWalkingThirstDepletionRate;

	[Attribute("0.005", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fSprintingFoodDepletionRate;

	[Attribute("0.006", UIWidgets.Auto, category: "DepletionRate")]
	protected float m_fSprintingThirstDepletionRate;

	[Attribute("30", UIWidgets.Slider, params: "1 300 1", category: "DepletionRate")]
	protected int m_iDepletionInterval;

	[Attribute("8", UIWidgets.Auto, category: "Starvation")]
	protected float m_fHungerStarvationDamage;

	[Attribute("8", UIWidgets.Auto, category: "Starvation")]
	protected float m_fThirstStarvationDamage;

	[Attribute(defvalue: "1", UIWidgets.Slider, params: "0 1 0.01", category: "State"), RplProp()]
	protected float m_fFoodLevel;

	[Attribute(defvalue: "1", UIWidgets.Slider, params: "0 1 0.01", category: "State"), RplProp()]
	protected float m_fThirstLevel;

	[Attribute(defvalue: "false", category: "Debug")]
	protected bool m_bDebugPrints;

	protected SCR_ChimeraCharacter m_character;
	protected SCR_CharacterDamageManagerComponent m_DamageManager;
	protected bool m_bStarving = false;
	protected bool m_bDehydrated = false;

    [RplProp()]
	protected bool m_bMissingKidney = false;

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);

		if (m_bDebugPrints) Print("RL_MetabolismComponent 0");
		if (!Replication.IsServer() || !owner) return;
		if (m_bDebugPrints) Print("RL_MetabolismComponent owner=" + owner);

		m_character = SCR_ChimeraCharacter.Cast(owner);
		m_DamageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(owner);
		if (!m_character || !m_DamageManager) return;
		GetGame().GetCallqueue().CallLater(Tick, m_iDepletionInterval * 1000, true);

		if (m_bDebugPrints) Print("RL_MetabolismComponent initialized.");
	}

	override protected void OnDelete(IEntity owner) {
		if (!Replication.IsServer()) return;
		if (m_bDebugPrints) Print("RL_MetabolismComponent OnDelete owner=" + owner);
		EndLoops();
	}

	protected void EndLoops() {
		if (m_bDebugPrints) Print("RL_MetabolismComponent EndLoops");
		GetGame().GetCallqueue().Remove(Tick);
	}

	protected void Tick() {
		if (m_DamageManager && m_DamageManager.IsWaitingForCpr()) return;
		TickDepletion();
		TickStarvation();

		if (Math.RandomFloat01() < 0.2 && m_bMissingKidney && m_character) m_character.Notify("You are missing a kidney", "MEDICAL", 5, RL_NotificationType.WARNING);
	}

	protected void TickDepletion() {
		if (m_bDebugPrints) Print("TickDepletion");
		IEntity eOwner = GetOwner();
		if (!m_DamageManager || !eOwner || eOwner.IsDeleted()) return;
		if (m_DamageManager.IsWaitingForCpr()) return;

		SCR_CharacterControllerComponent controller = RL_Comp<SCR_CharacterControllerComponent>.Find(eOwner);
		if (!controller) return;

		int movementSpeed = controller.GetMovementSpeed();
		if (m_bDebugPrints) PrintFormat("DEBUG: Current movementSpeed = %1", movementSpeed);

		float hungerMultiplier = 1; //RL_FoodEffectUtils.GetHungerDrainMultiplier(m_character);
		float thirstMultiplier = 1; //RL_FoodEffectUtils.GetThirstDrainMultiplier(m_character);

		if (movementSpeed == 0) {
			if (m_bDebugPrints) Print("DEBUG: Detected IDLE state.");
			if (m_fFoodLevel > 0) SetFoodLevel(m_fFoodLevel - (m_fIdleFoodDepletionRate * hungerMultiplier), false);
			if (m_fThirstLevel > 0) SetThirstLevel(m_fThirstLevel - (m_fIdleThirstDepletionRate * thirstMultiplier), false);
		} else if (movementSpeed >= 1 && movementSpeed <= 2) {
			if (m_bDebugPrints) Print("DEBUG: Detected WALKING/JOGGING state.");
			if (m_fFoodLevel > 0) SetFoodLevel(m_fFoodLevel - (m_fWalkingFoodDepletionRate * hungerMultiplier), false);
			if (m_fThirstLevel > 0) SetThirstLevel(m_fThirstLevel - (m_fWalkingThirstDepletionRate * thirstMultiplier), false);
		} else if (movementSpeed == 3) {
			if (m_bDebugPrints) Print("DEBUG: Detected SPRINTING state.");
			if (m_fFoodLevel > 0) SetFoodLevel(m_fFoodLevel - (m_fSprintingFoodDepletionRate * hungerMultiplier), false);
			if (m_fThirstLevel > 0) SetThirstLevel(m_fThirstLevel - (m_fSprintingThirstDepletionRate * thirstMultiplier), false);
		}

		Replication.BumpMe();
		if (m_bDebugPrints) PrintFormat("Food after drain: %1 | Thirst after drain: %2", m_fFoodLevel, m_fThirstLevel);
	}

	protected void TickStarvation() {
		if (m_bDebugPrints) Print("TickStarvation");
		if (!m_DamageManager) return;
		if (m_DamageManager.IsWaitingForCpr()) return;

		if (m_fFoodLevel <= 0) {
			if (!m_bStarving && m_bDebugPrints) Print("Starvation started: Food at 0");
			m_bStarving = true;
			ApplyStarvationDamage(m_fHungerStarvationDamage);
			if (m_character) {
				if (Math.RandomFloat01() < 0.2) m_character.Flashed(1, true, true);
				if (Math.RandomFloat01() < 0.2) m_character.DoRagdollLocal(false);
			}
		} else {
			if (m_bStarving && m_bDebugPrints) Print("Starvation stopped: Food above 0");
			m_bStarving = false;
		}

		if (m_fThirstLevel <= 0) {
			if (!m_bDehydrated && m_bDebugPrints) Print("Dehydration started: Thirst at 0");
			m_bDehydrated = true;
			ApplyDehydrationDamage(m_fThirstStarvationDamage);
			if (m_character) {
				if (Math.RandomFloat01() < 0.2) m_character.Flashed(1, true, true);
				if (Math.RandomFloat01() < 0.2) m_character.DoRagdollLocal(false);
			}
		} else {
			if (m_bDehydrated && m_bDebugPrints) Print("Dehydration stopped: Thirst above 0");
			m_bDehydrated = false;
		}
	}

	protected void ApplyStarvationDamage(float damageValue) {
		if (m_character) m_character.Notify("You're starving to death. You need to eat", "HEALTH", 10, RL_NotificationType.WARNING);
		ApplyDamage(damageValue);
	}

	protected void ApplyDehydrationDamage(float damageValue) {
		if (m_character) m_character.Notify("You're dying from dehydration. Go get something to drink", "HEALTH", 10, RL_NotificationType.WARNING);
		ApplyDamage(damageValue);
	}

	protected void ApplyDamage(float damageValue) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		if (!m_DamageManager) m_DamageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(eOwner);
		if (!m_DamageManager) return;

		vector outMat[3];
		SCR_DamageContext damageContext = new SCR_DamageContext(EDamageType.TRUE, 0, outMat, eOwner, null, Instigator.CreateInstigator(eOwner), null, -1, -1);
		HitZone hitZone = m_DamageManager.GetDefaultHitZone();
		if (!damageContext || !hitZone) return;
		damageContext.damageValue = damageValue;
		damageContext.struckHitZone = hitZone;
		DamageManagerComponent dmgManager = DamageManagerComponent.Cast(hitZone.GetHitZoneContainer());
		if (!dmgManager) return;
		dmgManager.HandleDamage(damageContext);

		//if (m_bDebugPrints)
		if (m_character) PrintFormat("Applied starvation damage: %1 for %2", damageValue, m_character.GetCharacterId());
	}

	void SetFoodLevel(float value, bool doBump = true) {
		m_fFoodLevel = Math.Clamp(value, 0, 1);
		if (doBump) Replication.BumpMe();
	}

	void SetThirstLevel(float value, bool doBump = true) {
		m_fThirstLevel = Math.Clamp(value, 0, 1);
		if (m_bMissingKidney && m_fThirstLevel > 0.75) m_fThirstLevel = 0.75;
		if (doBump) Replication.BumpMe();
	}

	void IncreaseFoodLevel(float amount, bool doBump = true) {
		SetFoodLevel(m_fFoodLevel + amount, doBump);
		if (m_bDebugPrints) PrintFormat("IncreaseFoodLevel: +%1 (New: %2)", amount, m_fFoodLevel);
	}

	void IncreaseThirstLevel(float amount, bool doBump = true) {
		SetThirstLevel(m_fThirstLevel + amount, doBump);
		if (m_bDebugPrints) PrintFormat("IncreaseThirstLevel: +%1 (New: %2)", amount, m_fThirstLevel);
	}

	void TriggerFoodDrinkIncrease(float totalFood = 0, float totalThirst = 0, RL_FoodPerks foodPerk = RL_FoodPerks.NONE, float perkBoostValue = 0, int perkBoostTimeLength = 0) {
		if (totalFood > 0) IncreaseFoodLevel(totalFood, false);
		if (totalThirst > 0) IncreaseThirstLevel(totalThirst, false);
		Replication.BumpMe();
		if (m_bDebugPrints) PrintFormat("Instantly added: +%1 food, +%2 thirst", totalFood, totalThirst);
		
	}

	float GetFoodLevel() { return m_fFoodLevel; }
	float GetThirstLevel() { return m_fThirstLevel; }

	void SetMissingKidney(bool newValue) {
		m_bMissingKidney = newValue;
		if (m_bMissingKidney && m_fThirstLevel > 0.75) m_fThirstLevel = 0.75;
		Replication.BumpMe();
	}

	bool HasMissingKidney() { return m_bMissingKidney; }
}
