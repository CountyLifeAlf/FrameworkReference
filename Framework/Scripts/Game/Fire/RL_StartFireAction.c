class RL_StartFireAction : ScriptedUserAction {
	protected static const int m_iAdminLevelRequired = 3;
	protected const string m_sFirePrefab = "{F57B069694B2226A}Prefabs/Fire/Extinguishable_Fire.et", m_sMatchesPrefab = "{201BCBABA347F1DA}Prefabs/Items/Drugs/Meth/BoxOfMatches.et";
	protected const int m_iFireTimeCooldown = 600;
	protected int m_iNextFireAllowed;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("StartFireAction", pUserEntity);

		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!pOwnerEntity || !character || character.GetAdminLevel() < m_iAdminLevelRequired || !CheckForMatches(character)) return;

		int currentTime = System.GetUnixTime();
		if (m_iNextFireAllowed > currentTime) {
			character.Notify("You have to wait to start another fire here", "FIRE", 5, RL_NotificationType.ERROR);
			return;
		}
		m_iNextFireAllowed = currentTime + m_iFireTimeCooldown;

		RL_RandomFireComponent randomFireComp = RL_Comp<RL_RandomFireComponent>.Find(pOwnerEntity);
		if (!randomFireComp) randomFireComp = RL_Comp<RL_RandomFireComponent>.Find(pOwnerEntity.GetRootParent());
		if (randomFireComp) {
			if (!RL_FireComponent.CanStartFire()) {
				character.Notify("Too many active fires to start another", "FIRE", 5, RL_NotificationType.ERROR);
				return;
			}
			randomFireComp.StartFire();
			character.Notify("You started a fire!", "FIRE", 5, RL_NotificationType.PRIMARY);
			character.PlayCommonSoundWorld("SOUND_MATCH_LIGHT");
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Start Fire";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.GetAdminLevel() < m_iAdminLevelRequired) return false;
		int currentTime = System.GetUnixTime();
		if (currentTime > m_iNextFireAllowed) return CheckForMatches(character);
		return false;
	}

	protected bool CheckForMatches(SCR_ChimeraCharacter character) {
		if (!character || character.IsDeleted()) return false;
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
		if (characterController) {
			IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
			if (leftHandItem && SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == m_sMatchesPrefab) return true;
		}
		return false;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
