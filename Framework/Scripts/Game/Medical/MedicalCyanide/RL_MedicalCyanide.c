[BaseContainerProps()]
class RL_MedicalCyanide : SCR_ConsumableEffectHealthItems {
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(target);
		if (!character || !targetCharacter) return false;
		//Print("[RL_MedicalCyanide] CanApplyEffect");

		if (!character.IsMedic()) {
			return false;
		}

		if (!targetCharacter.IsMedic()) {
			return false;
		}

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(target);
		if (!damageMgr || damageMgr.IsWaitingForCpr() || damageMgr.GetHealthScaled() <= 0.01) {
			return false;
		}

		return true;
	}

	override bool CanApplyEffectToHZ(notnull IEntity target, notnull IEntity user, ECharacterHitZoneGroup group, out SCR_EConsumableFailReason failReason = SCR_EConsumableFailReason.NONE) {
		return CanApplyEffect(target, user, failReason);
	}

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams) {
		if (!Replication.IsServer()) return;
		super.ApplyEffect(target, user, item, animParams);
		//Print("[RL_MedicalCyanide] ApplyEffect");
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(target);
		if (!character || !character.IsMedic() || !targetCharacter || !targetCharacter.IsMedic()) return;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(targetCharacter);
		if (!damageMgr || damageMgr.IsWaitingForCpr() || damageMgr.GetHealthScaled() <= 0.01) return;

		damageMgr.ForceUnconsciousnessAndCpr();
	}

	EDamageType GetDefaultDamageType() {
		return EDamageType.MELEE;
	}

	override ItemUseParameters GetAnimationParameters(IEntity item, notnull IEntity target, ECharacterHitZoneGroup group = ECharacterHitZoneGroup.VIRTUAL) {
		ItemUseParameters itemUseParams = super.GetAnimationParameters(item, target, group);
		itemUseParams.SetAllowMovementDuringAction(true);
		return itemUseParams;
	}

	void RL_MedicalCyanide() {
		m_eConsumableType = SCR_EConsumableType.INJECTION;
	}
}
