modded class SCR_SliderComponent
{
	// Reforger 1.9.0.37: SCR_EventHandlerComponent.OnChange invokes its ScriptInvoker with the widget only, but vanilla
	// subscribes OnValueChanged(Widget w, bool playSound = true). The invoker refuses that subscriber
	// ("ScriptInvoker::Invoke: Incompatible parameter '1', expected 'bool', got 'void'"), so dragging a slider never
	// reached m_OnChanged (modshop colour sliders, phone radio volume, editor attributes). Relay through a one-argument
	// method instead; OnValueChanged keeps its defaults and overrides. Drop this once BI fixes the subscription.

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		if (!m_Handler)
			return;

		m_Handler.GetOnChange().Remove(OnValueChanged);
		m_Handler.GetOnChange().Insert(RL_OnSliderChange);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		if (m_Handler)
			m_Handler.GetOnChange().Remove(RL_OnSliderChange);

		super.HandlerDeattached(w);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_OnSliderChange(Widget w)
	{
		OnValueChanged(w);
	}
}
