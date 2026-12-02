[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionHandcuff : SCR_SelectedEntitiesContextAction {
	protected static const int m_iAdminLevelRequired = 2;

	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() >= m_iAdminLevelRequired) || RplSession.Mode() == RplMode.None) return super.CanBeShown(selectedEntity, cursorWorldPosition, flags);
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
			
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
		bool baseConditions = (
			!character.GetEscortState() && 
			(
				charController.GetLifeState() != ECharacterLifeState.DEAD &&
				dmc && !dmc.IsWaitingForCpr()
			) &&
			!character.IsInVehicle()
		);
		
		return baseConditions;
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

		Print("[RL_EditorActionHandcuff] Perform");

		if (character.IsRestrained())
		{
			character.RestrainPlayer(false);
		}
		else
		{
			character.ZipTiePlayer(true);
		}
	}
	
	override void PerformOwner(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		if (!selectedEntity) return;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return;

		SCR_ChimeraCharacter otherCharacter = SCR_ChimeraCharacter.Cast(entity);
		if (!otherCharacter) return;

		JsonSaveContext jsonData = new JsonSaveContext();

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ActionHandcuff");
		jsonData.WriteValue("cid", otherCharacter.GetCharacterId());

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(selectedEntity, cursorWorldPosition);
	}
};
