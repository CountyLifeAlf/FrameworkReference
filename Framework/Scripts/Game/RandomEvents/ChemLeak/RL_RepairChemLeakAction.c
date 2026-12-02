class RL_RepairChemLeakAction : ScriptedUserAction {
	RL_ChemLeakComponent m_LeakComp;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		super.Init(pOwnerEntity, pManagerComponent);
		m_LeakComp = RL_Comp<RL_ChemLeakComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Repair ChemLeak", pUserEntity);
		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		if (!character.IsMedic() || !m_LeakComp || !m_LeakComp.m_bIsLeakingChemical) return;

		m_LeakComp.RemoveLeak(true);

		if (m_LeakComp.m_iEMS_REPAIR_REWARD > 0 && m_LeakComp.m_iEMS_REPAIR_REWARD_XP > 0) {
			character.ServerTransactMoney(character.GetCharacterId(), 0, m_LeakComp.m_iEMS_REPAIR_REWARD, this, "ChemRepairBonus");
			character.Notify(string.Format("You have received $%1 for repairing the chemical leak", m_LeakComp.m_iEMS_REPAIR_REWARD), "CHEMICAL LEAK", 5, RL_NotificationType.SUCCESS);
			character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, m_LeakComp.m_iEMS_REPAIR_REWARD_XP);
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Repair Chemical Leak";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		return userCharacter && userCharacter.IsMedic() && m_LeakComp && m_LeakComp.m_bIsLeakingChemical;
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
}
