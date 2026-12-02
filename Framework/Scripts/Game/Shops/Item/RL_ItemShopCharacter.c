modded class SCR_ChimeraCharacter
{
    protected RL_ItemShopUI m_itemShopMenu;

    void LoadItemShop(RL_ItemShopUI shopUi, int shopId)
    {
		if (RL_Utils.IsDedicatedServer())
			return;

        m_itemShopMenu = shopUi;
		SCR_ChimeraCharacter dumpCastCharacter = SCR_ChimeraCharacter.Cast(this);
        dumpCastCharacter.LoadShop(shopUi, shopId, "Item");
    }
}