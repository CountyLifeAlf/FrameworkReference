modded class SCR_GarbageSystem
{
    

	void ResetLifetime(IEntity targetVehicle)
	{
        float maxLifetime = GetLifetime(targetVehicle);
        if (maxLifetime == -1) {
            Insert(targetVehicle, 3600, true);
            maxLifetime = GetLifetime(targetVehicle);
        }
        float remainingLifeTime = GetRemainingLifetime(targetVehicle);
        float diff = maxLifetime - remainingLifeTime;
        if(diff < 45) return;

        PrintFormat("[RL_GarbageSystem] ResetLifetime diff=%1 maxLifetime=%2 remainingLifeTime=%3 ent=%4", diff, maxLifetime, remainingLifeTime, targetVehicle);

		Bump(targetVehicle, diff);
	}
    override protected bool OnBeforeDelete(IEntity entity) {
        if(!entity || entity.IsDeleted()) return false;
        PrintFormat("[RL_GarbageSystem] OnBeforeDelete %1", entity);
        Vehicle eVehicle = Vehicle.Cast(entity);
        if(eVehicle)
        {
            Print("[RL_GarbageSystem] OnBeforeDelete Vehicle");
            if(eVehicle.IsOccupied())
            {
                Print("[RL_GarbageSystem] OnBeforeDelete Vehicle Occupied, not deleting");
                return false;
            }
            if(RL_EscortVehicle.Cast(entity)) return true;
            RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(entity);
            if(!vehicleMgr) return true;
            int garageId = vehicleMgr.GetGarageId();
            if(!garageId || garageId < 1) return true;
			RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
            if (garageHelper) garageHelper.UpdateGarageState(garageId, 0);
		}

        return true;
    }
}
