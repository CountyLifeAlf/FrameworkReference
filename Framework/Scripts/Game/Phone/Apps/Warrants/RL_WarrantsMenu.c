// LVSO warrants screen (opened from the phone). List page: every active warrant; selecting one shows its charge,
// reason and additional information. New warrant page: suspect, charge (shared RL_ChargeSelector), a required
// reason and optional additional information. The server re-checks everything (RL_WarrantsCharacter).
class RL_WarrantsMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 50;
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const float SUBMIT_COOLDOWN = 3.0;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
	protected Widget m_wListPage;
	protected Widget m_wIssuePage;
	protected TextWidget m_wCount;
	protected TextWidget m_wEmpty;
	protected TextWidget m_wDetailTitle;
	protected TextWidget m_wDetailSubtitle;
	protected RichTextWidget m_wDetailBody;
	protected TextWidget m_wFooterText;
	protected ScrollLayoutWidget m_wListScroll;
	protected ScrollLayoutWidget m_wDetailScroll;

	protected ref array<Widget> m_aRowRoots = {};
	protected ref array<SCR_ModularButtonComponent> m_aRowButtons = {};
	protected ref array<TextWidget> m_aRowTexts = {};
	protected ref array<ref RL_WarrantData> m_aWarrants = {};
	protected int m_iRowCount;
	protected int m_iFocusedRow = -1;

	protected SCR_ComboBoxComponent m_SuspectSelector;
	protected SCR_EditBoxComponent m_ReasonInput;
	protected SCR_EditBoxComponent m_NotesInput;
	protected ref RL_ChargeSelector m_ChargeSelector;
	protected ref array<int> m_aSuspectPlayerIds = {};

	protected SCR_InputButtonComponent m_NewButton;
	protected SCR_InputButtonComponent m_DeleteButton;
	protected SCR_InputButtonComponent m_IssueButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	protected bool m_bIssuePage;
	protected bool m_bWaiting;
	protected float m_fInputGrace;
	protected float m_fSubmitCooldown;
	protected Widget m_wLastFocused;
	protected int m_iLastHintKey = -1;

	static RL_WarrantsMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		// Same rule as the warrant RPCs; civilians and DPW never get the screen.
		if (!RL_ChargeRules.CanCharge(RL_Utils.GetLocalCharacter()))
			return null;
		return RL_WarrantsMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_WarrantsMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wListPage = m_wRoot.FindAnyWidget("listPage");
		m_wIssuePage = m_wRoot.FindAnyWidget("issuePage");
		m_wCount = TextWidget.Cast(m_wRoot.FindAnyWidget("warrantCount"));
		m_wEmpty = TextWidget.Cast(m_wRoot.FindAnyWidget("warrantEmpty"));
		m_wDetailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailTitle"));
		m_wDetailSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailSubtitle"));
		m_wDetailBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("detailBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wListScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("warrantScroll"));
		m_wDetailScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("detailScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("WarrantRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("WarrantRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("warrantRowText" + i)));
		}
		m_CloseButton = HookButton("WarrantsCloseButton");

		m_SuspectSelector = SCR_ComboBoxComponent.GetComboBoxComponent("suspectSelector", m_wRoot);
		m_ReasonInput = SCR_EditBoxComponent.GetEditBoxComponent("ReasonEditBox", m_wRoot);
		m_NotesInput = SCR_EditBoxComponent.GetEditBoxComponent("NotesEditBox", m_wRoot);
		if (m_ReasonInput)
			m_ReasonInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		if (m_NotesInput)
			m_NotesInput.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		if (m_SuspectSelector)
			m_SuspectSelector.m_OnClosed.Insert(OnFieldComboClosed);

		m_ChargeSelector = new RL_ChargeSelector();
		m_ChargeSelector.Init(m_wRoot);
		m_ChargeSelector.SetChargingContext(false);
		if (m_ChargeSelector.GetSearchInput())
			m_ChargeSelector.GetSearchInput().m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);

		m_NewButton = SCR_InputButtonComponent.GetInputButtonComponent("NewWarrantButton", m_wRoot);
		if (m_NewButton)
			m_NewButton.m_OnActivated.Insert(OnNew);
		m_DeleteButton = SCR_InputButtonComponent.GetInputButtonComponent("DeleteWarrantButton", m_wRoot);
		if (m_DeleteButton)
			m_DeleteButton.m_OnActivated.Insert(OnDelete);
		m_IssueButton = RL_CoolButtonComponent.FindInputButton("IssueWarrantRoot", m_wRoot);
		if (m_IssueButton)
			m_IssueButton.m_OnActivated.Insert(OnIssue);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("WarrantsBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		ShowListPage();
		Reload();

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.GetPlayerList(this, "FillSuspectList");
	}

	override void OnMenuClose()
	{
		array<SCR_ModularButtonComponent> buttons = {};
		buttons.InsertAll(m_aRowButtons);
		buttons.Insert(m_CloseButton);
		foreach (SCR_ModularButtonComponent button : buttons)
		{
			if (button)
				button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_ReasonInput)
			m_ReasonInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		if (m_NotesInput)
			m_NotesInput.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		if (m_SuspectSelector)
			m_SuspectSelector.m_OnClosed.Remove(OnFieldComboClosed);
		if (m_ChargeSelector)
		{
			if (m_ChargeSelector.GetSearchInput())
				m_ChargeSelector.GetSearchInput().m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
			m_ChargeSelector.Detach();
		}
		if (m_NewButton)
			m_NewButton.m_OnActivated.Remove(OnNew);
		if (m_DeleteButton)
			m_DeleteButton.m_OnActivated.Remove(OnDelete);
		if (m_IssueButton)
			m_IssueButton.m_OnActivated.Remove(OnIssue);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
	}

	// The Code of Laws picker closed without a pick: back on Browse, not the top of the form.
	override void OnMenuFocusGained()
	{
		super.OnMenuFocusGained();
		if (!m_bIssuePage || !IsUsingGamepad() || !m_ChargeSelector || !m_ChargeSelector.GetBrowseButton())
			return;
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (!focused || !SCR_WidgetTools.InHierarchy(focused, m_wRoot))
			GetGame().GetWorkspace().SetFocusedWidget(m_ChargeSelector.GetBrowseButton().GetRootWidget());
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;
		if (m_fSubmitCooldown > 0)
			m_fSubmitCooldown -= tDelta;

		UpdateFocus();
		UpdateScroll(tDelta);
		UpdateFooter();
	}

	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button)
			return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp)
			comp.m_OnClicked.Insert(OnButtonClicked);
		return comp;
	}

	//------------------------------------------------------------------------------------------------
	// Data from RL_WarrantsCharacter / RL_PhoneCharacter
	//------------------------------------------------------------------------------------------------
	protected void Reload()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;
		m_bWaiting = true;
		if (m_wEmpty)
		{
			m_wEmpty.SetText("Loading warrants...");
			m_wEmpty.SetVisible(m_iRowCount == 0);
		}
		character.RequestWarrants(this);
	}

	void FillWarrants(bool success, array<ref RL_WarrantData> warrants)
	{
		m_bWaiting = false;
		m_aWarrants.Clear();
		if (success && warrants)
		{
			foreach (RL_WarrantData warrant : warrants)
			{
				if (warrant)
					m_aWarrants.Insert(warrant);
			}
		}

		m_iRowCount = Math.Min(m_aWarrants.Count(), ROW_POOL);
		for (int i = 0; i < ROW_POOL; i++)
		{
			bool used = i < m_iRowCount;
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(used);
			if (used && m_aRowTexts[i])
				m_aRowTexts[i].SetText(RowText(m_aWarrants[i]));
		}

		if (m_wCount)
		{
			if (m_aWarrants.Count() > ROW_POOL)
				m_wCount.SetText(string.Format("Newest %1 of %2", ROW_POOL, m_aWarrants.Count()));
			else
				m_wCount.SetText(string.Format("%1 active", m_aWarrants.Count()));
		}
		if (m_wEmpty)
		{
			if (!success)
				m_wEmpty.SetText("Could not load warrants.");
			else
				m_wEmpty.SetText("No active warrants.");
			m_wEmpty.SetVisible(m_iRowCount == 0);
		}

		m_wLastFocused = null;
		m_iFocusedRow = -1;
		if (m_iRowCount > 0)
		{
			ShowDetail(0);
			if (!m_bIssuePage)
				FocusRow(0);
		}
		else
		{
			SetDetail("No warrant selected", "", MUTED + "Active warrants appear on the left." + END);
		}
	}

	// Called by RL_PhoneCharacter.GetPlayerList.
	void FillSuspectList(array<int> playerList, array<string> nameList)
	{
		m_aSuspectPlayerIds.Clear();
		if (!m_SuspectSelector)
			return;

		m_SuspectSelector.ClearAll();
		m_SuspectSelector.AddItem("Select...");
		m_aSuspectPlayerIds.Insert(0);
		if (!playerList || !nameList)
			return;

		int ownId = RL_Utils.GetPlayerId();
		for (int i = 0; i < playerList.Count() && i < nameList.Count(); i++)
		{
			if (playerList[i] == ownId)
				continue;
			m_SuspectSelector.AddItem(nameList[i]);
			m_aSuspectPlayerIds.Insert(playerList[i]);
		}
		m_SuspectSelector.SetCurrentItem(0);
	}

	void OnWarrantResult(bool success)
	{
		if (success && m_bIssuePage)
			ShowListPage();
		Reload();
	}

	//------------------------------------------------------------------------------------------------
	// List page
	//------------------------------------------------------------------------------------------------
	protected static string RowText(RL_WarrantData warrant)
	{
		string line = warrant.GetCharacterName() + "  -  " + RL_CrimeLaws.FormatWarrantCrime(warrant.GetCrimeId());
		string issued = "Issued by " + warrant.GetIssuerName();
		if (!warrant.GetIssuedAt().IsEmpty())
			issued += "  -  " + warrant.GetIssuedAt();
		return line + "\n" + issued;
	}

	protected void ShowDetail(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;
		m_iFocusedRow = row;
		RL_WarrantData warrant = m_aWarrants[row];

		string subtitle = RL_CrimeLaws.FormatWarrantCrime(warrant.GetCrimeId());
		RL_CrimeData crime = RL_CrimeLaws.GetById(warrant.GetCrimeId());
		if (crime && crime.IsStatute())
			subtitle = crime.GetCode() + "  " + RL_CrimeLaws.FormatSentenceLine(crime);

		string reason = warrant.GetReason();
		if (reason.IsEmpty())
			reason = MUTED + "No reason recorded (issued before reasons were required, or automatically)." + END;
		else
			reason = Esc(reason);

		string notes = warrant.GetNotes();
		if (notes.IsEmpty())
			notes = MUTED + "None" + END;
		else
			notes = Esc(notes);

		string issued = Esc(warrant.GetIssuerName());
		if (!warrant.GetIssuedAt().IsEmpty())
			issued += "  -  " + warrant.GetIssuedAt();

		string body = GOLD + "REASON" + END + "\n" + reason;
		body += "\n\n" + GOLD + "ADDITIONAL INFORMATION" + END + "\n" + notes;
		body += "\n\n" + GOLD + "ISSUED BY" + END + "\n" + issued;
		body += "\n\n" + MUTED + "Warrant #" + warrant.GetWarrantId() + END;

		SetDetail(warrant.GetCharacterName(), subtitle, body);
	}

	protected void SetDetail(string title, string subtitle, string body)
	{
		if (m_wDetailTitle)
			m_wDetailTitle.SetText(title);
		if (m_wDetailSubtitle)
			m_wDetailSubtitle.SetText(subtitle);
		if (m_wDetailBody)
			m_wDetailBody.SetText(body);
		if (m_wDetailScroll)
			m_wDetailScroll.SetSliderPos(0, 0);
	}

	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	protected void FocusRow(int row)
	{
		if (row >= 0 && row < m_iRowCount && m_aRowButtons[row])
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[row].GetRootWidget());
	}

	protected void ShowListPage()
	{
		m_bIssuePage = false;
		if (m_wListPage)
			m_wListPage.SetVisible(true);
		if (m_wIssuePage)
			m_wIssuePage.SetVisible(false);
		m_wLastFocused = null;
		FocusRow(Math.Max(m_iFocusedRow, 0));
		m_iLastHintKey = -1;
	}

	//------------------------------------------------------------------------------------------------
	// Issue page
	//------------------------------------------------------------------------------------------------
	protected void ShowIssuePage()
	{
		m_bIssuePage = true;
		if (m_wListPage)
			m_wListPage.SetVisible(false);
		if (m_wIssuePage)
			m_wIssuePage.SetVisible(true);

		if (m_SuspectSelector && m_SuspectSelector.GetNumItems() > 0)
			m_SuspectSelector.SetCurrentItem(0);
		if (m_ReasonInput)
			m_ReasonInput.SetValue("");
		if (m_NotesInput)
			m_NotesInput.SetValue("");

		m_wLastFocused = null;
		if (m_SuspectSelector)
			GetGame().GetWorkspace().SetFocusedWidget(m_SuspectSelector.GetRootWidget());
		m_iLastHintKey = -1;
	}

	// Returns "" when the form is complete, otherwise what is missing.
	protected string GetFormProblem(out int suspectPlayerId, out RL_CrimeData crime, out string reason, out string notes)
	{
		int suspectIndex = 0;
		if (m_SuspectSelector)
			suspectIndex = m_SuspectSelector.GetCurrentIndex();
		if (suspectIndex < 1 || suspectIndex >= m_aSuspectPlayerIds.Count())
			return "Select the suspect.";
		suspectPlayerId = m_aSuspectPlayerIds[suspectIndex];

		crime = m_ChargeSelector.GetSelected();
		if (!crime)
			return "Select a charge from the Code of Laws.";

		if (m_ReasonInput)
			reason = m_ReasonInput.GetValue().Trim();
		if (reason.IsEmpty())
			return "Enter a reason for the warrant.";
		if (reason.Length() > SCR_ChimeraCharacter.WARRANT_REASON_MAX)
			return string.Format("The reason is too long (max %1 characters).", SCR_ChimeraCharacter.WARRANT_REASON_MAX);

		if (m_NotesInput)
			notes = m_NotesInput.GetValue().Trim();
		if (notes.Length() > SCR_ChimeraCharacter.WARRANT_NOTES_MAX)
			return string.Format("Additional information is too long (max %1 characters).", SCR_ChimeraCharacter.WARRANT_NOTES_MAX);

		return "";
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button)
			return;
		if (button == m_CloseButton)
		{
			Close();
			return;
		}

		int row = m_aRowButtons.Find(button);
		if (row >= 0 && row < m_iRowCount)
			ShowDetail(row);
	}

	protected void OnNew(SCR_InputButtonComponent btn)
	{
		if (m_bIssuePage || IsFieldBusy())
			return;
		ShowIssuePage();
	}

	// Hold Y on the list page. The issue button shares the action, so each handler checks its page.
	protected void OnDelete(SCR_InputButtonComponent btn)
	{
		if (m_bIssuePage || IsFieldBusy() || m_fSubmitCooldown > 0)
			return;
		if (m_iFocusedRow < 0 || m_iFocusedRow >= m_iRowCount)
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;

		m_fSubmitCooldown = SUBMIT_COOLDOWN;
		character.DeleteWarrant(this, m_aWarrants[m_iFocusedRow].GetWarrantId());
	}

	protected void OnIssue(SCR_InputButtonComponent btn)
	{
		if (!m_bIssuePage || IsFieldBusy() || m_fSubmitCooldown > 0)
			return;

		int suspectPlayerId;
		RL_CrimeData crime;
		string reason, notes;
		string problem = GetFormProblem(suspectPlayerId, crime, reason, notes);
		if (!problem.IsEmpty())
		{
			RL_Utils.Notify(problem, "WARRANTS", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;

		m_fSubmitCooldown = SUBMIT_COOLDOWN;
		character.IssueWarrant(this, suspectPlayerId, crime.GetCrimeId(), reason, notes);
	}

	// B: issue page -> list, list -> close. Leaves a text field or dropdown first.
	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (IsFieldBusy())
			return;
		if (m_bIssuePage)
		{
			ShowListPage();
			return;
		}
		Close();
	}

	protected void OnFieldWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	protected void OnFieldComboClosed(SCR_ComboBoxComponent comboBox)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	protected bool IsFieldBusy()
	{
		if (m_fInputGrace > 0)
			return true;
		if (m_ReasonInput && m_ReasonInput.IsInWriteMode())
			return true;
		if (m_NotesInput && m_NotesInput.IsInWriteMode())
			return true;
		if (m_ChargeSelector && m_ChargeSelector.GetSearchInput() && m_ChargeSelector.GetSearchInput().IsInWriteMode())
			return true;
		if (m_SuspectSelector && m_SuspectSelector.IsOpened())
			return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Per-frame
	//------------------------------------------------------------------------------------------------
	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	protected void UpdateFocus()
	{
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		// Opened from the MDT, focus is still on its (hidden) tile: drop it, so A cannot press it again. List page
		// only: the form's dropdowns may focus their own list.
		if (!m_bIssuePage && focused && !SCR_WidgetTools.InHierarchy(focused, m_wRoot) && GetGame().GetMenuManager().GetTopMenu() == this)
		{
			GetGame().GetWorkspace().SetFocusedWidget(null);
			focused = null;
		}
		if (!focused && IsUsingGamepad())
		{
			if (!m_bIssuePage && m_iRowCount > 0)
				FocusRow(0);
			else if (m_bIssuePage && m_SuspectSelector)
				GetGame().GetWorkspace().SetFocusedWidget(m_SuspectSelector.GetRootWidget());
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}

		if (focused == m_wLastFocused || m_bIssuePage)
			return;
		m_wLastFocused = focused;

		for (int i = 0; i < m_iRowCount; i++)
		{
			if (m_aRowButtons[i] && m_aRowButtons[i].GetRootWidget() == focused)
			{
				if (i != m_iFocusedRow)
					ShowDetail(i);
				if (IsUsingGamepad() && m_wListScroll && m_iRowCount > 1)
					m_wListScroll.SetSliderPos(0, i / (m_iRowCount - 1.0));
				return;
			}
		}
	}

	protected void UpdateScroll(float tDelta)
	{
		if (m_bIssuePage || !m_wDetailScroll)
			return;
		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;
		float x, y;
		m_wDetailScroll.GetSliderPos(x, y);
		m_wDetailScroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}

	protected void UpdateFooter()
	{
		bool gamepad = IsUsingGamepad();
		int key = 0;
		if (m_bIssuePage) key += 1;
		if (gamepad) key += 2;
		if (m_iRowCount > 0) key += 4;
		if (key == m_iLastHintKey)
			return;
		m_iLastHintKey = key;

		if (m_NewButton)
			m_NewButton.GetRootWidget().SetVisible(!m_bIssuePage);
		if (m_DeleteButton)
			m_DeleteButton.GetRootWidget().SetVisible(!m_bIssuePage && m_iRowCount > 0);
		Widget issueRoot = m_wRoot.FindAnyWidget("issueSizer");
		if (issueRoot)
			issueRoot.SetVisible(m_bIssuePage);

		if (!m_wFooterText)
			return;
		if (m_bIssuePage && gamepad)
			m_wFooterText.SetText("D-pad: move between fields     A: choose / type");
		else if (m_bIssuePage)
			m_wFooterText.SetText("Fill in suspect, charge and reason, then hold to issue.");
		else if (gamepad)
			m_wFooterText.SetText("D-pad: browse warrants     RS: scroll details");
		else
			m_wFooterText.SetText("Click a warrant to open it. Esc closes.");
	}
}
