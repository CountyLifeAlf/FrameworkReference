class RL_CoolButtonComponent : SCR_ScriptedWidgetComponent
{
	private const string HOVER_WIDGET_NAME = "RLButtonHover";
	private const string INNER_BUTTON_NAME = "InnerInputButton";
	private const float FADE_SPEED = 8.0;

	private ImageWidget m_wHover;
	private SCR_InputButtonComponent m_InputButton;

	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		m_wHover = ImageWidget.Cast(w.FindAnyWidget(HOVER_WIDGET_NAME));
		if (m_wHover)
			m_wHover.SetOpacity(0);

		Widget innerButton = w.FindAnyWidget(INNER_BUTTON_NAME);
		if (innerButton)
			m_InputButton = SCR_InputButtonComponent.Cast(innerButton.FindHandler(SCR_InputButtonComponent));
	}

	SCR_InputButtonComponent GetInputButton()
	{
		return m_InputButton;
	}

	static SCR_InputButtonComponent FindInputButton(string rootName, notnull Widget parent)
	{
		Widget root = parent.FindAnyWidget(rootName);
		if (!root)
			return null;

		RL_CoolButtonComponent comp = RL_CoolButtonComponent.Cast(root.FindHandler(RL_CoolButtonComponent));
		if (comp)
			return comp.GetInputButton();

		Widget innerButton = root.FindAnyWidget(INNER_BUTTON_NAME);
		if (!innerButton)
			return null;

		return SCR_InputButtonComponent.Cast(innerButton.FindHandler(SCR_InputButtonComponent));
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_wHover)
			AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_wHover)
			AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		if (m_wHover)
			AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		return false;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		if (m_wHover)
			AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}
}
