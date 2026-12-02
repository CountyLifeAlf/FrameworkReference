// Invisible click area laid over a button painted into the slot machine art.
// Attach to a ButtonWidget whose child tree contains an ImageWidget named "Highlight".
class RL_SlotsHotspotComponent : ScriptedWidgetComponent
{
	[Attribute(defvalue: "0.25", desc: "Highlight opacity while hovered.")]
	protected float m_fHoverAlpha;

	[Attribute(defvalue: "0.45", desc: "Dark overlay opacity while the button is disabled.")]
	protected float m_fDisabledAlpha;

	protected ImageWidget m_wHighlight;
	protected bool m_bEnabled = true;
	protected bool m_bHovered;

	ref ScriptInvoker m_OnClicked = new ScriptInvoker();

	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		// Mouse-only: a focused button would be "clicked" by gamepad A, so these never take focus.
		w.SetFlags(WidgetFlags.NOFOCUS);
		m_wHighlight = ImageWidget.Cast(w.FindAnyWidget("Highlight"));
		UpdateHighlight();
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (button != 0 || !m_bEnabled) return false;
		m_OnClicked.Invoke();
		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		m_bHovered = true;
		UpdateHighlight();
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		m_bHovered = false;
		UpdateHighlight();
		return false;
	}

	void SetEnabled(bool enabled)
	{
		m_bEnabled = enabled;
		UpdateHighlight();
	}

	protected void UpdateHighlight()
	{
		if (!m_wHighlight) return;
		if (!m_bEnabled)
			m_wHighlight.SetColor(new Color(0, 0, 0, m_fDisabledAlpha));
		else if (m_bHovered)
			m_wHighlight.SetColor(new Color(1, 1, 1, m_fHoverAlpha));
		else
			m_wHighlight.SetColor(new Color(1, 1, 1, 0));
	}
}
