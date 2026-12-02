modded class SCR_CharacterStaminaComponent
{
	protected float m_fLastBonusTime = 0;
	protected SCR_ChimeraCharacter m_Character;
	protected CharacterControllerComponent m_Controller;
	protected static const float FITNESS_BONUS_PER_LEVEL = 0.00056;
	
	override event void OnStaminaDrain(float pDrain)
	{
		if (pDrain >= 0) return;
		if (!m_Character)
		{
			IEntity owner = GetOwner();
			if (!owner || owner.IsDeleted()) return;
			m_Character = SCR_ChimeraCharacter.Cast(owner);
			if (!m_Character) return;
		}
		
		IEntity localEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!localEntity || m_Character != localEntity)
			return;
	
		if (!m_Controller)
		{
			m_Controller = CharacterControllerComponent.Cast(m_Character.FindComponent(CharacterControllerComponent));
			if (!m_Controller) return;
		}

		if (!m_Controller.IsSprinting()) return;

		BaseWorld world = GetGame().GetWorld();
		if (!world) return;
		
		float currentTime = world.GetWorldTime() / 1000.0;
		float deltaTime = currentTime - m_fLastBonusTime;
		if (deltaTime <= 0 || deltaTime > 1.0)
		{
			m_fLastBonusTime = currentTime;
			return;
		}
		
		m_fLastBonusTime = currentTime;
		int fitnessLevel = RL_SkillsUtils.GetPlayerSkillLevel(m_Character, RL_SkillsCategory.FITNESS);
		if (fitnessLevel <= 0) return;
		float bonusToApply = fitnessLevel * FITNESS_BONUS_PER_LEVEL * deltaTime;

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(m_Character);
		if (metabolism) {
			float sicknessLevel = metabolism.GetSicknessLevel();
			if (sicknessLevel > 0 && !metabolism.GetSicknessCured()) {
				if (sicknessLevel >= ESicknessLevels.SICK && sicknessLevel < ESicknessLevels.VERYSICK) {
					bonusToApply = -0.0001;
				} else if (sicknessLevel >= ESicknessLevels.VERYSICK && sicknessLevel < ESicknessLevels.DYINGSICK) {
					bonusToApply = -0.01;
				} else if (sicknessLevel >= ESicknessLevels.DYINGSICK) {
					bonusToApply = -0.1;
				}
				if (metabolism.IsSuperSpreader() && bonusToApply < 0) bonusToApply /= 2;
			}
		}

		AddStamina(bonusToApply);
	}
}
