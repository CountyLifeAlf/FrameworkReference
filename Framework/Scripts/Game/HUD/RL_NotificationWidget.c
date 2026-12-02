class RL_NotificationWidget : SCR_ScriptedWidgetComponent
{
	protected TextWidget m_wTitle;
	protected TextWidget m_wContent;
	protected ImageWidget m_wIcon;
	protected SCR_RadialProgressBarUIComponent m_radial;

	protected float m_fUpdateInterval = 50;
	protected float m_fProgress = 1.0;
	protected float m_fDecrementPerStep;

	protected static const ref Color COLOR_PRIMARY = new Color(0.0, 0.85, 1.0, 1.0);
	protected static const ref Color COLOR_ERROR = new Color(1.0, 0.18, 0.545, 1.0);
	protected static const ref Color COLOR_WARNING = new Color(1.0, 0.45, 0.4, 1.0);
	protected static const ref Color COLOR_SUCCESS = new Color(0.45, 0.4, 0.85, 1.0);

	protected static const ResourceName ICON_IMAGESET = "{6980E83C053C9B5D}UI/Textures/Icons/icons_wrapperUI-128-glow.imageset";

	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		m_wTitle = TextWidget.Cast(w.FindAnyWidget("title"));
		m_wContent = TextWidget.Cast(w.FindAnyWidget("content"));
		m_wIcon = ImageWidget.Cast(w.FindAnyWidget("icon"));
		Widget circleW = w.FindAnyWidget("countdownCircle");
		if (circleW)
			m_radial = SCR_RadialProgressBarUIComponent.Cast(SCR_WidgetTools.FindHandlerInChildren(circleW, SCR_RadialProgressBarUIComponent));
	}

	void Init(string title, string content, int type, float durationSec, string imageOverride = "")
	{
		float totalMs = durationSec * 1000;
		int steps = Math.Ceil(totalMs / m_fUpdateInterval);
		if (steps < 1)
			steps = 1;
		m_fDecrementPerStep = 1.0 / steps;

		title.ToUpper();
		if (m_wTitle)
			m_wTitle.SetText(title);
		if (m_wContent)
			m_wContent.SetText(content);

		// Title and content stay white (layout); the type colour is carried by the icon and timer ring
		Color color = GetColorForType(type);
		if (m_wIcon)
		{
			string iconName = imageOverride;
			if (iconName.IsEmpty())
				iconName = GetIconForType(type);
			m_wIcon.LoadImageFromSet(0, ICON_IMAGESET, iconName);
			m_wIcon.SetColor(color);
		}
		if (m_radial)
		{
			ImageWidget ring = m_radial.GetRadialProgressBarWidget();
			if (ring)
				ring.SetColor(color);
			m_radial.SetProgress(1);
		}

		GetGame().GetCallqueue().CallLater(UpdateBar, m_fUpdateInterval, true);
	}

	protected void UpdateBar()
	{
		m_fProgress -= m_fDecrementPerStep;
		if (m_fProgress <= 0)
		{
			m_fProgress = 0;
			GetGame().GetCallqueue().Remove(UpdateBar);
			if (m_radial)
				m_radial.SetProgress(0);
			GetGame().GetCallqueue().CallLater(DeleteSelf, 500);
			return;
		}
		if (m_radial)
			m_radial.SetProgress(m_fProgress);
	}

	protected void DeleteSelf()
	{
		delete m_wRoot;
	}

	static Color GetColorForType(int type)
	{
		switch (type)
		{
			case RL_NotificationType.ERROR:   return COLOR_ERROR;
			case RL_NotificationType.WARNING: return COLOR_WARNING;
			case RL_NotificationType.SUCCESS: return COLOR_SUCCESS;
		}
		return COLOR_PRIMARY;
	}

	static string GetIconForType(int type)
	{
		switch (type)
		{
			case RL_NotificationType.ERROR:   return "cancelCircle";
			case RL_NotificationType.WARNING: return "exclamationCircle";
			case RL_NotificationType.SUCCESS: return "okCircle";
		}
		return "detailsCircle";
	}

	override void HandlerDeattached(Widget w)
	{
		GetGame().GetCallqueue().Remove(UpdateBar);
	}
}
