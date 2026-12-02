sealed class RL_TowterWidget : RL_AppBaseWidget {
	protected SCR_EditBoxComponent m_editBox;
	protected SCR_InputButtonComponent m_notifyDPWButton;

	private const string m_sEditBox = "EditBox";
	private const string m_sNotifyDPW = "NotifyDPW";

	override protected void HandlerAttached(Widget w) {
		super.HandlerAttached(w);
		if (!m_wRoot || !m_character) return;

		Widget editBoxWidget = m_wRoot.FindAnyWidget(m_sEditBox);
		if (editBoxWidget) {
			HideEditBoxChrome(editBoxWidget);
			m_editBox = SCR_EditBoxComponent.Cast(editBoxWidget.FindHandler(SCR_EditBoxComponent));
			if (m_editBox) {
				m_editBox.SetPlaceholderText("Enter your message...");
				m_editBox.ActivateWriteMode(true);
			}
		}

		m_notifyDPWButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sNotifyDPW, w);
		if (m_notifyDPWButton) m_notifyDPWButton.m_OnActivated.Insert(OnNotifyDPW);

		TextWidget dpwCountText = TextWidget.Cast(m_wRoot.FindAnyWidget("dpwCountText"));
		if (dpwCountText) dpwCountText.SetText(string.Format("DPW on duty: %1", RL_Utils.GetDPWOnlineCount()));
	}

	//! The edit box prefab draws its own background, border and pencil; hide them so the DPW art's text box shows through
	//! and only the text is drawn. Opacity (not colour) so hover/focus tints can't bring them back.
	protected void HideEditBoxChrome(Widget w) {
		Widget child = w.GetChildren();
		while (child) {
			if (ImageWidget.Cast(child)) child.SetOpacity(0);
			HideEditBoxChrome(child);
			child = child.GetSibling();
		}
	}

	void OnNotifyDPW(SCR_InputButtonComponent source) {
		if (!m_editBox || !m_character) return;
		if (m_character.IsSpamming()) return;

		if (RL_Utils.GetDPWOnlineCount() < 1) {
			m_character.Notify("No DPW available!", "Tow Order", 5, RL_NotificationType.ERROR);
			return;
		}

		string message = m_editBox.GetValue();

		if (message.IsEmpty() || message.Trim().IsEmpty()) {
			m_character.Notify("Please enter a message before sending.", "Tow Order", 5, RL_NotificationType.ERROR);
			return;
		}

		string markerText = string.Format("Tow Order\nFrom: %1\n%2", m_character.GetCharacterName(), message);
		m_character.SendTowOrder("Tow Order", message, markerText);

		m_editBox.SetValue("");
		m_character.Notify("Tow Order sent to DPW.", "Tow Order", 5, RL_NotificationType.SUCCESS);
	}

	override void HandlerDeattached(Widget w) {
		super.HandlerDeattached(w);

		if (m_notifyDPWButton) m_notifyDPWButton.m_OnActivated.Remove(OnNotifyDPW);
	}
}
