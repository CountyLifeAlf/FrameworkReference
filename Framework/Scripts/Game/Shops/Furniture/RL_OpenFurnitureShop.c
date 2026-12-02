class RL_OpenFurnitureShop : RL_OpenShopBaseAction
{
    protected RL_FurnitureShopUI m_shopMenu;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Furniture Shop", pUserEntity);
		
		super.PerformAction(pOwnerEntity, pUserEntity);
		if(!m_character) return;

        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_FurnitureShopMenu); 
		if (!menuBase) return;
        m_shopMenu = RL_FurnitureShopUI.Cast(menuBase);
		if (!m_shopMenu) return;
		m_shopMenu.SetEntities(pOwnerEntity, pUserEntity);
		if (!m_shopId) return;
		m_shopMenu.SetShopId(m_shopId);

		m_character.LoadFurnitureShop(m_shopMenu, m_shopId);
	}
	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Furniture Shop";

		return true;
	}
}