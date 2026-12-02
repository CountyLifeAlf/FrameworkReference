class RL_SeizeTrunkAction : ScriptedUserAction
{

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Seize Trunk", pUserEntity);
		
		if (!Replication.IsServer())
        {
            RL_Utils.Notify("Seized items in vehicle", "POLICE", 5, RL_NotificationType.SUCCESS);
			return;
        }

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character || !character.IsPolice()) return;

        InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(pOwnerEntity);
        if (!storageManager)
            return;
        
        array<BaseInventoryStorageComponent> storages = {};
        storageManager.GetStorages(storages);
        
		int deletedItemCount = 0;
		array<string> deletedItems = {};
        foreach (BaseInventoryStorageComponent storage : storages)
        {
			//Print("[RL_SeizeTrunkAction] PerformAction foreach");
            if (storage.GetPurpose() != EStoragePurpose.PURPOSE_DEPOSIT)
                continue;
                
            array<IEntity> storageItems = {};
            storage.GetAll(storageItems);
            
            foreach (IEntity item : storageItems)
            {
				//Print("[RL_SeizeTrunkAction] PerformAction foreach 2");
                ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
                if (!prefab.IsEmpty()) deletedItems.Insert(prefab);
                Print("[DeleteDebug] RL_SeizeTrunkAction");SCR_EntityHelper.DeleteEntityAndChildren(item);
				deletedItemCount++;
            }
        }

		if(deletedItemCount > 0) {
			character.Notify(string.Format("Seized %1 items from the vehicle", deletedItemCount), "SEIZE", 5, RL_NotificationType.SUCCESS);

			JsonSaveContext jsonData = new JsonSaveContext();
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
			jsonData.WriteValue("sizedCount", deletedItemCount);
			jsonData.WriteValue("items", deletedItems);
			jsonData.WriteValue("location", character.GetOrigin().ToString());
			int garageId = 0;
			RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(pOwnerEntity);
			if (vehicleMgr) {
				garageId = vehicleMgr.GetGarageId();
				if (garageId != 0) jsonData.WriteValue("garageId", garageId);
			}

			if (characterHelper) characterHelper.PlayerLog(character.GetCharacterId(), "SeizeTrunkAction", jsonData.SaveToString());
		} else {
			character.Notify("No items in the vehicle to seize", "SEIZE", 5, RL_NotificationType.ERROR);
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Seize Trunk";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		
        SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		
		return userCharacter && userCharacter.IsPolice();
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}