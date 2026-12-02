class RL_GarageItemNodeData : RL_ShopItemNodeData
{
	protected ref RL_GarageItem m_GarageItem;
	protected string m_sPlate;
	
	RL_GarageItem GetGarageItem()
	{
		return m_GarageItem;
	}
	
	void SetPlate(string plate)
	{
		m_sPlate = plate;
		SetBuyPrice(plate);
	}
	
	string GetPlate()
	{
		return m_sPlate;
	}
	
	static RL_GarageItemNodeData Create(RL_GarageItem garageItem)
	{
		RL_GarageItemNodeData data = new RL_GarageItemNodeData();
		data.m_GarageItem = garageItem;
		return data;
	}
}
