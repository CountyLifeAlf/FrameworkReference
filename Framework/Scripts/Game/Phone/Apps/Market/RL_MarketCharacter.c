modded class SCR_ChimeraCharacter
{
    protected ref array<ref RL_BaseShopItem> m_aMarketItems = {};
    protected ref ScriptInvoker m_OnMarketUpdated = new ScriptInvoker();
    protected ref RL_MarketDbHelper m_marketDbHelper;

    ScriptInvoker GetOnMarketUpdated()
    {
        return m_OnMarketUpdated;
    }

    array<ref RL_BaseShopItem> GetMarketItems()
    {
        return m_aMarketItems;
    }

    void FetchMarketPrices()
    {
        if (!IsValidCharacter()) return;

        Rpc(RpcAsk_GetMarketPrices);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetMarketPrices()
    {
        RL_Utils.LogRpcAsk("RpcAsk_GetMarketPrices", this);
		if (IsDeleted()) return;
        if (!m_marketDbHelper)
            m_marketDbHelper = RL_MarketDbHelper.GetInstance();

        m_marketDbHelper.LoadMarketPrices(this, "OnMarketPricesLoaded");
    }

    void OnMarketPricesLoaded(bool success, string data)
    {
        if (!success || !data || data.IsEmpty())
        {
            Print("RL_MarketCharacter: Failed to load market prices", LogLevel.WARNING);
            return;
        }

        CastMarketData(data);
        Rpc(RpcDo_GetMarketPricesCallback, success, data);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_GetMarketPricesCallback(bool success, string data)
    {
        if (RL_Utils.IsDedicatedServer()) return;

        if (!success || !data || data.IsEmpty())
            return;

        CastMarketData(data);
        if (m_OnMarketUpdated)
            m_OnMarketUpdated.Invoke();
    }

    protected void CastMarketData(string data)
    {
        RL_BaseShopArray marketArray = new RL_BaseShopArray();
        marketArray.ExpandFromRAW(data);

        if (marketArray.data)
            m_aMarketItems = marketArray.data;
    }
}
