[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed modded class SCR_LightningContextAction {
	protected static const int m_iAdminLevelRequired = 3;

	override bool CanBeShown(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags)
	{
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() >= m_iAdminLevelRequired) || RplSession.Mode() == RplMode.None) return super.CanBeShown(hoveredEntity, selectedEntities, cursorWorldPosition, flags);
		return false;
	}

	override void PerformOwner(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1) {
		JsonSaveContext jsonData = new JsonSaveContext();

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "LightningContextAction");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(hoveredEntity, selectedEntities, cursorWorldPosition, flags, param);
	}

}
