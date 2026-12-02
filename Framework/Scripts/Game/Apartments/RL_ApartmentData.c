class RL_ApartmentGetResponse : JsonApiStruct
{
	protected bool success;
	protected string message;
	protected string apartment;
	protected int buyPrice;
	protected int sellPrice;
	protected int ownerCid;
	protected ref array<ref RL_BaseUpgradeJsonData> upgrades;
	protected ref array<ref RL_DynamicUpgradeJsonData> dynamicUpgrades;
	
	void RL_ApartmentGetResponse()
	{
		RegV("success");
		RegV("message");
		RegV("apartment");
		RegV("buyPrice");
		RegV("sellPrice");
		RegV("ownerCid");
		RegV("upgrades");
		RegV("dynamicUpgrades");
	}
	
	bool GetSuccess()
	{
		return success;
	}
	
	string GetMessage()
	{
		return message;
	}
	
	string GetApartment()
	{
		return apartment;
	}
	
	int GetBuyPrice()
	{
		return buyPrice;
	}
	
	int GetSellPrice()
	{
		return sellPrice;
	}
	
	int GetOwnerCid()
	{
		return ownerCid;
	}
	
	array<ref RL_BaseUpgradeJsonData> GetUpgrades()
	{
		return upgrades;
	}

	array<ref RL_DynamicUpgradeJsonData> GetDynamicUpgrades()
	{
		return dynamicUpgrades;
	}
}

class RL_ApartmentUpgradeRequestData
{
	int upgradeType;
	string upgradeName;
	int upgradePrice;
	string resourceNamePrefab;
}

class RL_ApartmentUpgradePurchaseResponse : RL_BaseUpgradePurchaseResponse
{
	void RL_ApartmentUpgradePurchaseResponse()
	{
		// base class handles all the common fields
	}
	
	string GetApartment()
	{
		return GetPropertyId();
	}
}

class RL_ApartmentBuyResponse : RL_BasePropertyPurchaseResponse
{
	void RL_ApartmentBuyResponse()
	{
		// baseD class handles all the common fields
	}
	
	string GetApartment()
	{
		return GetPropertyId();
	}
}

// Apartment sell response - extends base class
class RL_ApartmentSellResponse : RL_BasePropertyPurchaseResponse
{
	void RL_ApartmentSellResponse()
	{
		// borat handles all the common fields
	}
	
	string GetApartment()
	{
		return GetPropertyId();
	}
}

class RL_ApartmentOwnershipResponse : JsonApiStruct
{
	protected bool success;
	protected bool ownsApartment;
	protected string apartment;
	protected string error;
	
	void RL_ApartmentOwnershipResponse()
	{
		RegV("success");
		RegV("ownsApartment");
		RegV("apartment");
		RegV("error");
	}
	
	bool GetSuccess()
	{
		return success;
	}
	
	bool GetOwnsApartment()
	{
		return ownsApartment;
	}
	
	string GetApartment()
	{
		return apartment;
	}
	
	string GetError()
	{
		return error;
	}
} 