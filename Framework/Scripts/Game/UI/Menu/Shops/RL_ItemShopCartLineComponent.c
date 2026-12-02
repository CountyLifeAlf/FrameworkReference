// One line in the item shop cart. Focusable (gamepad) and clickable; activating it
// removes the line. Presentation only: checkout is validated by the server.
class RL_ItemShopCartLineComponent : ScriptedWidgetComponent
{
	protected static const float FADE_SPEED = 10.0;

	protected Widget m_wRoot;
	protected TextWidget m_wName;
	protected TextWidget m_wDetail;
	protected TextWidget m_wPrice;
	protected Widget m_wHover;
	protected int m_iIndex = -1;

	// (RL_ItemShopCartLineComponent line)
	protected ref ScriptInvoker m_OnActivated;

	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wName = TextWidget.Cast(w.FindAnyWidget("CartLineName"));
		m_wDetail = TextWidget.Cast(w.FindAnyWidget("CartLineDetail"));
		m_wPrice = TextWidget.Cast(w.FindAnyWidget("CartLinePrice"));
		m_wHover = w.FindAnyWidget("CartLineHover");
		if (m_wHover) m_wHover.SetOpacity(0);
	}

	ScriptInvoker GetOnActivated()
	{
		if (!m_OnActivated) m_OnActivated = new ScriptInvoker();
		return m_OnActivated;
	}

	void SetData(int index, string name, string detail, string price)
	{
		m_iIndex = index;
		if (m_wName) m_wName.SetText(name);
		if (m_wDetail)
		{
			m_wDetail.SetText(detail);
			m_wDetail.SetVisible(!detail.IsEmpty());
		}
		if (m_wPrice) m_wPrice.SetText(price);
	}

	int GetIndex()
	{
		return m_iIndex;
	}

	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_OnActivated) m_OnActivated.Invoke(this);
		return false;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		return false;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}

	override void HandlerDeattached(Widget w)
	{
		if (m_wHover) AnimateWidget.StopAllAnimations(m_wHover);
		if (m_OnActivated) m_OnActivated.Clear();
	}
}
