class RL_OpenVehicleShop : RL_OpenShopBaseAction
{
	protected RL_VehicleSystemComponent m_spawnComponent;
    protected RL_VehicleShopUI m_shopMenu;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Vehicle Shop", pUserEntity);

		super.PerformAction(pOwnerEntity, pUserEntity);
		if(!m_character) return;

        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_VehicleShopMenu); 
		if (!menuBase) return;
        m_shopMenu = RL_VehicleShopUI.Cast(menuBase);
		if (!m_shopMenu) return;
		m_shopMenu.SetEntities(pOwnerEntity, pUserEntity);
		if (!m_shopId) return;
		m_shopMenu.SetShopId(m_shopId);

		m_character.LoadVehicleShop(m_shopMenu, m_shopId);
	}
	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Vehicle Shop";

		return true;
	}
}