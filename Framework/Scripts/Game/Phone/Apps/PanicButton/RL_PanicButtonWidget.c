sealed class RL_PanicButtonWidget : RL_AppBaseWidget
{
	protected SCR_InputButtonComponent m_panicButton;
	private const string m_sPanicButton = "PanicButton";

	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		if (!m_wRoot || !m_character) 
			return;
		
		m_panicButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sPanicButton, w);
		if (m_panicButton)
			m_panicButton.m_OnActivated.Insert(OnPanicButtonPressed);
	}
	
	void OnPanicButtonPressed(SCR_InputButtonComponent source)
	{
		if (!m_character) return;
		if (m_character.IsIncapacitated())
		{
			RL_Utils.Notify("You can't use the panic button while incapacitated.", "Panic Button", 5, RL_NotificationType.ERROR);
			return;
		}
		if (m_character.IsPanicButtonOnCooldown()) return;
		if (!m_character.IsPolice()) return;
		if (!m_character.HasPanicButton())
		{
			RL_Utils.Notify("You don't have a panic button.", "Panic Button", 5, RL_NotificationType.ERROR);
			return;
		}
		
		m_character.SendPanicAlert();
		m_character.SetPanicButtonUsed();
		
		if (m_phoneMenu)
			m_phoneMenu.CloseMenu();
	}
	
	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);
		
		if (m_panicButton)
			m_panicButton.m_OnActivated.Remove(OnPanicButtonPressed);
	}
}
