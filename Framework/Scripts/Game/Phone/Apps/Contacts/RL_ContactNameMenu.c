// Name prompt used to ask someone for their number (in person or by text) and to rename a contact.
// The typed name stays on this client; only the character ID is sent with a request.
class RL_ContactNameMenu : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wHeaderTitle;
	protected TextWidget m_wNumberText;
	protected TextWidget m_wHintText;
	protected TextWidget m_wErrorText;
	protected SCR_EditBoxComponent m_NameEditBox;
	protected SCR_InputButtonComponent m_ConfirmButton;
	protected SCR_InputButtonComponent m_CancelButton;

	protected string m_sTargetId;
	protected RL_EContactSource m_eSource;
	protected bool m_bRename;

	//! Opens the prompt. source PHYSICAL/TEXT sends a request; rename edits an existing contact locally.
	static void Open(string targetCharacterId, RL_EContactSource source, bool rename = false)
	{
		if (RL_Utils.IsDedicatedServer() || !RL_ContactNameUtils.IsValidCharacterId(targetCharacterId))
			return;

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_ContactNameMenu);
		RL_ContactNameMenu menu = RL_ContactNameMenu.Cast(menuBase);
		if (menu)
			menu.Setup(targetCharacterId, source, rename);
	}

	override void OnMenuOpen()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		m_wRoot = GetRootWidget();
		m_wHeaderTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("headerTitle"));
		m_wNumberText = TextWidget.Cast(m_wRoot.FindAnyWidget("numberText"));
		m_wHintText = TextWidget.Cast(m_wRoot.FindAnyWidget("hintText"));
		m_wErrorText = TextWidget.Cast(m_wRoot.FindAnyWidget("errorText"));

		Widget editBox = m_wRoot.FindAnyWidget("NameEditBox");
		if (editBox)
			m_NameEditBox = SCR_EditBoxComponent.Cast(editBox.FindHandler(SCR_EditBoxComponent));

		m_ConfirmButton = RL_CoolButtonComponent.FindInputButton("ConfirmButtonRoot", m_wRoot);
		if (m_ConfirmButton)
			m_ConfirmButton.m_OnActivated.Insert(OnConfirm);

		m_CancelButton = RL_CoolButtonComponent.FindInputButton("CancelButtonRoot", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnCancel);
	}

	override void OnMenuClose()
	{
		if (m_ConfirmButton)
			m_ConfirmButton.m_OnActivated.Remove(OnConfirm);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnCancel);
	}

	protected void Setup(string targetCharacterId, RL_EContactSource source, bool rename)
	{
		m_sTargetId = targetCharacterId;
		m_eSource = source;
		m_bRename = rename;

		RL_LocalContact existing = RL_LocalContacts.Get().GetContact(targetCharacterId);

		if (m_wNumberText)
			m_wNumberText.SetText(string.Format("Number: %1", targetCharacterId));

		if (m_bRename)
		{
			if (m_wHeaderTitle)
				m_wHeaderTitle.SetText("EDIT CONTACT");
			if (m_wHintText)
				m_wHintText.SetText("Only you can see this name.");
			if (m_ConfirmButton)
				m_ConfirmButton.SetLabel("Save");
		}
		else if (m_wHintText && m_eSource == RL_EContactSource.TEXT)
		{
			m_wHintText.SetText("They will get a request by text.");
		}

		if (m_NameEditBox)
		{
			if (existing)
				m_NameEditBox.SetValue(existing.m_sName);
			m_NameEditBox.ActivateWriteMode(true);
		}

		SetError(string.Empty);
	}

	protected void OnConfirm(SCR_InputButtonComponent btn)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !m_NameEditBox || m_sTargetId.IsEmpty())
			return;

		string name, reason;
		if (!RL_ContactNameUtils.Validate(m_NameEditBox.GetValue(), name, reason))
		{
			SetError(reason);
			return;
		}

		if (character.IsSpamming())
			return;

		if (m_bRename)
		{
			if (!RL_LocalContacts.Get().SetContact(m_sTargetId, name, RL_EContactSource.MANUAL, reason))
			{
				SetError(reason);
				return;
			}
			RL_Utils.Notify(string.Format("Saved %1", name), "CONTACTS", 3, RL_NotificationType.SUCCESS);
		}
		else
		{
			character.RequestContact(m_sTargetId, name, m_eSource);
		}

		Close();
	}

	protected void OnCancel(SCR_InputButtonComponent btn)
	{
		Close();
	}

	protected void SetError(string message)
	{
		if (!m_wErrorText)
			return;
		m_wErrorText.SetText(message);
		m_wErrorText.SetVisible(!message.IsEmpty());
	}
}
