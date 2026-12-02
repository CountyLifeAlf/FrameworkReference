//! One Market-Bait category tile (or the "My posts" tile): icon, name and how many ads it has. A focusable button,
//! so the D-pad moves between tiles and A opens one; the outline lights up on focus or hover.
class RL_MarketplaceTileComponent : ScriptedWidgetComponent
{
	protected Widget m_wRoot;
	protected TextWidget m_wName;
	protected TextWidget m_wCount;
	protected ImageWidget m_wIconBg;
	protected ImageWidget m_wIconGlyph;

	protected RL_MarketplaceWidget m_App;
	protected int m_iCategory;
	protected bool m_bHighlighted;
	protected bool m_bDimmed;

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wName = TextWidget.Cast(w.FindAnyWidget("nameText"));
		m_wCount = TextWidget.Cast(w.FindAnyWidget("countText"));
		m_wIconBg = ImageWidget.Cast(w.FindAnyWidget("iconBg"));
		m_wIconGlyph = ImageWidget.Cast(w.FindAnyWidget("iconGlyph"));
		RL_MarketplaceVisuals.InitFrame(w, true);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		m_App = null;
	}

	//------------------------------------------------------------------------------------------------
	//! category: a category ID, or RL_MarketplaceRules.LIST_MINE for the "My posts" tile.
	void Init(notnull RL_MarketplaceWidget app, int category)
	{
		m_App = app;
		m_iCategory = category;
		RL_MarketplaceVisuals.SetIcon(m_wIconBg, m_wIconGlyph, category);
		if (m_wName)
		{
			if (category == RL_MarketplaceRules.LIST_MINE)
				m_wName.SetText("My posts");
			else
				m_wName.SetText(RL_MarketplaceRules.CategoryName(category));
		}
		UpdateLook();
	}

	//------------------------------------------------------------------------------------------------
	int GetCategory()
	{
		return m_iCategory;
	}

	//------------------------------------------------------------------------------------------------
	void SetCount(int count)
	{
		if (!m_wCount) return;

		Color color = RL_MarketplaceRules.CategoryColor(m_iCategory);
		if (m_iCategory == RL_MarketplaceRules.LIST_MINE)
		{
			m_wCount.SetText(count.ToString() + " of " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts used");
		}
		else if (count <= 0)
		{
			m_wCount.SetText("Nothing yet");
			color = Color.FromSRGBA(120, 132, 156, 255);
		}
		else if (count == 1)
		{
			m_wCount.SetText("1 listing");
		}
		else
		{
			m_wCount.SetText(count.ToString() + " listings");
		}
		m_wCount.SetColor(color);
	}

	//------------------------------------------------------------------------------------------------
	//! Dimmed tiles (houses and vehicles while picking a category for a new post) can't be focused or pressed.
	void SetDimmed(bool dimmed)
	{
		m_bDimmed = dimmed;
		if (m_wRoot)
		{
			m_wRoot.SetEnabled(!dimmed);
			if (dimmed)
				m_wRoot.SetOpacity(0.35);
			else
				m_wRoot.SetOpacity(1);
		}
		UpdateLook();
	}

	//------------------------------------------------------------------------------------------------
	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLook()
	{
		if (m_wRoot) RL_MarketplaceVisuals.SetFrameColor(m_wRoot, RL_MarketplaceRules.CategoryColor(m_iCategory), m_bHighlighted && !m_bDimmed);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (button != 0 || m_bDimmed || !m_App) return false;
		m_App.OnTileClicked(m_iCategory);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnFocus(Widget w, int x, int y)
	{
		m_bHighlighted = true;
		UpdateLook();
		if (m_App) m_App.OnTileFocused(this);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnFocusLost(Widget w, int x, int y)
	{
		m_bHighlighted = false;
		UpdateLook();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		m_bHighlighted = true;
		UpdateLook();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (GetGame().GetWorkspace().GetFocusedWidget() == m_wRoot) return false;
		m_bHighlighted = false;
		UpdateLook();
		return false;
	}
}
