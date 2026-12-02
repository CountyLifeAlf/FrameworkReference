[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionKick : SCR_SelectedEntitiesContextAction
{
	// There's already a base game SCR_KickPlayerContextAction but it doesn't show up lol
	
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (Replication.IsServer()) return true;
		SCR_EditablePlayerDelegateComponent playerDelegate = SCR_EditablePlayerDelegateComponent.Cast(selectedEntity);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) return playerDelegate && !SCR_Global.IsAdmin(playerDelegate.GetPlayerID());
		return false;
	}
	
	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		return CanBeShown(selectedEntity, cursorWorldPosition, flags);
	}
	
	override void Perform(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition,int flags, int param = -1)
	{
		SCR_EditablePlayerDelegateComponent playerDelegate;
		JsonSaveContext jsonData = new JsonSaveContext();
		RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();
		SCR_ChimeraCharacter m_character;

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ActionKick");
		string cids = "";

		Print("[RL_EditorActionKick] Perform");

		foreach (SCR_EditableEntityComponent entity: selectedEntities)
		{
			//Print("[RL_EditorActionKick] Perform foreach loop");
			playerDelegate = SCR_EditablePlayerDelegateComponent.Cast(entity);
			if (playerDelegate)
			{
				if (!entity.GetOwner()) continue;
				IEntity entityy = entity.GetOwner();
				m_character = SCR_ChimeraCharacter.Cast(entityy);
				if (m_character)
					cids += m_character.GetCharacterId() + "|";

				GetGame().GetPlayerManager().KickPlayer(playerDelegate.GetPlayerID(), PlayerManagerKickReason.KICK, 0);
			}			
		}

		jsonData.WriteValue("cids", cids);
		if (m_characterHelper) m_characterHelper.PlayerLog("0", "GM Action", jsonData.SaveToString());
	}

	override void PerformOwner(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1) {
		JsonSaveContext jsonData = new JsonSaveContext();

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "ActionKick");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(hoveredEntity, selectedEntities, cursorWorldPosition, flags, param);
	}
};
