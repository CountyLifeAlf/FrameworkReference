// BOLOs, full screen (opened from the MDT). Two pages like Warrants: the active list with the selected BOLO, and the
// form for a new one. X: new BOLO, hold Y: remove / submit. The server checks police and bounds every field
// (RL_BoloCharacter).
class RL_BoloMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 50;
	protected static const float SUBMIT_COOLDOWN = 2.0;   // remove; matches the server
	protected static const float CREATE_COOLDOWN = 10.0;  // submit; matches the server
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";
	protected static ref array<string> s_aRisks = {"LOW", "MEDIUM", "HIGH", "CRITICAL"};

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
	protected ref array<ref RL_BoloData> m_aBolos = {};
	protected int m_iRowCount;
	protected int m_iFocusedRow = -1;

	protected SCR_ComboBoxComponent m_TypeSelector;
	protected SCR_ComboBoxComponent m_RiskSelector;
	protected ref array<SCR_EditBoxComponent> m_aInputs = {};
	protected SCR_EditBoxComponent m_LocationInput;
	protected SCR_EditBoxComponent m_DirectionInput;
	protected SCR_EditBoxComponent m_ReasonInput;
	protected SCR_EditBoxComponent m_SuspectInput;
	protected SCR_EditBoxComponent m_DescriptionInput;
	protected SCR_EditBoxComponent m_VehicleInput;
	protected SCR_EditBoxComponent m_ColorInput;
	protected SCR_EditBoxComponent m_PlateInput;

	protected SCR_InputButtonComponent m_NewButton;
	protected SCR_InputButtonComponent m_RemoveButton;
	protected SCR_InputButtonComponent m_SubmitButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	protected bool m_bIssuePage;
	protected float m_fInputGrace;
	protected float m_fSubmitCooldown;
	protected float m_fCreateCooldown;
	protected Widget m_wLastFocused;
	protected int m_iLastHintKey = -1;

	static RL_BoloMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !character.IsPolice())
			return null;
		return RL_BoloMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_BoloMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wListPage = m_wRoot.FindAnyWidget("listPage");
		m_wIssuePage = m_wRoot.FindAnyWidget("issuePage");
		m_wCount = TextWidget.Cast(m_wRoot.FindAnyWidget("boloCount"));
		m_wEmpty = TextWidget.Cast(m_wRoot.FindAnyWidget("boloEmpty"));
		m_wDetailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailTitle"));
		m_wDetailSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailSubtitle"));
		m_wDetailBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("detailBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wListScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("boloScroll"));
		m_wDetailScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("detailScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("BoloRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("BoloRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("boloRowText" + i)));
		}
		m_CloseButton = HookButton("BoloCloseButton");

		m_TypeSelector = SCR_ComboBoxComponent.GetComboBoxComponent("typeSelector", m_wRoot);
		if (m_TypeSelector)
		{
			m_TypeSelector.ClearAll();
			m_TypeSelector.AddItem("Vehicle");
			m_TypeSelector.AddItem("Person");
			m_TypeSelector.SetCurrentItem(0);
			m_TypeSelector.m_OnChanged.Insert(OnTypeChanged);
			m_TypeSelector.m_OnClosed.Insert(OnFieldComboClosed);
		}
		m_RiskSelector = SCR_ComboBoxComponent.GetComboBoxComponent("riskSelector", m_wRoot);
		if (m_RiskSelector)
		{
			m_RiskSelector.ClearAll();
			foreach (string risk : s_aRisks)
			{
				m_RiskSelector.AddItem(risk);
			}
			m_RiskSelector.SetCurrentItem(0);
			m_RiskSelector.m_OnClosed.Insert(OnFieldComboClosed);
		}

		m_LocationInput = HookInput("LocationEditBox");
		m_DirectionInput = HookInput("DirectionEditBox");
		m_ReasonInput = HookInput("ReasonEditBox");
		m_SuspectInput = HookInput("SuspectNameEditBox");
		m_DescriptionInput = HookInput("SuspectDescEditBox");
		m_VehicleInput = HookInput("VehicleNameEditBox");
		m_ColorInput = HookInput("VehicleColorEditBox");
		m_PlateInput = HookInput("PlateEditBox");

		m_NewButton = SCR_InputButtonComponent.GetInputButtonComponent("NewBoloButton", m_wRoot);
		if (m_NewButton)
			m_NewButton.m_OnActivated.Insert(OnNew);
		m_RemoveButton = SCR_InputButtonComponent.GetInputButtonComponent("RemoveBoloButton", m_wRoot);
		if (m_RemoveButton)
			m_RemoveButton.m_OnActivated.Insert(OnRemove);
		m_SubmitButton = RL_CoolButtonComponent.FindInputButton("SubmitBoloRoot", m_wRoot);
		if (m_SubmitButton)
			m_SubmitButton.m_OnActivated.Insert(OnSubmit);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("BoloBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		ShowListPage();
		Reload();
	}

	override void OnMenuClose()
	{
		foreach (SCR_ModularButtonComponent button : m_aRowButtons)
		{
			if (button)
				button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_CloseButton)
			m_CloseButton.m_OnClicked.Remove(OnButtonClicked);
		foreach (SCR_EditBoxComponent input : m_aInputs)
		{
			if (input)
				input.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		}
		if (m_TypeSelector)
		{
			m_TypeSelector.m_OnChanged.Remove(OnTypeChanged);
			m_TypeSelector.m_OnClosed.Remove(OnFieldComboClosed);
		}
		if (m_RiskSelector)
			m_RiskSelector.m_OnClosed.Remove(OnFieldComboClosed);
		if (m_NewButton)
			m_NewButton.m_OnActivated.Remove(OnNew);
		if (m_RemoveButton)
			m_RemoveButton.m_OnActivated.Remove(OnRemove);
		if (m_SubmitButton)
			m_SubmitButton.m_OnActivated.Remove(OnSubmit);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.ReleaseBoloMenu(this);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;
		if (m_fSubmitCooldown > 0)
			m_fSubmitCooldown -= tDelta;
		if (m_fCreateCooldown > 0)
			m_fCreateCooldown -= tDelta;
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

	protected SCR_EditBoxComponent HookInput(string name)
	{
		SCR_EditBoxComponent input = SCR_EditBoxComponent.GetEditBoxComponent(name, m_wRoot);
		if (input)
		{
			input.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
			m_aInputs.Insert(input);
		}
		return input;
	}

	//------------------------------------------------------------------------------------------------
	// Data (RL_BoloCharacter)
	//------------------------------------------------------------------------------------------------
	protected void Reload()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;
		if (m_wEmpty)
		{
			m_wEmpty.SetText("Loading BOLOs...");
			m_wEmpty.SetVisible(m_iRowCount == 0);
		}
		character.GetActiveBolos(this);
	}

	void FillBoloList(bool success, array<ref RL_BoloData> results)
	{
		int keepId = 0;
		if (m_iFocusedRow >= 0 && m_iFocusedRow < m_iRowCount)
			keepId = m_aBolos[m_iFocusedRow].GetId();

		m_aBolos.Clear();
		if (success && results)
		{
			foreach (RL_BoloData bolo : results)
			{
				if (bolo)
					m_aBolos.Insert(bolo);
			}
		}

		m_iRowCount = Math.Min(m_aBolos.Count(), ROW_POOL);
		int keepRow = -1;
		for (int i = 0; i < ROW_POOL; i++)
		{
			bool used = i < m_iRowCount;
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(used);
			if (!used)
				continue;
			RL_BoloData bolo = m_aBolos[i];
			if (m_aRowTexts[i])
				m_aRowTexts[i].SetText(string.Format("%1  -  %2\n%3", bolo.GetRiskLevel(), Esc(bolo.GetDisplayTitle()), bolo.GetTimeAgo()));
			if (bolo.GetId() == keepId)
				keepRow = i;
		}

		if (m_wCount)
			m_wCount.SetText(string.Format("%1 active", m_aBolos.Count()));
		if (m_wEmpty)
		{
			if (!success)
				m_wEmpty.SetText("Could not load BOLOs.");
			else
				m_wEmpty.SetText("No active BOLOs.");
			m_wEmpty.SetVisible(m_iRowCount == 0);
		}

		if (m_iRowCount == 0)
		{
			m_iFocusedRow = -1;
			SetDetail("No BOLO selected", "", MUTED + "Active BOLOs appear on the left. X creates a new one." + END);
			m_iLastHintKey = -1;
			return;
		}
		if (keepRow < 0)
			keepRow = 0;
		ShowDetail(keepRow);
		if (!m_bIssuePage)
			FocusRow(keepRow);
	}

	// Server answer to a submit or a remove.
	void OnBoloResult(bool success, bool created)
	{
		if (success && created && m_bIssuePage)
			ShowListPage();
		Reload();
	}

	//------------------------------------------------------------------------------------------------
	// List page
	//------------------------------------------------------------------------------------------------
	protected void ShowListPage()
	{
		m_bIssuePage = false;
		if (m_wListPage)
			m_wListPage.SetVisible(true);
		if (m_wIssuePage)
			m_wIssuePage.SetVisible(false);
		m_wLastFocused = null;
		if (m_iRowCount > 0)
			FocusRow(Math.Max(m_iFocusedRow, 0));
		else
			SetDetail("No BOLO selected", "", MUTED + "Active BOLOs appear on the left. X creates a new one." + END);
		m_iLastHintKey = -1;
	}

	protected void ShowDetail(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;
		m_iFocusedRow = row;
		RL_BoloData bolo = m_aBolos[row];
		string type = bolo.GetBoloType();
		type.ToUpper();

		string body = "";
		if (bolo.IsPerson())
		{
			body += Field("SUSPECT", bolo.GetSuspectName());
			body += Field("DESCRIPTION", bolo.GetSuspectDescription());
			string vehicle = bolo.GetVehicleName();
			if (!vehicle.IsEmpty() && vehicle != "None")
				body += Field("LAST SEEN VEHICLE", VehicleText(bolo));
		}
		else
		{
			body += Field("VEHICLE", VehicleText(bolo));
		}
		body += Field("LAST KNOWN LOCATION", bolo.GetLastKnownLocation());
		string direction = bolo.GetDirectionOfTravel();
		if (direction.IsEmpty())
			direction = "Unknown";
		body += Field("DIRECTION OF TRAVEL", direction);
		body += Field("REASON", bolo.GetReason());
		body += Field("ISSUED BY", bolo.GetIssuerName() + "  -  " + bolo.GetTimeAgo());
		body += MUTED + "BOLO #" + bolo.GetId().ToString() + END;

		SetDetail(bolo.GetDisplayTitle(), string.Format("%1  -  %2 RISK", type, bolo.GetRiskLevel()), body);
		m_iLastHintKey = -1;
	}

	protected static string VehicleText(RL_BoloData bolo)
	{
		string text = bolo.GetVehicleName();
		if (!bolo.GetVehicleColor().IsEmpty())
			text += " (" + bolo.GetVehicleColor() + ")";
		if (!bolo.GetLicensePlate().IsEmpty())
			text += "  -  plate " + bolo.GetLicensePlate();
		return text;
	}

	protected static string Field(string label, string value)
	{
		if (value.IsEmpty())
			return "";
		return GOLD + label + END + "\n" + Esc(value) + "\n\n";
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

	protected void FocusRow(int row)
	{
		if (row >= 0 && row < m_iRowCount && m_aRowButtons[row])
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[row].GetRootWidget());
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
		if (m_TypeSelector)
			m_TypeSelector.SetCurrentItem(0);
		if (m_RiskSelector)
			m_RiskSelector.SetCurrentItem(0);
		foreach (SCR_EditBoxComponent input : m_aInputs)
		{
			input.SetValue("");
		}
		UpdateTypeFields();
		m_wLastFocused = null;
		if (m_TypeSelector)
			GetGame().GetWorkspace().SetFocusedWidget(m_TypeSelector.GetRootWidget());
		m_iLastHintKey = -1;
	}

	protected bool IsPersonForm()
	{
		return m_TypeSelector && m_TypeSelector.GetCurrentIndex() == 1;
	}

	protected void OnTypeChanged(SCR_ComboBoxComponent comp, int index)
	{
		UpdateTypeFields();
	}

	// Person BOLOs add suspect fields; the vehicle becomes the optional last seen vehicle.
	protected void UpdateTypeFields()
	{
		bool person = IsPersonForm();
		Widget personFields = m_wRoot.FindAnyWidget("personFields");
		if (personFields)
			personFields.SetVisible(person);
		TextWidget heading = TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleHeading"));
		if (heading)
		{
			if (person)
				heading.SetText("LAST SEEN VEHICLE  (optional)");
			else
				heading.SetText("VEHICLE");
		}
		TextWidget vehicleLabel = TextWidget.Cast(m_wRoot.FindAnyWidget("vehicleGroupLabel"));
		if (vehicleLabel)
		{
			if (person)
				vehicleLabel.SetText("Vehicle");
			else
				vehicleLabel.SetText("Vehicle  (required)");
		}
	}

	protected string Value(SCR_EditBoxComponent input)
	{
		if (!input)
			return "";
		return input.GetValue().Trim();
	}

	// Returns "" when the form is complete, otherwise what is missing.
	protected string GetFormProblem()
	{
		if (IsPersonForm() && Value(m_SuspectInput).IsEmpty())
			return "Enter the suspect's name.";
		if (!IsPersonForm() && Value(m_VehicleInput).IsEmpty())
			return "Enter the vehicle.";
		if (Value(m_LocationInput).IsEmpty())
			return "Enter the last known location.";
		if (Value(m_ReasonInput).IsEmpty())
			return "Enter a reason.";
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

	// Hold Y on the list page. Submit shares the action, so each handler checks its page.
	protected void OnRemove(SCR_InputButtonComponent btn)
	{
		if (m_bIssuePage || IsFieldBusy() || m_fSubmitCooldown > 0)
			return;
		if (m_iFocusedRow < 0 || m_iFocusedRow >= m_iRowCount)
			return;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;
		m_fSubmitCooldown = SUBMIT_COOLDOWN;
		character.RemoveBolo(this, m_aBolos[m_iFocusedRow].GetId());
	}

	protected void OnSubmit(SCR_InputButtonComponent btn)
	{
		if (!m_bIssuePage || IsFieldBusy() || m_fSubmitCooldown > 0)
			return;
		if (m_fCreateCooldown > 0)
		{
			RL_Utils.Notify(string.Format("Wait %1 s before issuing another BOLO.", Math.Ceil(m_fCreateCooldown)), "BOLO", 5, RL_NotificationType.ERROR);
			return;
		}
		string problem = GetFormProblem();
		if (!problem.IsEmpty())
		{
			RL_Utils.Notify(problem, "BOLO", 5, RL_NotificationType.ERROR);
			return;
		}
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;

		string type = "vehicle";
		string suspect, description;
		if (IsPersonForm())
		{
			type = "person";
			suspect = Value(m_SuspectInput);
			description = Value(m_DescriptionInput);
		}
		string risk = "LOW";
		if (m_RiskSelector)
			risk = s_aRisks[Math.ClampInt(m_RiskSelector.GetCurrentIndex(), 0, s_aRisks.Count() - 1)];

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("boloType", type);
		json.WriteValue("vehicleName", Value(m_VehicleInput));
		json.WriteValue("vehicleColor", Value(m_ColorInput));
		json.WriteValue("licensePlate", Value(m_PlateInput));
		json.WriteValue("suspectName", suspect);
		json.WriteValue("suspectDescription", description);
		json.WriteValue("lastKnownLocation", Value(m_LocationInput));
		json.WriteValue("directionOfTravel", Value(m_DirectionInput));
		json.WriteValue("riskLevel", risk);
		json.WriteValue("reason", Value(m_ReasonInput));

		m_fSubmitCooldown = SUBMIT_COOLDOWN;
		m_fCreateCooldown = CREATE_COOLDOWN;
		character.CreateBolo(this, json.SaveToString());
	}

	// B: form -> list, list -> close. Leaves a text field or dropdown first.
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
		foreach (SCR_EditBoxComponent input : m_aInputs)
		{
			if (input && input.IsInWriteMode())
				return true;
		}
		if (m_TypeSelector && m_TypeSelector.IsOpened())
			return true;
		if (m_RiskSelector && m_RiskSelector.IsOpened())
			return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Per-frame
	//------------------------------------------------------------------------------------------------
	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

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
			else if (m_bIssuePage && m_TypeSelector)
				GetGame().GetWorkspace().SetFocusedWidget(m_TypeSelector.GetRootWidget());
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
		if (m_RemoveButton)
			m_RemoveButton.GetRootWidget().SetVisible(!m_bIssuePage && m_iRowCount > 0);
		Widget submit = m_wRoot.FindAnyWidget("submitSizer");
		if (submit)
			submit.SetVisible(m_bIssuePage);

		if (!m_wFooterText)
			return;
		if (m_bIssuePage && gamepad)
			m_wFooterText.SetText("D-pad: move between fields     A: choose / type     hold Y: submit     B: back");
		else if (m_bIssuePage)
			m_wFooterText.SetText("Fill in the BOLO, then hold to submit.");
		else if (gamepad)
			m_wFooterText.SetText("D-pad: browse BOLOs     X: new     hold Y: remove     RS: scroll details");
		else
			m_wFooterText.SetText("Click a BOLO to open it. Esc closes.");
	}
}
