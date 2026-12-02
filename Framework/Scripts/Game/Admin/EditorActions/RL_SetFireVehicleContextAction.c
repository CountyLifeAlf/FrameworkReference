[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed modded class SCR_SetFireVehicleContextAction : SCR_SelectedEntitiesContextAction {
	protected static const int m_iAdminLevelRequired = 2;

	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags) {
		if (Replication.IsServer()) return true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() >= m_iAdminLevelRequired) || RplSession.Mode() == RplMode.None) return selectedEntity.GetEntityType() == EEditableEntityType.VEHICLE;
		return false;
	}

	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags) {
        if (!selectedEntity) return false;

		SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(selectedEntity.GetOwner());
		if (!damageManager)
			return false;

		if (damageManager.GetState() == EDamageState.DESTROYED)
			return false;

		return (m_eTargetFireState == SCR_EBurningState.NONE) == damageManager.IsOnFire();
	}

	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition) {
        if (!selectedEntity) return;

		SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(selectedEntity.GetOwner());
		if (!damageManager)
			return;

		if (damageManager.GetState() == EDamageState.DESTROYED)
			return;

		SCR_FlammableHitZone flammableHitZone = SCR_FlammableHitZone.Cast(damageManager.GetDefaultHitZone());
		if (!flammableHitZone)
			return;

		flammableHitZone.SetFireState(m_eTargetFireState, m_fTargetFireStateWeight);
		flammableHitZone.LockFireRate();
	}

    override void PerformOwner(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1) {
		JsonSaveContext jsonData = new JsonSaveContext();
		SCR_ChimeraCharacter m_character;

		jsonData.WriteValue("location", cursorWorldPosition.ToString());
		jsonData.WriteValue("type", "SetFireVehicleContextAction");
        jsonData.WriteValue("fireState", m_eTargetFireState);
		string garageIds = "";

		Print("[RL_SetFireVehicleContextAction] Perform " + m_eTargetFireState);

		foreach (SCR_EditableEntityComponent entity: selectedEntities) {
			if (!entity.GetOwner()) continue;
			IEntity entityy = entity.GetOwner();

	        if(entityy && !entityy.IsDeleted() && Vehicle.Cast(entityy)) {
		        int garageId = 0;
		        RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(entityy);
		        if(vehicleMgr) garageId = vehicleMgr.GetGarageId();
                garageIds += garageId.ToString() + "|";
		        PrintFormat("[RL_SetFireVehicleContextAction] garageId=%1 ent=%2", garageId, entityy);
			}
		}
		jsonData.WriteValue("garageIds", garageIds);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayerLog("GM Action", jsonData.SaveToString());

		super.PerformOwner(hoveredEntity, selectedEntities, cursorWorldPosition, flags, param);
	}
};
