[BaseContainerProps()]
class RL_MafiaCyanide : RL_MedicalCyanide {
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(target);
		if (!character || !targetCharacter) return false;
		//Print("[RL_MafiaCyanide] CanApplyEffect");

		if (!character.IsMafia()) {
			return false;
		} else if (character.GetMafiaRank() <= 4) {
			return false;
		}

		if (!targetCharacter.IsRestrained()) {
			return false;
		}

		if (targetCharacter.IsMedic()) {
			return false;
		}

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(target);
		if (!damageMgr || damageMgr.IsWaitingForCpr() || damageMgr.GetHealthScaled() <= 0.01) {
			return false;
		}

		return true;
	}

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams) {
		if (!Replication.IsServer()) return;
		super.ApplyEffect(target, user, item, animParams);
		//Print("[RL_MafiaCyanide] ApplyEffect");
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(target);
		if (!character || !character.IsMafia() || character.GetMafiaRank() <= 4 || !targetCharacter || !targetCharacter.IsRestrained() || targetCharacter.IsMedic()) return;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(targetCharacter);
		if (!damageMgr || damageMgr.IsWaitingForCpr() || damageMgr.GetHealthScaled() <= 0.01) return;

		damageMgr.ForceUnconsciousnessAndCpr(true);
	}
}
