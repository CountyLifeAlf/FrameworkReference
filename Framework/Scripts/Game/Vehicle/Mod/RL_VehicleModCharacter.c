modded class SCR_ChimeraCharacter
{
    
    
    void SetVehicleColors(RplId vehicleRplId, array<string> slotNames, array<int> slotColors, int bodyColor = -1)
    {
        Rpc(RpcAsk_SetVehicleColors, vehicleRplId, slotNames, slotColors, bodyColor, RL_Utils.GetPlayerId());
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_SetVehicleColors(RplId vehicleRplId, array<string> slotNames, array<int> slotColors, int bodyColor, int playerId)
    {
        RL_Utils.LogRpcAsk("RpcAsk_SetVehicleColors", this);
		if (IsDeleted()) return;
        Managed comp = Replication.FindItem(vehicleRplId);
        if (!comp || !RplComponent.Cast(comp))
        {
            Rpc(RpcDo_SetVehicleColorsCallback, false);
            return;
        }
        RplComponent rplComponent = RplComponent.Cast(comp);
        if(!rplComponent) return;
        
        IEntity vehicleEntity = rplComponent.GetEntity();
        if (!vehicleEntity || vehicleEntity.IsDeleted())
        {
            Rpc(RpcDo_SetVehicleColorsCallback, false);
            return;
        }
        
        RL_VehicleModsComponent modsComponent = RL_Comp<RL_VehicleModsComponent>.Find(vehicleEntity);
        if (!modsComponent)
        {
            Rpc(RpcDo_SetVehicleColorsCallback, false);
            return;
        }
        if(!slotNames || !slotColors || !bodyColor)
        {
            Rpc(RpcDo_SetVehicleColorsCallback, false);
            return;
        }
        modsComponent.ApplyColorsWithAuthority(slotNames, slotColors, bodyColor);
        RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicleEntity);
        if (vehicleManager)
        {
            int garageId = vehicleManager.GetGarageId();
            if (garageId > 0)
            {
                SaveVehicleColors(garageId, slotNames, slotColors, bodyColor);
            }
        }
        
        Rpc(RpcDo_SetVehicleColorsCallback, true);
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_SetVehicleColorsCallback(bool success)
    {
        if(RL_Utils.IsDedicatedServer()) return;
        if(success)
            RL_Utils.Notify("Vehicle Colors Applied", "VEHICLE", 5, RL_NotificationType.SUCCESS);
        else
            RL_Utils.Notify("Failed to Apply Colors", "VEHICLE", 5, RL_NotificationType.ERROR);
    }
    
    protected void SaveVehicleColors(int garageId, array<string> slotNames, array<int> slotColors, int bodyColor)
    {
        JsonSaveContext jsonCtx = new JsonSaveContext();
        jsonCtx.WriteValue("slotNames", slotNames);
        jsonCtx.WriteValue("slotColors", slotColors);
        jsonCtx.WriteValue("bodyColor", bodyColor);
        
        RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
        garageHelper.UpdateVehicleColors(garageId, jsonCtx.SaveToString());
    }
}
