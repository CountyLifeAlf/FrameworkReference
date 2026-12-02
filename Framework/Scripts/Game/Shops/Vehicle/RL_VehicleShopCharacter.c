modded class SCR_ChimeraCharacter
{
    protected RL_VehicleShopUI m_vehicleShopMenu;

    void LoadVehicleShop(RL_VehicleShopUI shopUi, int shopId)
    {
		if (RplSession.Mode() == RplMode.Dedicated && Replication.IsServer())
			return;

        m_vehicleShopMenu = shopUi;
        LoadShop(shopUi, shopId, "Vehicle");
    }
}