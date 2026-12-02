[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionRevive : SCR_SelectedEntitiesContextAction {
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags) {
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) return CanBePerformed(selectedEntity, cursorWorldPosition, flags);
		return false;
	}

	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags) {
		if (!selectedEntity || !selectedEntity.GetOwner()) return false;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character) return false;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(entity);
		if (damageMgr && damageMgr.DontAllowRevive()) return false;

		return RL_MedicalUtils.IsWaitingForCpr(character);
	}

	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		if (!Replication.IsServer()) return;
		if (!selectedEntity || !selectedEntity.GetOwner()) return;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character) return;

		if (!RL_MedicalUtils.IsWaitingForCpr(character)) return;

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(entity);
		if (!damageMgr) return;
		Print("[RL_EditorActionRevive] Perform");

		//This will also reset CPR props
		RL_MedicalUtils.Heal(damageMgr, 1, 1, true);

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(entity);
		if (metabolism) {
			metabolism.SetFoodLevel(1.0);
			metabolism.SetThirstLevel(1.0);
		}
	}

	override void PerformOwner(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		if (!selectedEntity) return;
		Print("[RL_EditorActionRevive] PerformOwner");

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return;

		SCR_ChimeraCharacter otherCharacter = SCR_ChimeraCharacter.Cast(entity);
		if (!otherCharacter) return;

		JsonSaveContext jsonData = new JsonSaveContext();

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ActionRevive");
		jsonData.WriteValue("cid", otherCharacter.GetCharacterId());

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(selectedEntity, cursorWorldPosition);
	}
}
