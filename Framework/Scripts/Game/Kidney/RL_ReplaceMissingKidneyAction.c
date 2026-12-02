class RL_ReplaceMissingKidneyAction : ScriptedUserAction {
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Replace Missing Kidney", pUserEntity);
		if (!RL_Utils.IsDedicatedServer()) return;

		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!m_ownerCharacter || !m_userCharacter) return;
		if (!m_userCharacter.IsMedic()) return;

		int removedCount = RL_InventoryUtils.RemoveAmount(m_userCharacter, m_userCharacter.m_sKidneyPrefab, 1);
		if (removedCount < 1) {
			m_userCharacter.Notify("You don't have a kidney in your inventory", "MEDICAL", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!RL_Utils.CheckNearHospital(m_ownerCharacter)) {
			m_userCharacter.Notify("You need to be at a hospital to perform surgery", "MEDICAL", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(m_ownerCharacter);
		if (!metabolism || !metabolism.HasMissingKidney()) return;
		metabolism.SetMissingKidney(false);

		m_userCharacter.Notify("You have replaced the missing kidney", "MEDICAL", 5, RL_NotificationType.PRIMARY);
		m_ownerCharacter.Notify("Your kidney has been replaced", "MEDICAL", 5, RL_NotificationType.PRIMARY);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Replace Missing Kidney";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter || !m_ownerCharacter || m_ownerCharacter == m_userCharacter) return false;
		if (!m_userCharacter.IsMedic()) return false;

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(m_ownerCharacter);
		if (!metabolism || !metabolism.HasMissingKidney()) return false;

		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(m_userCharacter);
		if (characterController) {
			IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			if (!leftHandItem || SCR_ResourceNameUtils.GetPrefabName(leftHandItem) != m_userCharacter.m_sKidneyPrefab) return false;
		}

		return RL_MedicalUtils.IsAlive(m_ownerCharacter);
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
