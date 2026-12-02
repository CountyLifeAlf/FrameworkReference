class RL_GarageItem : JsonApiStruct
{
    int id;
    string characterId;
    string prefab;
    int active;
    int category;
    int vehiclePrice;
    string vehicleColors;
    float fuel = -1;
    string hitZones;
    string licensePlate;
    RL_ELicensePlateType plateType;

    void RL_GarageItem()
    {
        RegV("id");
        RegV("characterId");
        RegV("prefab");
		RegV("active");
        RegV("category");
        RegV("vehiclePrice");
        RegV("vehicleColors");
        RegV("fuel");
        RegV("hitZones");
        RegV("licensePlate");
        RegV("plateType");
    }
    int GetVehicleId()
    {
        return id;
    }
    string GetCharacterId()
    {
        return characterId;
    }
	string GetPrefab()
	{
		return prefab;
	}
    int GetStatus()
	{
		return active;
	}

    int GetCategory()
    {
        return category;
    }
    
    void SetStatus(int newStatus) { active = newStatus; }

    int GetVehiclePrice()
    {
        return vehiclePrice;
    }
    
    string GetVehicleColors()
    {
        return vehicleColors;
    }
    
    float GetFuel()
    {
        return fuel;
    }
    
    string GetHitZones()
    {
        return hitZones;
    }
    
    string GetLicensePlate()
    {
        return licensePlate;
    }
    
    RL_ELicensePlateType GetPlateType()
    {
        return plateType;
    }
    
    static RL_GarageItem Create(string sCharacterId, string sPrefab, string sLicensePlate = "", RL_ELicensePlateType ePlateType = RL_ELicensePlateType.CIV)
	{
		RL_GarageItem vehicle();
        vehicle.characterId = sCharacterId;
		vehicle.prefab = sPrefab;
        vehicle.active = 1;
        vehicle.vehicleColors = "";
        vehicle.licensePlate = sLicensePlate;
        vehicle.plateType = ePlateType;

		return vehicle;
	}
}
class RL_GarageArray : JsonApiStruct
{
    ref array<ref RL_GarageItem> data;

    void RL_GarageArray()
    {
        RegV("data");
    }
}
