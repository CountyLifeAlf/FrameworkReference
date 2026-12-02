modded class SCR_ChimeraCharacter
{
	protected RL_ClothingShopUI m_clothingShopMenu;

	void LoadClothingShop(RL_ClothingShopUI shopUi, int shopId)
	{
		if (RL_Utils.IsDedicatedServer())
			return;
		m_clothingShopMenu = shopUi;
		SCR_ChimeraCharacter dumpCastCharacter = SCR_ChimeraCharacter.Cast(this);
		dumpCastCharacter.LoadShop(shopUi, shopId, "Clothing");
	}
}
