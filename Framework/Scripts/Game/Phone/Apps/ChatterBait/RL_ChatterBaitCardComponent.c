//! One Chatter-Bait feed card: tier-matched frame, large status checkmark, author, department emblem, time and body.
//! Cards are reused, so SetMessage always sets every field.
class RL_ChatterBaitCardComponent : ScriptedWidgetComponent
{
	protected Widget m_wRoot;
	protected ImageWidget m_wFrameTop;
	protected ImageWidget m_wFrameMid;
	protected ImageWidget m_wFrameBot;
	protected ImageWidget m_wBadge;
	protected ImageWidget m_wDepartment;
	protected TextWidget m_wAuthor;
	protected TextWidget m_wTime;
	protected TextWidget m_wBody;

	protected int m_iReceivedTick;

	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wFrameTop = ImageWidget.Cast(w.FindAnyWidget("frameTop"));
		m_wFrameMid = ImageWidget.Cast(w.FindAnyWidget("frameMid"));
		m_wFrameBot = ImageWidget.Cast(w.FindAnyWidget("frameBot"));
		m_wBadge = ImageWidget.Cast(w.FindAnyWidget("badgeImage"));
		m_wDepartment = ImageWidget.Cast(w.FindAnyWidget("departmentImage"));
		m_wAuthor = TextWidget.Cast(w.FindAnyWidget("authorText"));
		m_wTime = TextWidget.Cast(w.FindAnyWidget("timeText"));
		m_wBody = TextWidget.Cast(w.FindAnyWidget("bodyText"));

		// Player-written text must not be treated as localization keys
		if (m_wAuthor) m_wAuthor.SetFlags(WidgetFlags.NO_LOCALIZATION);
		if (m_wBody) m_wBody.SetFlags(WidgetFlags.NO_LOCALIZATION);
	}

	void SetMessage(notnull RL_ChatMessageCity message)
	{
		ResourceName top;
		ResourceName middle;
		ResourceName bottom;
		RL_CityFeedVisuals.GetCardTextures(message.m_eBadge, top, middle, bottom);
		RL_CityFeedVisuals.ApplyTexture(m_wFrameTop, top);
		RL_CityFeedVisuals.ApplyTexture(m_wFrameMid, middle);
		RL_CityFeedVisuals.ApplyTexture(m_wFrameBot, bottom);

		RL_CityFeedVisuals.ApplyTexture(m_wBadge, RL_CityFeedVisuals.GetBadgeTexture(message.m_eBadge));
		RL_CityFeedVisuals.ApplyTexture(m_wDepartment, RL_CityFeedVisuals.GetDepartmentTexture(message.m_eDepartment));

		string author = message.m_sSenderName;
		if (author.IsEmpty()) author = "Unknown";
		if (m_wAuthor) m_wAuthor.SetText(author);
		if (m_wBody) m_wBody.SetText(message.m_sMessage);

		m_iReceivedTick = message.m_iReceivedTick;
		UpdateTime();

		if (m_wRoot) m_wRoot.SetVisible(true);
	}

	void UpdateTime()
	{
		if (!m_wTime) return;

		int seconds = (System.GetTickCount() - m_iReceivedTick) / 1000;
		if (seconds < 60)
			m_wTime.SetText("now");
		else if (seconds < 3600)
			m_wTime.SetText(string.Format("%1m ago", seconds / 60));
		else
			m_wTime.SetText(string.Format("%1h ago", seconds / 3600));
	}

	Widget GetRootWidget()
	{
		return m_wRoot;
	}
}
