[ComponentEditorProps(category: "GameScripted/Liquids", description: "Buys gasoline from tankers parked at this gas pump")]
class RL_GasolineSalePointComponentClass : ScriptComponentClass
{
}

//! Gasoline buy-back at a gas pump. Both pump prefabs (Gas_Station_Pump, Pump_And_Dump_Pumps) switch Sale Enabled on, so
//! every pump buys unless a placement unticks it (Blake 2026-11-06). The price follows the RL_FuelStock market row, so
//! selling here moves the same supply factor as selling jerrycans did, and with it the pump fuel price.
class RL_GasolineSalePointComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.CheckBox, "Buys gasoline here. The pump prefabs tick it; untick it on a placement that shouldn't buy.")]
	protected bool m_bSaleEnabled;

	[Attribute("15", UIWidgets.Auto, "The tanker must stay within this many metres of the pump")]
	protected float m_fSaleRadius;

	[Attribute("135", UIWidgets.Auto, "Litres drained per second (135 empties a 40,000 L tanker in about 5 minutes)")]
	protected float m_fLitresPerSecond;

	//! The market row is the old jerrycan, which was 500 L of oil.
	static const float LITRES_PER_FUEL_STOCK = 500;

	bool IsSaleEnabled()
	{
		return m_bSaleEnabled;
	}

	float GetSaleRadius()
	{
		return m_fSaleRadius;
	}

	float GetLitresPerSecond()
	{
		return m_fLitresPerSecond;
	}

	//! Server: the jerrycan's dynamic sell price spread over its 500 L. 0 while the market price isn't loaded.
	static float GetPricePerLitre()
	{
		RL_BaseShopItem item = SCR_FuelSupportStationComponent.GetFuelStockMarketItem();
		if (!item)
			return 0;

		int unitPrice = RL_ShopUtils.CalculateDynamicSellPrice(item, RL_ShopUtils.GetCurrentPlayerCount(), RL_Utils.GetPoliceOnlineCount());
		if (unitPrice <= 0)
			unitPrice = item.GetSellPrice();
		if (unitPrice <= 0)
			return 0;

		float price = unitPrice;
		return price / LITRES_PER_FUEL_STOCK;
	}
}
