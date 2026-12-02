modded enum SCR_EConsumableType {
	INJECTION = 100
}

modded enum ECommonItemType {
	INJECTION = 100
}

[BaseContainerProps()]
class RL_RonaCureConsumable : SCR_ConsumableEffectHealthItems {
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);

		if (!character || !character.IsMedic()) {
			failReason = SCR_EConsumableFailReason.UNKOWN;
			return false;
		}

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(target);
		if (!metabolism) return false;

		if (!metabolism.GetSicknessCured()) return true;

		failReason = SCR_EConsumableFailReason.ALREADY_APPLIED;
		return false;
	}

	override bool CanApplyEffectToHZ(notnull IEntity target, notnull IEntity user, ECharacterHitZoneGroup group, out SCR_EConsumableFailReason failReason = SCR_EConsumableFailReason.NONE) {
		return CanApplyEffect(target, user, failReason);
	}

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams) {
		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(target);
		if (!character || !character.IsMedic() || !targetCharacter) return;

		if (!RL_Utils.WithinDistance(target, user, 3)) {
			character.Notify("They are too far away!", "MEDICAL", 5, RL_NotificationType.PRIMARY);
			return;
		}

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(target);
		if (!metabolism) return;

		character.Notify("You have vaccinated the patient", "MEDICAL", 5, RL_NotificationType.PRIMARY);
		targetCharacter.Notify("You have been vaccinated!", "MEDICAL", 5, RL_NotificationType.PRIMARY);

		metabolism.UnInfectPlayer();

		if (Math.RandomFloat01() > 0.03) return;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(targetCharacter);
		if (!damageMgr || damageMgr.IsWaitingForCpr()) return;

		damageMgr.ForceUnconsciousnessAndCpr();
	}

	EDamageType GetDefaultDamageType() {
		return EDamageType.HEALING;
	}

	override ItemUseParameters GetAnimationParameters(IEntity item, notnull IEntity target, ECharacterHitZoneGroup group = ECharacterHitZoneGroup.VIRTUAL) {
		ItemUseParameters itemUseParams = super.GetAnimationParameters(item, target, group);
		itemUseParams.SetAllowMovementDuringAction(true);
		return itemUseParams;
	}

	void RL_RonaCureConsumable() {
		m_eConsumableType = SCR_EConsumableType.INJECTION;
	}
}
