// A category tab in the item shop header. Selection is owned by RL_ItemShopUI.
class RL_ItemShopTabComponent : ScriptedWidgetComponent
{
	protected static const float FADE_SPEED = 10.0;

	protected Widget m_wRoot;
	protected TextWidget m_wLabel;
	protected TextWidget m_wCount;
	protected Widget m_wUnderline;
	protected Widget m_wHover;

	protected int m_iCategoryId = -1;
	protected bool m_bSelected;
	protected bool m_bFocused;
	protected bool m_bHovered;

	// (RL_ItemShopTabComponent tab)
	protected ref ScriptInvoker m_OnActivated;

	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wLabel = TextWidget.Cast(w.FindAnyWidget("TabLabel"));
		m_wCount = TextWidget.Cast(w.FindAnyWidget("TabCount"));
		m_wUnderline = w.FindAnyWidget("TabUnderline");
		m_wHover = w.FindAnyWidget("TabHover");
		if (m_wHover) m_wHover.SetOpacity(0);
		ApplySelected();
	}

	ScriptInvoker GetOnActivated()
	{
		if (!m_OnActivated) m_OnActivated = new ScriptInvoker();
		return m_OnActivated;
	}

	void SetData(int categoryId, string label, int itemCount)
	{
		m_iCategoryId = categoryId;
		if (m_wLabel) m_wLabel.SetText(label);
		if (m_wCount) m_wCount.SetText(itemCount.ToString());
	}

	int GetCategoryId()
	{
		return m_iCategoryId;
	}

	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	void SetSelected(bool selected)
	{
		m_bSelected = selected;
		ApplySelected();
	}

	protected void ApplySelected()
	{
		if (m_wUnderline) m_wUnderline.SetVisible(m_bSelected);
		if (m_wLabel)
		{
			// Widget colors are linear; convert from the sRGB palette (ARGB).
			if (m_bSelected) m_wLabel.SetColor(Color.FromIntSRGB(0xFFF5A623));
			else m_wLabel.SetColor(Color.FromIntSRGB(0xBED6DAE2));
		}
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_OnActivated) m_OnActivated.Invoke(this);
		return false;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		m_bHovered = true;
		UpdateHover();
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		m_bHovered = false;
		UpdateHover();
		return false;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		m_bFocused = true;
		UpdateHover();
		return false;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		m_bFocused = false;
		UpdateHover();
		return false;
	}

	protected void UpdateHover()
	{
		float opacity;
		if (m_bFocused || m_bHovered) opacity = 1;
		if (m_wHover) AnimateWidget.Opacity(m_wHover, opacity, FADE_SPEED);
	}

	override void HandlerDeattached(Widget w)
	{
		if (m_wHover) AnimateWidget.StopAllAnimations(m_wHover);
		if (m_OnActivated) m_OnActivated.Clear();
	}
}
