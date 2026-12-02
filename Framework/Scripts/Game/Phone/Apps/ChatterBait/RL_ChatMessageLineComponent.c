//! HUD sidechat rows: compact status checkmark and department emblem for Chatter-Bait posts.
//! The image slots only exist in RL_ChatMessageLine.layout; other line layouts are untouched.
modded class SCR_ChatMessageLineComponent
{
	protected ImageWidget m_wCityFeedBadge;
	protected ImageWidget m_wCityFeedDepartment;

	override void HandlerAttached(Widget w)
	{
		// Find the slots first: super calls SetEmptyMessage, which resets them
		m_wCityFeedBadge = ImageWidget.Cast(w.FindAnyWidget("RL_StatusBadge"));
		m_wCityFeedDepartment = ImageWidget.Cast(w.FindAnyWidget("RL_DepartmentBadge"));
		super.HandlerAttached(w);
	}

	override void SetMessage(notnull SCR_ChatMessage msg, notnull SCR_ChatMessageStyle style)
	{
		super.SetMessage(msg, style);

		// Rows are reused, so every message sets or clears both slots
		RL_ChatMessageCity cityMessage = RL_ChatMessageCity.Cast(msg);
		if (!cityMessage)
		{
			HideCityFeedBadges();
			return;
		}

		RL_CityFeedVisuals.ApplyTexture(m_wCityFeedBadge, RL_CityFeedVisuals.GetBadgeTexture(cityMessage.m_eBadge));
		RL_CityFeedVisuals.ApplyTexture(m_wCityFeedDepartment, RL_CityFeedVisuals.GetDepartmentTexture(cityMessage.m_eDepartment));
	}

	override void SetEmptyMessage()
	{
		super.SetEmptyMessage();
		HideCityFeedBadges();
	}

	protected void HideCityFeedBadges()
	{
		if (m_wCityFeedBadge) m_wCityFeedBadge.SetVisible(false);
		if (m_wCityFeedDepartment) m_wCityFeedDepartment.SetVisible(false);
	}
}
