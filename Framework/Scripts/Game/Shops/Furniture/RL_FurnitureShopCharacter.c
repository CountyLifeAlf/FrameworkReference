modded class SCR_ChimeraCharacter
{
    protected RL_FurnitureShopUI m_furnitureShopMenu;

    void LoadFurnitureShop(RL_FurnitureShopUI shopUi, int shopId)
    {
		if (RL_Utils.IsDedicatedServer())
			return;

        m_furnitureShopMenu = shopUi;
		SCR_ChimeraCharacter dumpCastCharacter = SCR_ChimeraCharacter.Cast(this);
        dumpCastCharacter.LoadShop(shopUi, shopId, "Furniture");
    }
}

class RL_FurnitureShopUtils
{
	//! Price after the AXEMAN perk discount. The server charges this; the menu shows it.
	static int GetPrice(SCR_ChimeraCharacter character, int basePrice)
	{
		if (basePrice < 1) return basePrice;
		float multiplier = RL_PerksUtils.GetReductionMultiplier(character, "AXEMAN", {0.10, 0.20});
		if (multiplier >= 1.0) return basePrice;
		return Math.Max(1, Math.Round(basePrice * multiplier));
	}
}
