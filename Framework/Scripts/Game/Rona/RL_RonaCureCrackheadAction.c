class RL_RonaCureCrackheadAction : RL_DoctorAction {
	override void HealPurchaseCallback(bool success, Managed context) {
		Print("[RL_RonaCureCrackheadAction] HealPurchaseCallback");
		if(!success || !context) return;
		// Prefab, quantity, total price, character ID
		Tuple2<int, string> typedContext = Tuple2<int, string>.Cast(context);
		if(!typedContext) return;

		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		if (!targetEntity) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(targetEntity);
		if(!character) return;

		int emsCount = RL_Utils.GetEMSOnlineCount();

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
		if (metabolism && metabolism.HasMissingKidney()) {
			if (emsCount < 2) {
				metabolism.SetMissingKidney(false);
				character.Notify("Your kidney has been replaced", "CRACKHEAD DOCTOR", 5, RL_NotificationType.SUCCESS);
			} else {
				character.Notify("You need to see a medic to get a kidney!", "CRACKHEAD DOCTOR", 5, RL_NotificationType.PRIMARY);
			}
		}

		if (metabolism && (metabolism.GetSicknessLevel() > 0 || metabolism.GetSicknessCured())) {
			metabolism.UnInfectPlayer(false);
			character.Notify("You have been cured of any sickness", "CRACKHEAD DOCTOR", 5, RL_NotificationType.PRIMARY);
		}

		character.ClearInjuryRecord();

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
		RL_MedicalUtils.Heal(damageMgr, 1, 1, true);

		character.Notify(string.Format("Healed for %1", RL_Utils.FormatMoney(m_iPriceForHeal)), "CRACKHEAD DOCTOR", 5, RL_NotificationType.SUCCESS);
	}
}
