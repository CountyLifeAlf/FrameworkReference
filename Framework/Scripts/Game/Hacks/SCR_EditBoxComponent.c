modded class SCR_EditBoxComponent
{
	// PC: vanilla disables every key-hint button of the top menu while an edit box is in write mode
	// (SCR_MenuHelper.SetActiveWidgetInteractionState), which locked players into one edit box (the phone Text and
	// Chatter-Bait apps open straight into write mode). Skip only that lock. The rest is the vanilla 1.9 body: the
	// write-mode state and events (IsInWriteMode, m_OnWriteModeEnter/Leave, m_OnTextChange) that menus use to ignore
	// B and hotkeys while the player types. This used to return early on Windows, which also dropped those.
	override void UpdateInteractionState(bool forceDisabled)
	{
		if (System.GetPlatform() != EPlatform.WINDOWS)
		{
			super.UpdateInteractionState(forceDisabled);
			return;
		}

		if (forceDisabled)
		{
			m_bIsInWriteMode = false;
		}
		else
		{
			if (m_wMultilineEditBoxWidget)
				m_bIsInWriteMode = m_wMultilineEditBoxWidget.IsInWriteMode();
			else if (m_wEditBoxWidget)
				m_bIsInWriteMode = m_wEditBoxWidget.IsInWriteMode();
		}

		if (m_bIsInWriteMode != m_bIsInWriteModePrevious || forceDisabled)
		{
			UpdateBackgroundColor();

			if (m_bIsInWriteMode)
			{
				GetGame().GetInputManager().AddActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.PRESSED, OnCancel);
				m_OnWriteModeEnter.Invoke();
			}
			else
			{
				GetGame().GetInputManager().RemoveActionListener(UIConstants.MENU_ACTION_BACK, EActionTrigger.PRESSED, OnCancel);
				m_OnWriteModeLeave.Invoke(GetEditBoxText());
			}
		}

		m_bIsInWriteModePrevious = m_bIsInWriteMode;

		if (GetEditBoxText() != m_sTextPrevious || forceDisabled)
		{
			m_sTextPrevious = GetEditBoxText();
			m_OnTextChange.Invoke(m_sTextPrevious);
		}
	}
}
