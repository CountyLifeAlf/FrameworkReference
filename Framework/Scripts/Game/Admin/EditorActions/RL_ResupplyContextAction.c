[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed modded class SCR_ResupplyContextAction : SCR_SelectedEntitiesContextAction {
	protected static const int m_iAdminLevelRequired = 3;

	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags) {
		return false;
		if (selectedEntity == null || selectedEntity.GetEntityType() != EEditableEntityType.CHARACTER)
			return false;

		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() >= m_iAdminLevelRequired) || RplSession.Mode() == RplMode.None) return true;

		return false;
	}

	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		return;
		ChimeraCharacter character = ChimeraCharacter.Cast(selectedEntity.GetOwner());
		if (!character)
			return;
		
		SCR_InventoryStorageManagerComponent inventoryManager = SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventoryManager)
			return;
		
		inventoryManager.ResupplyMagazines(m_MagazineQuantityInInventory);
	}

    override void PerformOwner(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1) {
		JsonSaveContext jsonData = new JsonSaveContext();
		SCR_ChimeraCharacter m_character;

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ResupplyContextAction");
		string cids = "";

		Print("[RL_ResupplyContextAction] Perform");

		foreach (SCR_EditableEntityComponent entity: selectedEntities) {
			if (!entity.GetOwner()) continue;
			IEntity entityy = entity.GetOwner();
			m_character = SCR_ChimeraCharacter.Cast(entityy);
			if (m_character) cids += m_character.GetCharacterId() + "|";
		}
		jsonData.WriteValue("cids", cids);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		//super.PerformOwner(hoveredEntity, selectedEntities, cursorWorldPosition, flags, param);
	}
}
