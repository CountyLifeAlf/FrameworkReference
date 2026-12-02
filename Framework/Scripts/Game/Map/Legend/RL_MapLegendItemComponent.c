//! On every clickable piece of the map legend (group headers and their checkbox, rows, results, search box, reset, hide,
//! tab). Forwards clicks and hover to the RL_MapLegendComponent on the layout root, which knows what each widget is.
class RL_MapLegendItemComponent : ScriptedWidgetComponent
{
	protected Widget m_wRoot;
	protected RL_MapLegendComponent m_Legend;

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		m_wRoot = w;
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		m_Legend = null;
		super.HandlerDeattached(w);
	}

	//------------------------------------------------------------------------------------------------
	void SetLegend(RL_MapLegendComponent legend)
	{
		m_Legend = legend;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_Legend)
			m_Legend.OnItemClicked(m_wRoot);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_Legend)
			m_Legend.OnItemHovered(m_wRoot);
		return false;
	}
}
