sealed class RL_AlertLevelWidget : RL_AppBaseWidget
{
	protected SCR_InputButtonComponent m_setLevelButton;
	protected SCR_InputButtonComponent m_leftLevelButton;
	protected SCR_InputButtonComponent m_rightLevelButton;
	protected TextWidget m_wAlertLevelText;
	protected TextWidget m_wChangedByValue;
	protected TextWidget m_wLastUpdatedValue;
	
	protected int m_iSelectedLevel = 0;
	protected static const int ALERT_LEVEL_COUNT = 4;
	
	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		if (!m_wRoot || !m_character) 
			return;
		
		m_wAlertLevelText = TextWidget.Cast(m_wRoot.FindAnyWidget("AlertLevelText"));
		m_wChangedByValue = TextWidget.Cast(m_wRoot.FindAnyWidget("ChangedByValue"));
		m_wLastUpdatedValue = TextWidget.Cast(m_wRoot.FindAnyWidget("LastUpdatedValue"));
		
		m_setLevelButton = SCR_InputButtonComponent.GetInputButtonComponent("SetLevelButton", w);
		if (m_setLevelButton)
			m_setLevelButton.m_OnActivated.Insert(OnSetLevelPressed);
		
		m_leftLevelButton = SCR_InputButtonComponent.GetInputButtonComponent("LeftLevelButton", m_wRoot);
		if (m_leftLevelButton)
			m_leftLevelButton.m_OnActivated.Insert(OnLeftLevelClicked);
		
		m_rightLevelButton = SCR_InputButtonComponent.GetInputButtonComponent("RightLevelButton", m_wRoot);
		if (m_rightLevelButton)
			m_rightLevelButton.m_OnActivated.Insert(OnRightLevelClicked);
		
		RL_AlertLevelManagerComponent manager = RL_AlertLevelManagerComponent.GetInstance();
		if (manager)
		{
			m_iSelectedLevel = manager.GetAlertLevel();
			m_wChangedByValue.SetText(manager.GetChangedBy());
			m_wLastUpdatedValue.SetText(manager.GetTimeAgo());
		}
		
		UpdateDisplay();
	}
	
	void OnLeftLevelClicked()
	{
		m_iSelectedLevel--;
		if (m_iSelectedLevel < 0)
			m_iSelectedLevel = ALERT_LEVEL_COUNT - 1;
		UpdateDisplay();
	}
	
	void OnRightLevelClicked()
	{
		m_iSelectedLevel++;
		if (m_iSelectedLevel >= ALERT_LEVEL_COUNT)
			m_iSelectedLevel = 0;
		UpdateDisplay();
	}
	
	void UpdateDisplay()
	{
		if (!m_wAlertLevelText) return;
		
		string levelName = RL_AlertLevelManagerComponent.GetAlertLevelName(m_iSelectedLevel);
		int levelColor = RL_AlertLevelManagerComponent.GetAlertLevelColor(m_iSelectedLevel);
		
		m_wAlertLevelText.SetText(levelName);
		m_wAlertLevelText.SetColorInt(levelColor);
	}
	
	void OnSetLevelPressed(SCR_InputButtonComponent source)
	{
		if (!m_character) return;
		if (!m_character.IsPolice()) return;
		if (m_character.GetPoliceRank() < 6)
		{
			RL_Utils.Notify("You must be LT or above to change the alert level.", "ALERT LEVEL", 5, RL_NotificationType.ERROR);
			return;
		}
		if (m_character.IsAlertLevelOnCooldown()) return;
		
		m_character.RequestSetAlertLevel(m_iSelectedLevel);
		
		if (m_phoneMenu)
			m_phoneMenu.CloseMenu();
	}
	
	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);
		
		if (m_setLevelButton)
			m_setLevelButton.m_OnActivated.Remove(OnSetLevelPressed);
		
		if (m_leftLevelButton)
			m_leftLevelButton.m_OnActivated.Remove(OnLeftLevelClicked);
		
		if (m_rightLevelButton)
			m_rightLevelButton.m_OnActivated.Remove(OnRightLevelClicked);
	}
}
