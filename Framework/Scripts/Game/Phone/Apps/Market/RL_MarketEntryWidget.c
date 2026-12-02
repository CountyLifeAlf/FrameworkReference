sealed class RL_MarketEntryWidget : ScriptedWidgetComponent
{
    protected TextWidget m_wTitle;
    protected TextWidget m_wBasePrice;
    protected TextWidget m_wSupplyFactor;
    protected TextWidget m_wCurrentPrice;

    protected static const ref Color COLOR_SUPPLY_HIGH = new Color(0.5, 0.8, 0.5, 1.0);
    protected static const ref Color COLOR_SUPPLY_MID = new Color(0.8, 0.6, 0.2, 1.0);
    protected static const ref Color COLOR_SUPPLY_LOW = new Color(0.8, 0.3, 0.3, 1.0);

    override protected void HandlerAttached(Widget w)
    {
        super.HandlerAttached(w);

        m_wTitle = TextWidget.Cast(w.FindAnyWidget("title"));
        m_wBasePrice = TextWidget.Cast(w.FindAnyWidget("basePrice"));
        m_wSupplyFactor = TextWidget.Cast(w.FindAnyWidget("supplyFactor"));
        m_wCurrentPrice = TextWidget.Cast(w.FindAnyWidget("currentPrice"));
    }

    void SetInfo(string itemName, int basePrice, float supplyFactor, int currentPrice)
    {
        if (m_wTitle)
            m_wTitle.SetText(itemName);

        if (m_wBasePrice)
            m_wBasePrice.SetText(string.Format("$%1", basePrice));

        if (m_wSupplyFactor)
        {
            m_wSupplyFactor.SetText(FormatFloat(supplyFactor));

            // Color code: green >= 0.9, amber 0.5-0.89, red < 0.5
            if (supplyFactor >= 0.9)
                m_wSupplyFactor.SetColor(COLOR_SUPPLY_HIGH);
            else if (supplyFactor >= 0.5)
                m_wSupplyFactor.SetColor(COLOR_SUPPLY_MID);
            else
                m_wSupplyFactor.SetColor(COLOR_SUPPLY_LOW);
        }

        if (m_wCurrentPrice)
            m_wCurrentPrice.SetText(string.Format("$%1", currentPrice));
    }

    protected string FormatFloat(float value)
    {
        int hundredths = Math.Round(value * 100);
        int wholePart = hundredths / 100;
        int decPart = Math.AbsInt(hundredths % 100);
        string decStr;
        if (decPart < 10)
            decStr = "0" + decPart.ToString();
        else
            decStr = decPart.ToString();
        return string.Format("%1.%2", wholePart, decStr);
    }
}
