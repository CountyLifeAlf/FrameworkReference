class RL_ShopItemNodeData : Managed
{
	protected ref RL_BaseShopItem m_ShopItem;
	protected bool m_bIsEquipped;
	protected bool m_bIsDisabled;
	protected bool m_bInCart;
	protected ResourceName m_ParentPrefab;
	protected string m_sBuyPrice;
	protected string m_sSellPrice;
	
	void RL_ShopItemNodeData(RL_BaseShopItem shopItem = null)
	{
		m_ShopItem = shopItem;
		m_bIsEquipped = false;
		m_bIsDisabled = false;
	}
	
	RL_BaseShopItem GetShopItem()
	{
		return m_ShopItem;
	}
	
	bool IsEquipped()
	{
		return m_bIsEquipped;
	}
	
	void SetEquipped(bool equipped)
	{
		m_bIsEquipped = equipped;
	}
	
	bool IsDisabled()
	{
		return m_bIsDisabled;
	}
	
	void SetDisabled(bool disabled)
	{
		m_bIsDisabled = disabled;
	}
	
	bool IsInCart()
	{
		return m_bInCart;
	}
	
	void SetInCart(bool inCart)
	{
		m_bInCart = inCart;
	}
	
	ResourceName GetParentPrefab()
	{
		return m_ParentPrefab;
	}
	
	void SetParentPrefab(ResourceName parent)
	{
		m_ParentPrefab = parent;
	}
	
	string GetBuyPrice()
	{
		return m_sBuyPrice;
	}
	
	void SetBuyPrice(string price)
	{
		m_sBuyPrice = price;
	}
	
	string GetSellPrice()
	{
		return m_sSellPrice;
	}
	
	void SetSellPrice(string price)
	{
		m_sSellPrice = price;
	}
	
	bool HasPriceData()
	{
		return !m_sBuyPrice.IsEmpty() || !m_sSellPrice.IsEmpty();
	}
	
	static RL_ShopItemNodeData Create(RL_BaseShopItem shopItem)
	{
		return new RL_ShopItemNodeData(shopItem);
	}
}