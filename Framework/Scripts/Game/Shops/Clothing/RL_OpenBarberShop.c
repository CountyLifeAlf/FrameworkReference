class RL_OpenBarberShop : RL_OpenShopBaseAction
{
    protected RL_ClothingShopUI m_shopMenu;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Barber Shop", pUserEntity);
		
		super.PerformAction(pOwnerEntity, pUserEntity);
		if(!m_character) return;

        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_ClothingShopMenu); 
		if (!menuBase) return;
        m_shopMenu = RL_ClothingShopUI.Cast(menuBase);
		if (!m_shopMenu) return;
		m_shopMenu.SetEntities(pOwnerEntity, m_character);
		if (!m_shopId) return;
		m_shopMenu.SetShopId(m_shopId);
		m_shopMenu.SetClothingShopType(2);

		m_character.LoadClothingShop(m_shopMenu, m_shopId);
	}
	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Barber Shop";

		return true;
	}
}