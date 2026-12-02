[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
modded class SCR_DeleteSelectedContextAction : SCR_SelectedEntitiesContextAction
{
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) return CanBePerformed(selectedEntity, cursorWorldPosition, flags);
		return false;
	}

	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition)
	{
		Print("[SCR_DeleteSelectedContextAction] Perform");
		if (!selectedEntity) return;
		GenericEntity ownerEntity = selectedEntity.GetOwnerScripted();
		if(ownerEntity && SCR_ChimeraCharacter.Cast(ownerEntity)) return;
		if(Vehicle.Cast(ownerEntity))
		{
			int garageId = 0;
			RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(ownerEntity);
			if(vehicleMgr) garageId = vehicleMgr.GetGarageId();
			if (garageId > 0)
			{
				RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
				garageHelper.UpdateGarageState(garageId, 0);
			}
			PrintFormat("SCR_DeleteSelectedContextAction garageId=%1 ent=%2", garageId, ownerEntity);
		}
		selectedEntity.Delete(true, true);
	}

	override void PerformOwner(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
		if (!selectedEntity) return;

		IEntity entity = selectedEntity.GetOwner();
		if (!entity || entity.IsDeleted()) return;

		JsonSaveContext jsonData = new JsonSaveContext();

		if(Vehicle.Cast(entity)) {
			int garageId = 0;
			RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(entity);
			if(vehicleMgr) garageId = vehicleMgr.GetGarageId();
			jsonData.WriteValue("garageId", garageId);
		}

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "DeleteContextAction");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(selectedEntity, cursorWorldPosition);
	}
};
