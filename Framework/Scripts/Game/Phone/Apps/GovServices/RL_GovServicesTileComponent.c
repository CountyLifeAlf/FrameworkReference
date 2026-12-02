//! One Government Services home tile (Code of Laws, Request Government). A focusable button: the D-pad moves between
//! tiles and A opens one; the outline lights up on focus or hover. Uses the Market-Bait frame and icon textures.
class RL_GovServicesTileComponent : ScriptedWidgetComponent
{
	protected Widget m_wRoot;
	protected TextWidget m_wName;
	protected TextWidget m_wDetail;
	protected ImageWidget m_wIconBg;
	protected ImageWidget m_wIconGlyph;

	protected RL_GovServicesWidget m_App;
	protected int m_iAction;
	protected Color m_Color;
	protected bool m_bHighlighted;

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wName = TextWidget.Cast(w.FindAnyWidget("nameText"));
		m_wDetail = TextWidget.Cast(w.FindAnyWidget("countText"));
		m_wIconBg = ImageWidget.Cast(w.FindAnyWidget("iconBg"));
		m_wIconGlyph = ImageWidget.Cast(w.FindAnyWidget("iconGlyph"));
		// Full-width tiles: the card slices keep their corners round at this width
		RL_MarketplaceVisuals.InitFrame(w, false);
		m_Color = Color.FromInt(Color.WHITE);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		m_App = null;
	}

	//------------------------------------------------------------------------------------------------
	void Init(notnull RL_GovServicesWidget app, int action, string name, string detail, ResourceName glyph, Color color)
	{
		m_App = app;
		m_iAction = action;
		m_Color = color;
		if (m_wName) m_wName.SetText(name);
		if (m_wDetail)
		{
			m_wDetail.SetText(detail);
			m_wDetail.SetColor(color);
		}
		RL_MarketplaceVisuals.ApplyTexture(m_wIconBg, RL_MarketplaceVisuals.ICON_BG);
		if (m_wIconBg) m_wIconBg.SetColor(color);
		RL_MarketplaceVisuals.ApplyTexture(m_wIconGlyph, glyph);
		if (m_wIconGlyph) m_wIconGlyph.SetColor(Color.FromInt(Color.WHITE));
		UpdateLook();
	}

	//------------------------------------------------------------------------------------------------
	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	//------------------------------------------------------------------------------------------------
	//! The focused / hovered tile gets a bright gold border; the others a dim slate one, so the selection is obvious.
	protected void UpdateLook()
	{
		if (!m_wRoot) return;
		if (m_bHighlighted)
			RL_MarketplaceVisuals.SetFrameColor(m_wRoot, Color.FromSRGBA(255, 214, 80, 255), true);
		else
			RL_MarketplaceVisuals.SetFrameColor(m_wRoot, Color.FromSRGBA(96, 116, 150, 255), true);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (button != 0 || !m_App) return false;
		m_App.OnTileClicked(m_iAction);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnFocus(Widget w, int x, int y)
	{
		m_bHighlighted = true;
		UpdateLook();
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
		// Hover takes focus, so the mouse and the D-pad never light two tiles at once
		m_bHighlighted = true;
		UpdateLook();
		if (m_wRoot && GetGame().GetWorkspace().GetFocusedWidget() != m_wRoot)
			GetGame().GetWorkspace().SetFocusedWidget(m_wRoot);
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
