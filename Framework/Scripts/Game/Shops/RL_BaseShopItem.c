class RL_BaseShopItem : JsonApiStruct
{
    int id;
    string prefab;
    int price;
    int sellPrice;
    int category = 1;
    float supplyFactor = 1.0;
    int popThreshold = 100;
    float popMinFactor = 1.0;
    int policeThreshold = 5;
    float policeMinFactor = 1.0;
    float policeMaxFactor = 1.0;
    // Required donator level (0 = none). Locked rows are display-only; the server refuses them.
    int donatorLevel = 0;

    void RL_BaseShopItem()
    {
        RegV("id");
        RegV("prefab");
        RegV("price");
        RegV("sellPrice");
        RegV("category");
        RegV("supplyFactor");
        RegV("popThreshold");
        RegV("popMinFactor");
        RegV("policeThreshold");
        RegV("policeMinFactor");
        RegV("policeMaxFactor");
        RegV("donatorLevel");
    }
    int GetId()
	{
		return id;
	}
	string GetPrefab()
	{
		return prefab;
	}
    int GetPrice()
	{
		return price;
	}
    int GetSellPrice()
	{
		return sellPrice;
	}
    int GetDonatorLevel()
	{
		return donatorLevel;
	}
    bool IsDonatorItem()
	{
		return donatorLevel > 0;
	}
    int GetCategory()
	{
        if(!category)
            return 1;
            
		return category;
	}
    float GetSupplyFactor()
    {
        if (supplyFactor <= 0)
            return 1.0;
        return supplyFactor;
    }
    int GetPopThreshold()
    {
        return popThreshold;
    }
    float GetPopMinFactor()
    {
        if (popMinFactor <= 0)
            return 1.0;
        return popMinFactor;
    }
    int GetPoliceThreshold()
    {
        return policeThreshold;
    }
    float GetPoliceMinFactor()
    {
        if (policeMinFactor <= 0)
            return 1.0;
        return policeMinFactor;
    }
    float GetPoliceMaxFactor()
    {
        if (policeMaxFactor <= 0)
            return 1.0;
        return policeMaxFactor;
    }
}
class RL_BaseShopArray : JsonApiStruct
{
    ref array<ref RL_BaseShopItem> data = {};

    void RL_BaseShopArray()
    {
        RegV("data");
    }
}
