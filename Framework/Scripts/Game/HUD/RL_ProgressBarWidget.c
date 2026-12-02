
void RL_ProgressBarWidget_OnComplete(Widget progressWidget);
typedef func RL_ProgressBarWidget_OnComplete;

sealed class RL_ProgressBarWidget : SCR_ScriptedWidgetComponent
{
	protected TextWidget m_wTitle;
	protected TextWidget m_wPercentage;
	protected SCR_RadialProgressBarUIComponent m_radial;

	protected float m_fUpdateInterval = 50;
	protected float m_fCurrentProgress = 0.0;
	protected int m_iSteps;
	protected int m_iCurrentStep = 0;
	protected float m_fIncrementPerStep;
	protected int m_iStartTick;
	protected float m_fTotalMilliseconds;

	protected ref ScriptInvokerBase<RL_ProgressBarWidget_OnComplete> m_OnComplete;

	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("title"));
		m_wPercentage = TextWidget.Cast(m_wRoot.FindAnyWidget("percentage"));

		Widget circleW = m_wRoot.FindAnyWidget("progressCircle");
		if (circleW)
			m_radial = SCR_RadialProgressBarUIComponent.Cast(SCR_WidgetTools.FindHandlerInChildren(circleW, SCR_RadialProgressBarUIComponent));
	}

	void InitProgressBar(string titleText, int totalMilliseconds)
	{
		m_iSteps = Math.Ceil(totalMilliseconds / m_fUpdateInterval);
		if (m_iSteps < 1)
			m_iSteps = 1;
		m_fIncrementPerStep = 1.0 / m_iSteps;
		m_iStartTick = System.GetTickCount();
		m_fTotalMilliseconds = Math.Max(1, totalMilliseconds);

		if (m_wTitle)
			m_wTitle.SetText(titleText);
		if (m_wPercentage)
			m_wPercentage.SetText("0%");
		if (m_radial)
		{
			ImageWidget ring = m_radial.GetRadialProgressBarWidget();
			if (ring)
				ring.SetColor(new Color(0.0, 0.85, 1.0, 1.0));
			m_radial.SetProgress(0);
		}

		GetGame().GetCallqueue().CallLater(IncrementProgressBar, m_fUpdateInterval, true);
		GetGame().GetCallqueue().CallLater(OnComplete, totalMilliseconds);
	}

	protected void IncrementProgressBar()
	{
		m_iCurrentStep++;
		// Derive from elapsed time: a repeating 50 ms CallLater fires at most once per frame,
		// so per-step increments under-report at low FPS (e.g. 75% at 30 FPS when completion fires).
		m_fCurrentProgress = (System.GetTickCount() - m_iStartTick) / m_fTotalMilliseconds;
		if (m_fCurrentProgress > 1.0)
			m_fCurrentProgress = 1.0;

		if (m_radial)
			m_radial.SetProgress(m_fCurrentProgress);

		if (m_wPercentage)
		{
			int pct = Math.Ceil(m_fCurrentProgress * 100);
			if (pct > 100)
				pct = 100;
			m_wPercentage.SetText(pct.ToString() + "%");
		}
	}

	bool IsComplete()
	{
		return m_fCurrentProgress >= 1.0;
	}

	protected void OnComplete()
	{
		GetGame().GetCallqueue().Remove(IncrementProgressBar);
		if (m_OnComplete)
			m_OnComplete.Invoke(m_wRoot);
	}

	ScriptInvokerBase<RL_ProgressBarWidget_OnComplete> GetOnComplete()
	{
		if (!m_OnComplete)
			m_OnComplete = new ScriptInvokerBase<RL_ProgressBarWidget_OnComplete>();
		return m_OnComplete;
	}

	override void HandlerDeattached(Widget w)
	{
		GetGame().GetCallqueue().Remove(IncrementProgressBar);
	}
}
