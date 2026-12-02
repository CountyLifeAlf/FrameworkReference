[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionDiscordWarning : SCR_SelectedEntitiesContextAction
{
	
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) {
			return CanBePerformed(selectedEntity, cursorWorldPosition, flags);
		}
		return false;
	}
	
	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (!selectedEntity)
			return false;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted())
			return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character)
			return false;

		SCR_CharacterControllerComponent charController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!charController)
			return false;

		return true;
	}
	
	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition)
	{
		if (!Replication.IsServer())
			return;

		if (!selectedEntity)
			return;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character)
			return;

		Print("[RL_EditorActionDiscordWarning] Perform");

		character.ShowAdminWarning();
	}

	override void PerformOwner(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		if (!selectedEntity) return;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return;

		SCR_ChimeraCharacter otherCharacter = SCR_ChimeraCharacter.Cast(entity);
		if (!otherCharacter) return;

		JsonSaveContext jsonData = new JsonSaveContext();

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ActionDiscordWarning");
		jsonData.WriteValue("cid", otherCharacter.GetCharacterId());

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(selectedEntity, cursorWorldPosition);
	}
}; 