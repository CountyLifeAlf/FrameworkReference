modded enum ChimeraMenuPreset
{
	RL_ForgeIdMenu
}

//! Forge dialog opened from a placed forging kit. Checks the input for quick feedback; the server
//! validates it again (RL_IdForgeryManager.Start) and runs the 30 s job.
class RL_ForgeIdMenu : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wErrorText;
	protected SCR_EditBoxComponent m_FirstNameEditBox;
	protected SCR_EditBoxComponent m_LastNameEditBox;
	protected SCR_EditBoxComponent m_CardNumberEditBox;
	protected SCR_InputButtonComponent m_ConfirmButton;
	protected SCR_InputButtonComponent m_CancelButton;
	protected ref map<int, SCR_CheckboxComponent> m_mLicenseBoxes = new map<int, SCR_CheckboxComponent>();

	protected RplId m_KitId;

	static void Open(IEntity kit)
	{
		if (RL_Utils.IsDedicatedServer() || !kit)
			return;

		RL_ForgeIdMenu menu = RL_ForgeIdMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_ForgeIdMenu));
		if (menu)
			menu.m_KitId = EPF_NetworkUtils.GetRplId(kit);
	}

	override void OnMenuOpen()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		m_wRoot = GetRootWidget();
		m_wErrorText = TextWidget.Cast(m_wRoot.FindAnyWidget("errorText"));
		m_FirstNameEditBox = FindEditBox("FirstNameEditBox");
		m_LastNameEditBox = FindEditBox("LastNameEditBox");
		m_CardNumberEditBox = FindEditBox("CardNumberEditBox");

		array<int> licenseTypes = {};
		RL_IdForgeryRules.GetLicenseTypes(licenseTypes);
		foreach (int type : licenseTypes)
		{
			SCR_CheckboxComponent box = SCR_CheckboxComponent.GetCheckboxComponent("License_" + type.ToString(), m_wRoot);
			if (box)
				m_mLicenseBoxes.Set(type, box);
		}

		m_ConfirmButton = RL_CoolButtonComponent.FindInputButton("ConfirmButtonRoot", m_wRoot);
		if (m_ConfirmButton)
			m_ConfirmButton.m_OnActivated.Insert(OnConfirm);

		m_CancelButton = RL_CoolButtonComponent.FindInputButton("CancelButtonRoot", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnCancel);

		if (m_FirstNameEditBox)
			m_FirstNameEditBox.ActivateWriteMode(true);

		SetError(string.Empty);
	}

	override void OnMenuClose()
	{
		if (m_ConfirmButton)
			m_ConfirmButton.m_OnActivated.Remove(OnConfirm);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnCancel);
	}

	protected SCR_EditBoxComponent FindEditBox(string name)
	{
		Widget w = m_wRoot.FindAnyWidget(name);
		if (!w)
			return null;
		return SCR_EditBoxComponent.Cast(w.FindHandler(SCR_EditBoxComponent));
	}

	protected void OnConfirm(SCR_InputButtonComponent btn)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !m_FirstNameEditBox || !m_LastNameEditBox || !m_CardNumberEditBox)
			return;

		if (character.IsForgingIdLocal())
		{
			SetError("You are already forging an ID.");
			return;
		}

		// The raw number goes to the server: a blank entry gets its random number there
		string firstName, lastName, cardNumber, unusedNumber, reason;
		cardNumber = m_CardNumberEditBox.GetValue().Trim();
		if (!RL_IdForgeryRules.ValidateName(m_FirstNameEditBox.GetValue(), m_LastNameEditBox.GetValue(), firstName, lastName, reason)
			|| !RL_IdForgeryRules.ValidateCardNumber(cardNumber, unusedNumber, reason))
		{
			SetError(reason);
			return;
		}

		IEntity kit = EPF_NetworkUtils.FindEntityByRplId(m_KitId);
		if (!kit || !RL_IdForgeryManager.CanUseKit(character, kit))
		{
			SetError("Stand at your forging kit.");
			return;
		}

		string licenses;
		foreach (int type, SCR_CheckboxComponent box : m_mLicenseBoxes)
		{
			if (!box || !box.IsChecked()) continue;
			if (!licenses.IsEmpty()) licenses += ",";
			licenses += type.ToString();
		}

		if (character.IsSpamming())
			return;

		character.RequestForgeId(kit, firstName, lastName, cardNumber, licenses);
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
