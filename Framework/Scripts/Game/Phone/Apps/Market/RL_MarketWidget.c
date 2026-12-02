sealed class RL_MarketWidget : RL_AppBaseWidget
{
    protected Widget m_contentLayout;
    protected Widget m_noItemsText;
    private const string m_marketEntryLayout = "{E3E8FA787F6928C8}UI/Layouts/Phone/Apps/Market/MarketEntryWidget.layout";

    override protected void HandlerAttached(Widget w)
    {
        super.HandlerAttached(w);
        if(!m_wRoot || !m_character) return;
        
        m_contentLayout = m_wRoot.FindAnyWidget("ContentLayout");
        m_noItemsText = m_wRoot.FindAnyWidget("NoItemsText");
        if(!m_contentLayout || !m_character)
            return;
        
        m_character.GetOnMarketUpdated().Insert(OnMarketUpdated);
        m_character.FetchMarketPrices();
    }

    void OnMarketUpdated()
    {
        if(RL_Utils.IsDedicatedServer()) return;
        if(!m_character) return;
        if(!m_contentLayout) return;

        // Clear existing widgets
        while (m_contentLayout.GetChildren())
        {
            m_contentLayout.GetChildren().RemoveFromHierarchy();
        }

        array<ref RL_BaseShopItem> marketItems = m_character.GetMarketItems();
        if(!marketItems || marketItems.Count() == 0)
        {
            if(m_noItemsText)
                m_noItemsText.SetVisible(true);
            return;
        }

        if(m_noItemsText)
            m_noItemsText.SetVisible(false);

        int currentPlayers = RL_ShopUtils.GetCurrentPlayerCount();
        int currentPolice = RL_Utils.GetPoliceOnlineCount();

        foreach(RL_BaseShopItem item : marketItems)
        {
            if(!item) continue;
            
            int currentPrice = RL_ShopUtils.CalculateDynamicSellPrice(item, currentPlayers, currentPolice);
            if(currentPrice <= 0) continue;

            Widget newWidget = GetGame().GetWorkspace().CreateWidgets(m_marketEntryLayout, m_contentLayout);
            if(!newWidget) continue;

            RL_MarketEntryWidget entryWidget = RL_MarketEntryWidget.Cast(newWidget.FindHandler(RL_MarketEntryWidget));
            if(!entryWidget) continue;

            string itemName = RL_ShopUtils.GetEntityDisplayName(item.GetPrefab());

            float supplyFactor = item.GetSupplyFactor();
            float popFactor = RL_ShopUtils.CalculatePopFactor(currentPlayers, item.GetPopThreshold(), item.GetPopMinFactor());
            float policeFactor = RL_ShopUtils.CalculatePoliceFactor(currentPolice, item.GetPoliceThreshold(), item.GetPoliceMinFactor(), item.GetPoliceMaxFactor());
            float combinedFactor = supplyFactor * popFactor * policeFactor;

            entryWidget.SetInfo(itemName, item.GetSellPrice(), combinedFactor, currentPrice);
        }
    }

    void ~RL_MarketWidget()
    {
        if (m_character)
            m_character.GetOnMarketUpdated().Remove(OnMarketUpdated);
    }
}
