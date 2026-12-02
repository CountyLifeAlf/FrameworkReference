sealed class RL_EmergencyWidget : RL_AppBaseWidget
{
    protected Widget m_contentLayout;
	protected SCR_EditBoxComponent m_editBox;
	protected SCR_InputButtonComponent m_notifyPoliceButton;
	protected SCR_InputButtonComponent m_notifyEMSButton;
	protected TextWidget m_majorCrimeCooldownText;
	
    private const string m_emergencyLayout = "{FE5C26F72EBB7FE3}UI/Layouts/Phone/Apps/Emergency/Emergency.layout";
	private const string m_sEditBox = "EditBox";
	private const string m_sNotifyPolice = "NotifyPolice";
	private const string m_sNotifyEMS = "NotifyEMS";

    override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
        if(!m_wRoot || !m_character) 
			return;
        
        m_contentLayout = m_wRoot.FindAnyWidget("contentLayout");
        if(!m_contentLayout)
            return;
		
		Widget editBoxWidget = m_wRoot.FindAnyWidget(m_sEditBox);
		if(editBoxWidget)
		{
			m_editBox = SCR_EditBoxComponent.Cast(editBoxWidget.FindHandler(SCR_EditBoxComponent));
			if(m_editBox)
			{
				m_editBox.SetPlaceholderText("Enter your emergency message...");
				m_editBox.ActivateWriteMode(true);
			}
		}
		
		m_notifyPoliceButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sNotifyPolice, w);
        if (m_notifyPoliceButton)
        	m_notifyPoliceButton.m_OnActivated.Insert(OnNotifyPolice);

		m_notifyEMSButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sNotifyEMS, w);
        if (m_notifyEMSButton)
        	m_notifyEMSButton.m_OnActivated.Insert(OnNotifyEMS);

		TextWidget policeCountText = TextWidget.Cast(m_wRoot.FindAnyWidget("policeCountText"));
		TextWidget medicCountText = TextWidget.Cast(m_wRoot.FindAnyWidget("medicCountText"));
		int policeTrainingCount = RL_Utils.GetPoliceTrainingCount();
		int policeTotalCount = RL_Utils.GetPoliceOnlineCount() + policeTrainingCount;
		policeCountText.SetText(string.Format("Police Count: %1 (Training: %2)", policeTotalCount, policeTrainingCount));
		medicCountText.SetText(string.Format("EMS Count: %1", RL_Utils.GetEMSOnlineCount()));

		m_majorCrimeCooldownText = TextWidget.Cast(m_wRoot.FindAnyWidget("majorCrimeCooldownText"));
		if (m_majorCrimeCooldownText)
		{
			bool isCiv = !m_character.IsPolice() && !m_character.IsMedic();
			m_majorCrimeCooldownText.SetVisible(isCiv);
			
			if (isCiv)
			{
				BaseGameMode gm = GetGame().GetGameMode();
				RL_MajorCrimeManagerComponent mc;
				if (gm)
					mc = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gm);
				
				if (mc)
				{
					int remaining = mc.GetMajorCrimeCooldownRemaining();
					if (remaining > 0)
						m_majorCrimeCooldownText.SetText(string.Format("Major Crime Cooldown: %1", RL_Utils.FormatTimeDisplay(remaining)));
					else
						m_majorCrimeCooldownText.SetText("Major Crime: Available");
				}
			}
		}

	}
	
	void OnNotifyPolice(SCR_InputButtonComponent source)
	{
		if(!m_editBox || !m_character)
			return;

		if (m_character.IsSpamming())
			return;

		string message = m_editBox.GetValue();
		
		if(message.IsEmpty() || message.Trim().IsEmpty())
		{
			m_character.Notify("Please enter a message before sending.", "Emergency", 5, RL_NotificationType.ERROR);
			return;
		}
		
		string markerText = string.Format("EMERGENCY CALL\nFrom: %1\n%2", m_character.GetCharacterName(), message);
		m_character.SendEmergencyToPolice("911 Emergency Call", message, markerText);
		
		m_editBox.SetValue("");
		m_character.Notify("Emergency alert sent to police.", "Emergency", 5, RL_NotificationType.SUCCESS);
	}
	
	void OnNotifyEMS(SCR_InputButtonComponent source)
	{
		if(!m_editBox || !m_character)
		{
			return;
		}

		if (m_character.IsSpamming())
			return;

		string message = m_editBox.GetValue();
		
		if(message.IsEmpty() || message.Trim().IsEmpty())
		{
			m_character.Notify("Please enter a message before sending.", "Emergency", 5, RL_NotificationType.ERROR);
			return;
		}
		
		string markerText = string.Format("EMERGENCY CALL\nFrom: %1\n%2", m_character.GetCharacterName(), message);
		m_character.SendEmergencyToEMS("Medical Emergency Call", message, markerText);
		
		m_editBox.SetValue("");
		m_character.Notify("Medical emergency alert sent to EMS.", "Emergency", 5, RL_NotificationType.SUCCESS);
	}
	
	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);
		
		if(m_notifyPoliceButton)
			m_notifyPoliceButton.m_OnActivated.Remove(OnNotifyPolice);
			
		if(m_notifyEMSButton)
			m_notifyEMSButton.m_OnActivated.Remove(OnNotifyEMS);
	}
}