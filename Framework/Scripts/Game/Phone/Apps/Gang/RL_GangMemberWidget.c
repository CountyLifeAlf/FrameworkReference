class RL_GangMemberWidget : ScriptedWidgetComponent
{
	private const string NAME_TEXT = "Text";
	private const string RANK_TEXT = "RankText";
	
	protected TextWidget m_nameText;
	protected TextWidget m_rankText;
	protected RL_GangWidget m_GangWidget;
	
	override protected void HandlerAttached(Widget w)
	{
		m_nameText = TextWidget.Cast(w.FindAnyWidget(NAME_TEXT));
		m_rankText = TextWidget.Cast(w.FindAnyWidget(RANK_TEXT));
		
		Widget parentWidget = w;
		while (!m_GangWidget && parentWidget)
		{
			parentWidget = parentWidget.GetParent();
			if (parentWidget)
				m_GangWidget = RL_GangWidget.Cast(parentWidget.FindHandler(RL_GangWidget));
		}
	}
	
	void SetData(RL_GangMember member)
	{
		if (!member)
		{
			ClearDisplay();
			return;
		}
		
		if (m_nameText)
			m_nameText.SetText(RL_LocalContacts.GetDisplayName(member.GetCharacterId().ToString()));
		
		if (m_rankText)
		{
			EGangRank gangRank = member.GetGangRank();
			string rankName = GetGangRankName(gangRank);
			m_rankText.SetText(rankName);
		}
	}
	
	void ClearDisplay()
	{
		if (m_nameText)
			m_nameText.SetText("");
		
		if (m_rankText)
			m_rankText.SetText("");
	}
}
