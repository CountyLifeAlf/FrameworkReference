// Static brand-gradient box shown behind a widget while it is hovered (mouse) or focused (gamepad).
// The gradient is a fixed image (NLR_HoverGradientBox); only its opacity fades in and out.
// Attach to the widget that receives the events (a list row, or an overlay wrapping a button/edit box)
// and give it a descendant image named m_sGradientWidgetName. Optionally recolours a descendant text
// (m_sTextWidgetName) while hovered; applied a frame later so it wins over the list's own hover colour.
class RL_HoverGradientComponent : ScriptedWidgetComponent
{
	[Attribute("NLR_HoverGradient", desc: "Descendant image shown on hover/focus")]
	protected string m_sGradientWidgetName;

	[Attribute("12", desc: "Fade speed (higher is faster)")]
	protected float m_fFadeSpeed;

	[Attribute("", desc: "Optional descendant text recoloured while hovered/focused")]
	protected string m_sTextWidgetName;

	[Attribute("0.957 0.816 0.435 1", UIWidgets.ColorPicker, desc: "Text colour while hovered/focused (sRGB, brand gold #F4D06F)")]
	protected ref Color m_HoverTextColor;

	protected const float RL_TEXT_COLOR_SPEED = 20;

	protected Widget m_wGradient;
	protected Widget m_wText;
	protected ref Color m_DefaultTextColor;
	protected bool m_bHovered;

	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		m_wGradient = w.FindAnyWidget(m_sGradientWidgetName);
		if (m_wGradient)
			m_wGradient.SetOpacity(0);

		if (!m_sTextWidgetName.IsEmpty())
			m_wText = w.FindAnyWidget(m_sTextWidgetName);
		if (m_wText)
			m_DefaultTextColor = m_wText.GetColor();
	}

	override void HandlerDeattached(Widget w)
	{
		GetGame().GetCallqueue().Remove(RL_ApplyTextColor);
		super.HandlerDeattached(w);
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		RL_ShowGradient(true);
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		RL_ShowGradient(false);
		return false;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		RL_ShowGradient(true);
		return false;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		RL_ShowGradient(false);
		return false;
	}

	protected void RL_ShowGradient(bool show)
	{
		m_bHovered = show;

		if (m_wText)
		{
			GetGame().GetCallqueue().Remove(RL_ApplyTextColor);
			GetGame().GetCallqueue().CallLater(RL_ApplyTextColor, 0, false);
		}

		if (!m_wGradient)
			return;

		float target = 0;
		if (show)
			target = 1;

		AnimateWidget.Opacity(m_wGradient, target, m_fFadeSpeed);
	}

	protected void RL_ApplyTextColor()
	{
		if (!m_wText)
			return;

		// AnimateWidget replaces any colour animation already running on the text (e.g. the list's own hover)
		if (m_bHovered)
			AnimateWidget.Color(m_wText, m_HoverTextColor, RL_TEXT_COLOR_SPEED);
		else if (m_DefaultTextColor)
			AnimateWidget.Color(m_wText, m_DefaultTextColor, RL_TEXT_COLOR_SPEED);
	}
}
