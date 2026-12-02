// Arrest processing menu. The report builder only composes the arrest notes text on the client; the charge
// itself still goes through ChargePlayer and the server re-checks distance, police and amounts.
// The suspect's name is free text (whatever they gave or their ID says) unless this officer fingerprinted them in the
// last 30 minutes (RL_FingerprintCharacter), when the real name is filled in and locked. The name only goes into the
// report and the officer's notifications: the charge is always filed against the suspect's real character.
// Charge type (Generic, Attempted, Accessory, Conspiracy, Solicitation) scales the statute's months (RL_ChargeTypes):
// picking one fills in the scaled base, the range warnings use the scaled min/max, and the charge is filed as e.g.
// "Attempted Robbery". RL_ChargeSelector holds the type, so a type chosen in the Code of Laws picker comes back too.
class RL_PoliceChargeUI : ChimeraMenuBase
{
	protected static const float REFRESH_INTERVAL = 0.15;
	protected static const float SUBMIT_COOLDOWN = 3.0;
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const string VALUE_TAG = "<color rgba=\"242,194,48,255\">";
	protected static const string MISSING_TAG = "<color rgba=\"140,155,175,255\">";
	protected static const string TAG_CLOSE = "</color>";

	// Combo indexes. 0 is always the "Select..." placeholder.
	protected static const int BASIS_PROCESSING = 4;
	protected static const int LEGAL_ATTORNEY = 1;
	protected static const int LEGAL_JUDGE = 2;
	protected static const int LEGAL_DECLINED = 3;
	protected static const int OUTCOME_GUILTY_DEFAULT = 1;
	protected static const int OUTCOME_RELEASED = 2;
	protected static const int OUTCOME_TRIAL_GUILTY = 3;
	protected static const int OUTCOME_TRIAL_NOT_GUILTY = 4;

	protected Widget m_wRoot;
	protected SCR_EditBoxComponent m_nameInput;
	protected Widget m_wVerifiedName;
	protected TextWidget m_wSuspectNameHint;
	protected string m_sFingerprintName;	// "" when not fingerprinted recently: the name is free text
	protected SCR_EditBoxComponent m_ticketInput;
	protected SCR_EditBoxComponent m_jailInput;
	protected SCR_EditBoxComponent m_searchInput;
	protected SCR_EditBoxComponent m_timeInput;
	protected SCR_EditBoxComponent m_narrativeInput;
	protected SCR_EditBoxComponent m_assistInput;
	protected SCR_EditBoxComponent m_reportEditInput;
	protected ItemPreviewManagerEntity m_characterPreviewManager;
	protected ItemPreviewWidget m_characterPreview;
	protected SCR_ComboBoxComponent m_licenseSelector;
	protected SCR_ComboBoxComponent m_chargeTypeSelector;
	protected SCR_ComboBoxComponent m_basisSelector;
	protected SCR_ComboBoxComponent m_pleaSelector;
	protected SCR_ComboBoxComponent m_legalSelector;
	protected SCR_ComboBoxComponent m_outcomeSelector;
	protected ref array<string> m_licenseIds;

	protected TextWidget m_wOfficerName;
	protected RichTextWidget m_wReportPreview;
	protected ScrollLayoutWidget m_wReportScroll;
	protected Widget m_wReportEditBox;
	protected Widget m_wCustodySection;
	protected Widget m_wCustodyHint;
	protected TextWidget m_wReportModeText;
	protected TextWidget m_wFooterText;

	protected ref array<SCR_ModularButtonComponent> m_aModularButtons = {};
	protected SCR_ModularButtonComponent m_MedicalYes;
	protected SCR_ModularButtonComponent m_MedicalNo;
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_SubmitButton;
	protected SCR_InputButtonComponent m_CancelButton;
	protected SCR_InputButtonComponent m_EditReportButton;

	protected ref array<SCR_EditBoxComponent> m_aEditBoxes = {};
	protected ref array<SCR_ComboBoxComponent> m_aComboBoxes = {};

	// D-pad focus cue: the focused field's label (and dropdown border) turns gold. Colours are sRGB via FromSRGBA (widget colours are linear).
	protected ref array<Widget> m_aFocusRoots = {};
	protected ref array<TextWidget> m_aFocusLabels = {};
	protected ref array<ImageWidget> m_aFocusBorders = {};
	protected Widget m_wLastFocused;
	protected bool m_bFocusInitialized;
	protected int m_iLastDevice = -1;

	protected SCR_ChimeraCharacter m_suspectCharacter;
	protected SCR_ChimeraCharacter m_policeCharacter;

	// Charge selection: live search results or the Code of Laws picker.
	protected RL_CrimeData m_SelectedCrime;
	protected ref RL_ChargeSelector m_ChargeSelector;
	protected TextWidget m_wSentenceHint;
	protected string m_sLastSentenceHint;

	protected string m_sOfficerName;
	protected int m_iMedical = -1; // -1 not answered, 0 no, 1 yes
	protected bool m_bEditingReport;
	protected string m_sLastPreview;
	protected float m_fRefreshAccumulator;
	protected float m_fSubmitCooldown;
	protected float m_fInputGrace;
	protected float m_fReportScroll;

	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_nameInput = SCR_EditBoxComponent.GetEditBoxComponent("SuspectNameEditBox", m_wRoot);
		m_wVerifiedName = m_wRoot.FindAnyWidget("suspectNameSizer");
		m_wSuspectNameHint = TextWidget.Cast(m_wRoot.FindAnyWidget("suspectNameHint"));
		m_ticketInput = SCR_EditBoxComponent.GetEditBoxComponent("TicketEditBox", m_wRoot);
		m_jailInput = SCR_EditBoxComponent.GetEditBoxComponent("JailEditBox", m_wRoot);
		m_timeInput = SCR_EditBoxComponent.GetEditBoxComponent("IncidentTimeEditBox", m_wRoot);
		m_narrativeInput = SCR_EditBoxComponent.GetEditBoxComponent("NarrativeEditBox", m_wRoot);
		m_assistInput = SCR_EditBoxComponent.GetEditBoxComponent("AssistEditBox", m_wRoot);
		m_reportEditInput = SCR_EditBoxComponent.GetEditBoxComponent("ReportEditBox", m_wRoot);
		m_licenseSelector = SCR_ComboBoxComponent.GetComboBoxComponent("licenseSelector", m_wRoot);
		m_chargeTypeSelector = SCR_ComboBoxComponent.GetComboBoxComponent("chargeTypeSelector", m_wRoot);
		m_basisSelector = SCR_ComboBoxComponent.GetComboBoxComponent("basisSelector", m_wRoot);
		m_pleaSelector = SCR_ComboBoxComponent.GetComboBoxComponent("pleaSelector", m_wRoot);
		m_legalSelector = SCR_ComboBoxComponent.GetComboBoxComponent("legalSelector", m_wRoot);
		m_outcomeSelector = SCR_ComboBoxComponent.GetComboBoxComponent("outcomeSelector", m_wRoot);

		m_wOfficerName = TextWidget.Cast(m_wRoot.FindAnyWidget("officerName"));
		m_wReportPreview = RichTextWidget.Cast(m_wRoot.FindAnyWidget("reportPreview"));
		m_wReportScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("reportScroll"));
		m_wReportEditBox = m_wRoot.FindAnyWidget("ReportEditBox");
		m_wCustodySection = m_wRoot.FindAnyWidget("custodySection");
		m_wCustodyHint = m_wRoot.FindAnyWidget("custodyHint");
		m_wReportModeText = TextWidget.Cast(m_wRoot.FindAnyWidget("reportModeText"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wSentenceHint = TextWidget.Cast(m_wRoot.FindAnyWidget("sentenceHint"));

		// Search / results / card / Browse Code of Laws are shared with the warrant form.
		m_ChargeSelector = new RL_ChargeSelector();
		m_ChargeSelector.Init(m_wRoot);
		m_ChargeSelector.m_OnSelected.Insert(OnCrimeSelected);
		m_searchInput = m_ChargeSelector.GetSearchInput();

		m_MedicalYes = HookButton("MedicalYes");
		m_MedicalNo = HookButton("MedicalNo");
		m_CloseButton = HookButton("CloseButton");

		// Footer/header actions are input buttons so the right glyph (A/B/X/Y or key) shows for the device in use.
		m_SubmitButton = RL_CoolButtonComponent.FindInputButton("SubmitButtonRoot", m_wRoot);
		if (m_SubmitButton)
			m_SubmitButton.m_OnActivated.Insert(OnSubmit);
		m_CancelButton = RL_CoolButtonComponent.FindInputButton("CancelButtonRoot", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnBack);
		m_EditReportButton = SCR_InputButtonComponent.GetInputButtonComponent("EditReportButton", m_wRoot);
		if (m_EditReportButton)
			m_EditReportButton.m_OnActivated.Insert(OnEditReport);

		RegisterEditBox(m_nameInput, "suspectLabel");
		RegisterEditBox(m_ticketInput, "ticketGroupLabel");
		RegisterEditBox(m_jailInput, "jailGroupLabel");
		RegisterEditBox(m_searchInput, "searchGroupLabel");
		RegisterComboBox(m_chargeTypeSelector, "chargeTypeGroupLabel", "chargeTypeSelectorBoxBorder");
		if (m_chargeTypeSelector)
			m_chargeTypeSelector.m_OnChanged.Insert(OnChargeTypeChanged);
		foreach (SCR_ModularButtonComponent resultButton : m_ChargeSelector.GetResultButtons())
		{
			if (resultButton)
				RegisterFocus(resultButton.GetRootWidget(), "searchGroupLabel", "");
		}
		RegisterComboBox(m_licenseSelector, "licenseGroupLabel", "licenseSelectorBoxBorder");
		RegisterEditBox(m_timeInput, "timeGroupLabel");
		RegisterComboBox(m_basisSelector, "basisGroupLabel", "basisSelectorBoxBorder");
		RegisterEditBox(m_narrativeInput, "narrativeGroupLabel");
		RegisterComboBox(m_pleaSelector, "pleaGroupLabel", "pleaSelectorBoxBorder");
		RegisterComboBox(m_legalSelector, "legalGroupLabel", "legalSelectorBoxBorder");
		if (m_MedicalYes)
			RegisterFocus(m_MedicalYes.GetRootWidget(), "medicalLabel", "");
		if (m_MedicalNo)
			RegisterFocus(m_MedicalNo.GetRootWidget(), "medicalLabel", "");
		RegisterComboBox(m_outcomeSelector, "outcomeGroupLabel", "outcomeSelectorBoxBorder");
		RegisterEditBox(m_assistInput, "assistGroupLabel");
		RegisterEditBox(m_reportEditInput, "", "");

		FillReportSelectors();

		if (m_timeInput)
			m_timeInput.SetValue(GetGameTimeText());

		RenderMedical();
		RenderEditMode();
		RefreshReport();
		FocusFirstField();
	}

	override void OnMenuClose()
	{
		// Backing out puts the clipboard away; after a successful charge the give is already playing and this is a no-op.
		if (m_policeCharacter)
			m_policeCharacter.CitationPutAway();

		foreach (SCR_ModularButtonComponent button : m_aModularButtons)
		{
			if (button)
				button.m_OnClicked.Remove(OnModularButtonClicked);
		}
		m_aModularButtons.Clear();

		if (m_SubmitButton)
			m_SubmitButton.m_OnActivated.Remove(OnSubmit);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnBack);
		if (m_EditReportButton)
			m_EditReportButton.m_OnActivated.Remove(OnEditReport);
		if (m_ChargeSelector)
			m_ChargeSelector.Detach();
		if (m_chargeTypeSelector)
			m_chargeTypeSelector.m_OnChanged.Remove(OnChargeTypeChanged);

		foreach (SCR_EditBoxComponent editBox : m_aEditBoxes)
		{
			if (editBox)
				editBox.m_OnWriteModeLeave.Remove(OnFieldWriteModeLeft);
		}
		foreach (SCR_ComboBoxComponent comboBox : m_aComboBoxes)
		{
			if (comboBox)
				comboBox.m_OnClosed.Remove(OnFieldComboClosed);
		}
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (m_fSubmitCooldown > 0)
			m_fSubmitCooldown -= tDelta;
		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;

		UpdateReportScroll(tDelta);

		m_fRefreshAccumulator += tDelta;
		if (m_fRefreshAccumulator < REFRESH_INTERVAL)
			return;
		m_fRefreshAccumulator = 0;

		RefreshReport();
		UpdateDeviceHints();
		UpdateFocusHighlight();
	}

	//------------------------------------------------------------------------------------------------
	// Controller support
	//------------------------------------------------------------------------------------------------
	protected void RegisterEditBox(SCR_EditBoxComponent editBox, string labelName, string borderName = "")
	{
		if (!editBox)
			return;
		editBox.m_OnWriteModeLeave.Insert(OnFieldWriteModeLeft);
		m_aEditBoxes.Insert(editBox);
		if (!labelName.IsEmpty())
			RegisterFocus(editBox.GetRootWidget(), labelName, borderName);
	}

	protected void RegisterComboBox(SCR_ComboBoxComponent comboBox, string labelName, string borderName)
	{
		if (!comboBox)
			return;
		comboBox.m_OnClosed.Insert(OnFieldComboClosed);
		m_aComboBoxes.Insert(comboBox);
		RegisterFocus(comboBox.GetRootWidget(), labelName, borderName);
	}

	protected void RegisterFocus(Widget focusRoot, string labelName, string borderName)
	{
		if (!focusRoot)
			return;
		m_aFocusRoots.Insert(focusRoot);
		m_aFocusLabels.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget(labelName)));
		if (borderName.IsEmpty())
			m_aFocusBorders.Insert(null);
		else
			m_aFocusBorders.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget(borderName)));
	}

	protected void OnFieldWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	protected void OnFieldComboClosed(SCR_ComboBoxComponent comboBox)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	// B/Esc, X/R and hold Y/F belong to the text field or dropdown while one is in use.
	protected bool IsFieldBusy()
	{
		if (m_fInputGrace > 0)
			return true;

		foreach (SCR_EditBoxComponent editBox : m_aEditBoxes)
		{
			if (editBox && editBox.IsInWriteMode())
				return true;
		}
		foreach (SCR_ComboBoxComponent comboBox : m_aComboBoxes)
		{
			if (comboBox && comboBox.IsOpened())
				return true;
		}
		return false;
	}

	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	// The name box while the name is free text, otherwise the ticket amount.
	protected void FocusFirstField()
	{
		if (m_nameInput && m_sFingerprintName.IsEmpty())
			GetGame().GetWorkspace().SetFocusedWidget(m_nameInput.GetRootWidget());
		else if (m_ticketInput)
			GetGame().GetWorkspace().SetFocusedWidget(m_ticketInput.GetRootWidget());
		m_bFocusInitialized = true;
	}

	protected void UpdateDeviceHints()
	{
		bool gamepad = IsUsingGamepad();
		int device = 0;
		if (gamepad)
			device = 1;
		if (device == m_iLastDevice)
			return;
		m_iLastDevice = device;

		if (!m_wFooterText)
			return;

		if (gamepad)
			m_wFooterText.SetText("D-pad: move between fields     A: choose / type     B: back");
		else
			m_wFooterText.SetText("Click a field or use the arrow keys. Esc cancels.");
	}

	protected void UpdateFocusHighlight()
	{
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();

		// A gamepad always needs something focused, e.g. after the mouse cleared it.
		if (!focused && IsUsingGamepad())
		{
			FocusFirstField();
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}

		if (focused == m_wLastFocused)
			return;
		m_wLastFocused = focused;

		int focusedIndex = -1;
		Widget walk = focused;
		while (walk && focusedIndex < 0)
		{
			focusedIndex = m_aFocusRoots.Find(walk);
			walk = walk.GetParent();
		}

		TextWidget focusedLabel;
		if (focusedIndex >= 0)
			focusedLabel = m_aFocusLabels[focusedIndex];

		Color gold = Color.FromSRGBA(242, 194, 48, 255);
		Color labelIdle = Color.FromSRGBA(220, 227, 236, 255);
		Color borderIdle = Color.FromSRGBA(38, 64, 95, 255);

		for (int i = 0; i < m_aFocusRoots.Count(); i++)
		{
			TextWidget label = m_aFocusLabels[i];
			if (label)
			{
				if (focusedLabel && label == focusedLabel)
					label.SetColor(gold);
				else
					label.SetColor(labelIdle);
			}

			ImageWidget border = m_aFocusBorders[i];
			if (border)
			{
				if (i == focusedIndex)
					border.SetColor(gold);
				else
					border.SetColor(borderIdle);
			}
		}
	}

	// Right stick scrolls the generated report when it runs past the panel.
	protected void UpdateReportScroll(float tDelta)
	{
		if (m_bEditingReport || !m_wReportScroll)
			return;

		foreach (SCR_ComboBoxComponent comboBox : m_aComboBoxes)
		{
			if (comboBox && comboBox.IsOpened())
				return;
		}

		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;

		m_fReportScroll = Math.Clamp(m_fReportScroll - value * SCROLL_SPEED * tDelta, 0, 1);
		m_wReportScroll.SetSliderPos(0, m_fReportScroll);
	}

	protected void FillReportSelectors()
	{
		RL_ChargeTypes.FillSelector(m_chargeTypeSelector);

		if (m_basisSelector)
		{
			m_basisSelector.ClearAll();
			m_basisSelector.AddItem("Select...");
			m_basisSelector.AddItem("Witnessed");
			m_basisSelector.AddItem("Observed");
			m_basisSelector.AddItem("Gained knowledge of");
			m_basisSelector.AddItem("Processing for another deputy");
			m_basisSelector.SetCurrentItem(0);
		}

		if (m_pleaSelector)
		{
			m_pleaSelector.ClearAll();
			m_pleaSelector.AddItem("Select...");
			m_pleaSelector.AddItem("Guilty");
			m_pleaSelector.AddItem("Not guilty");
			m_pleaSelector.SetCurrentItem(0);
		}

		if (m_legalSelector)
		{
			m_legalSelector.ClearAll();
			m_legalSelector.AddItem("Select...");
			m_legalSelector.AddItem("Attorney requested - no show (15 min)");
			m_legalSelector.AddItem("Judge requested - trial declined/unavailable");
			m_legalSelector.AddItem("Declined legal representation");
			m_legalSelector.SetCurrentItem(0);
		}

		if (m_outcomeSelector)
		{
			m_outcomeSelector.ClearAll();
			m_outcomeSelector.AddItem("Select...");
			m_outcomeSelector.AddItem("Found guilty by default");
			m_outcomeSelector.AddItem("Released due to emerging facts");
			m_outcomeSelector.AddItem("Taken to trial - found guilty");
			m_outcomeSelector.AddItem("Taken to trial - found not guilty");
			m_outcomeSelector.SetCurrentItem(0);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Charge selection
	//------------------------------------------------------------------------------------------------
	// Pre-fill from the picked statute; both stay editable. The picker may have changed the charge type.
	protected void OnCrimeSelected(RL_CrimeData crime)
	{
		m_SelectedCrime = crime;

		if (m_chargeTypeSelector)
			m_chargeTypeSelector.SetCurrentItem(GetChargeType());
		FillJailFromCharge();
		if (m_ticketInput)
		{
			string fineText = crime.GetFineText();
			fineText.ToLower();
			int ticket = crime.GetFine();
			if (fineText.StartsWith("up to"))
				ticket = 0;
			m_ticketInput.SetValue(ticket.ToString());
		}

		RefreshReport();
	}

	// The charge type's base months for the selected statute (0 for fine-only statutes).
	protected void FillJailFromCharge()
	{
		if (!m_jailInput || !m_SelectedCrime)
			return;

		int jail = 0;
		if (m_SelectedCrime.GetMaxMonths() > 0)
			jail = RL_ChargeTypes.GetBaseMonths(m_SelectedCrime, GetChargeType());
		m_jailInput.SetValue(jail.ToString());
	}

	// Recalculates the jail box from the statute; the ticket is not scaled.
	protected void OnChargeTypeChanged(SCR_ComboBoxComponent comboBox, int index)
	{
		m_ChargeSelector.SetChargeType(index);
		FillJailFromCharge();
		RefreshReport();
	}

	protected RL_EChargeType GetChargeType()
	{
		if (!m_ChargeSelector)
			return RL_EChargeType.GENERIC;
		return m_ChargeSelector.GetChargeType();
	}

	// "Your limit: 35 months" plus warnings against the selected statute's range.
	protected void UpdateSentenceHint()
	{
		if (!m_wSentenceHint)
			return;

		RL_ChargePermission permission = RL_ChargeRules.GetPermission(m_policeCharacter);
		string hint;
		bool warning;
		if (!permission)
		{
			hint = "You are not authorised to charge.";
			warning = true;
		}
		else
		{
			hint = string.Format("Your jail limit: %1 months.", permission.m_iMaxJailMonths);
			int jail = GetJailInput();
			if (jail > permission.m_iMaxJailMonths)
			{
				hint += " Over your limit - a Justice is needed.";
				warning = true;
			}
			else if (m_SelectedCrime && jail > 0 && m_SelectedCrime.GetMaxMonths() > 0)
			{
				// Against the charge type's range: "Below the Attempted minimum (6)."
				RL_EChargeType chargeType = GetChargeType();
				string rangeName = "statute";
				if (chargeType != RL_EChargeType.GENERIC)
					rangeName = RL_ChargeTypes.GetName(chargeType);
				int minMonths = RL_ChargeTypes.GetBaseMonths(m_SelectedCrime, chargeType);
				int maxMonths = RL_ChargeTypes.GetMaxMonths(m_SelectedCrime, chargeType);
				if (jail < minMonths)
				{
					hint += string.Format(" Below the %1 minimum (%2).", rangeName, minMonths);
					warning = true;
				}
				else if (jail > maxMonths)
				{
					hint += string.Format(" Above the %1 maximum (%2).", rangeName, maxMonths);
					warning = true;
				}
			}

			// Shown before the report is filled in: away from the DOC the server refuses jail time on submit.
			bool atPrison;
			if (GetCorrectionsBooking(atPrison))
			{
				if (atPrison)
				{
					hint += " Corrections is open - walk them to a cell after booking.";
				}
				else
				{
					hint += " Corrections is open - jail time is booked at the DOC.";
					if (jail > 0)
						warning = true;
				}
			}
		}

		if (hint == m_sLastSentenceHint)
			return;
		m_sLastSentenceHint = hint;
		m_wSentenceHint.SetText(hint);
		if (warning)
			m_wSentenceHint.SetColor(Color.FromSRGBA(242, 153, 64, 255));
		else
			m_wSentenceHint.SetColor(Color.FromSRGBA(140, 157, 181, 255));
	}

	// True while Corrections is open on the MDT; atPrison when the suspect is inside the jail bounds. A hint only, the
	// server decides on submit. Without the prison loaded here atPrison stays false and the hint shows the general rule.
	protected bool GetCorrectionsBooking(out bool atPrison)
	{
		RL_AlertLevelManagerComponent alertManager = RL_AlertLevelManagerComponent.GetInstance();
		if (!m_suspectCharacter || !alertManager || !alertManager.IsCorrectionsOpen())
			return false;

		RL_JailManagerComponent jailManager = RL_JailManagerComponent.GetInstance();
		atPrison = jailManager && !jailManager.IsOutsideJailBounds(m_suspectCharacter);
		return true;
	}

	// Real name, locked, when this officer fingerprinted the suspect recently; otherwise the free-text box.
	protected void SetSuspectName()
	{
		m_sFingerprintName = "";
		if (m_suspectCharacter && m_policeCharacter)
			m_sFingerprintName = m_policeCharacter.GetFingerprintedName(m_suspectCharacter.GetCharacterId());
		bool verified = !m_sFingerprintName.IsEmpty();

		TextWidget suspectName = TextWidget.Cast(m_wRoot.FindAnyWidget("suspectName"));
		if (suspectName)
			suspectName.SetText(m_sFingerprintName);
		if (m_wVerifiedName)
			m_wVerifiedName.SetVisible(verified);
		if (m_nameInput)
			m_nameInput.GetRootWidget().SetVisible(!verified);

		if (m_wSuspectNameHint)
		{
			if (verified)
			{
				m_wSuspectNameHint.SetText("FINGERPRINT MATCH");
				m_wSuspectNameHint.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			}
			else
			{
				m_wSuspectNameHint.SetText("Not fingerprinted - enter the name they gave");
				m_wSuspectNameHint.SetColor(Color.FromSRGBA(140, 157, 181, 255));
			}
		}
		FocusFirstField();
	}

	//! The name the report is filed under: the fingerprint match, or what the officer typed ("" when nothing yet).
	string GetSuspectName()
	{
		if (!m_sFingerprintName.IsEmpty())
			return m_sFingerprintName;
		if (!m_nameInput)
			return "";
		return m_nameInput.GetValue().Trim();
	}

	void SetSuspectPreview()
	{
		if(!m_suspectCharacter)
			return;

		ResourceName prefabToPreview = RL_ShopUtils.ExtractEntityPrefabName(m_suspectCharacter);

		m_characterPreview = ItemPreviewWidget.Cast(m_wRoot.FindAnyWidget("characterPreview"));
		if(!m_characterPreview) return;

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world) return;

		m_characterPreviewManager = world.GetItemPreviewManager();
		if(!m_characterPreviewManager) return;

		m_characterPreviewManager.SetPreviewItemFromPrefab(m_characterPreview, prefabToPreview, null, true);
	}

	void FillLicenseSelector()
	{
		if (!m_licenseSelector) return;

		m_licenseSelector.ClearAll();
		m_licenseIds = {};

		m_licenseSelector.AddItem("None");
		m_licenseIds.Insert("");

		if (!m_suspectCharacter) return;

		string licenses = m_suspectCharacter.GetLicenses();
		if (!licenses || licenses.IsEmpty()) return;

		array<string> licenseArray = {};
		licenses.Split(",", licenseArray, true);

		foreach (string licId : licenseArray)
		{
			int licNum = licId.ToInt();
			if (!IsLicenseRevokable(licNum)) continue;
			string licName = GetLicenseName(licNum);
			if (licName != "" && licName != "Unknown")
			{
				m_licenseSelector.AddItem(licName);
				m_licenseIds.Insert(licId);
			}
		}

		m_licenseSelector.SetCurrentItem(0);
	}

	protected void SetOfficerName()
	{
		m_sOfficerName = "";
		if (m_policeCharacter)
		{
			m_sOfficerName = m_policeCharacter.GetCharacterName();
			RL_ChargePermission permission = RL_ChargeRules.GetPermission(m_policeCharacter);
			if (permission && !permission.m_sReportTitle.IsEmpty())
			{
				m_sOfficerName = permission.m_sReportTitle + " " + m_sOfficerName;
			}
			else
			{
				Tuple2<string, string> rank = GetPoliceRankName(m_policeCharacter.GetPoliceRank(), m_policeCharacter.GetPoliceType());
				if (rank && rank.param1 != "")
					m_sOfficerName = rank.param1 + " " + m_sOfficerName;
			}
		}

		if (m_wOfficerName)
			m_wOfficerName.SetText(m_sOfficerName);
	}

	protected SCR_ModularButtonComponent HookButton(string widgetName)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (!button)
			return null;

		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (!comp)
			return null;

		comp.m_OnClicked.Insert(OnModularButtonClicked);
		m_aModularButtons.Insert(comp);
		return comp;
	}

	protected void OnModularButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button)
			return;

		if (button == m_MedicalYes)
		{
			m_iMedical = 1;
			RenderMedical();
		}
		else if (button == m_MedicalNo)
		{
			m_iMedical = 0;
			RenderMedical();
		}
		else if (button == m_CloseButton)
		{
			CloseMenu();
			return;
		}

		RefreshReport();
	}

	protected void OnEditReport(SCR_InputButtonComponent btn)
	{
		if (IsFieldBusy())
			return;

		m_bEditingReport = !m_bEditingReport;
		if (m_bEditingReport && m_reportEditInput)
			m_reportEditInput.SetValue(BuildReport(false));
		RenderEditMode();
		RefreshReport();

		// Move controller focus to where the work is now.
		if (m_bEditingReport && m_reportEditInput)
			GetGame().GetWorkspace().SetFocusedWidget(m_reportEditInput.GetRootWidget());
		else if (m_basisSelector)
			GetGame().GetWorkspace().SetFocusedWidget(m_basisSelector.GetRootWidget());
	}

	protected void RenderMedical()
	{
		RenderToggle("MedicalYes", "medicalYesText", m_iMedical == 1);
		RenderToggle("MedicalNo", "medicalNoText", m_iMedical == 0);
	}

	protected void RenderToggle(string buttonName, string textName, bool selected)
	{
		ImageWidget bg = ImageWidget.Cast(m_wRoot.FindAnyWidget(buttonName + "Bg"));
		TextWidget label = TextWidget.Cast(m_wRoot.FindAnyWidget(textName));

		if (selected)
		{
			if (bg) bg.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			if (label) label.SetColor(Color.FromSRGBA(8, 15, 26, 255));
		}
		else
		{
			if (bg) bg.SetColor(Color.FromSRGBA(5, 14, 25, 255));
			if (label) label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
		}
	}

	protected void RenderEditMode()
	{
		if (m_wReportScroll)
			m_wReportScroll.SetVisible(!m_bEditingReport);
		if (m_wReportEditBox)
			m_wReportEditBox.SetVisible(m_bEditingReport);

		if (m_wReportModeText)
		{
			if (m_bEditingReport)
				m_wReportModeText.SetText("Editing - entries no longer update it");
			else
				m_wReportModeText.SetText("Built from your entries");
		}

		if (m_EditReportButton)
		{
			if (m_bEditingReport)
				m_EditReportButton.SetLabel("Rebuild report");
			else
				m_EditReportButton.SetLabel("Edit report");
		}
	}

	// Custody fields only matter when the suspect is going to jail.
	protected void RefreshReport()
	{
		bool custody = GetJailInput() > 0;
		if (m_wCustodySection)
			m_wCustodySection.SetVisible(custody);
		if (m_wCustodyHint)
			m_wCustodyHint.SetVisible(!custody);
		UpdateSentenceHint();

		if (m_bEditingReport || !m_wReportPreview)
			return;

		string preview = BuildReport(true);
		if (preview == m_sLastPreview)
			return;

		m_sLastPreview = preview;
		m_wReportPreview.SetText(preview);
	}

	//------------------------------------------------------------------------------------------------
	// Report text
	//------------------------------------------------------------------------------------------------
	protected string BuildReport(bool richText)
	{
		string suspectValue = ValOrMissing(GetSuspectName(), "suspect name", richText);

		string time = "";
		if (m_timeInput)
			time = m_timeInput.GetValue().Trim();

		string crime = "";
		if (m_SelectedCrime)
			crime = string.Format("%1 (%2, %3)", RL_ChargeTypes.FormatTitle(m_SelectedCrime, GetChargeType()), m_SelectedCrime.GetCode(), m_SelectedCrime.GetClass());

		string crimeValue = ValOrMissing(crime, "crime", richText);
		string officerValue = ValOrMissing(m_sOfficerName, "rank and name", richText);
		string timeValue = ValOrMissing(time, "time", richText);

		string report;
		int basis = GetIndex(m_basisSelector);
		if (basis == BASIS_PROCESSING)
		{
			report = string.Format("I, %1, at %2, %3 %4 on behalf of another deputy for the offense of %5.",
				officerValue, timeValue, Val("processed", richText), suspectValue, crimeValue);
		}
		else
		{
			string basisText = Missing("basis of knowledge", richText);
			if (basis > 0)
			{
				basisText = m_basisSelector.GetCurrentItem();
				basisText.ToLower();
				basisText = Val(basisText, richText);
			}
			report = string.Format("I, %1, at %2, %3 %4 committing the offense of %5.",
				officerValue, timeValue, basisText, suspectValue, crimeValue);
		}

		string narrative = "";
		if (m_narrativeInput)
			narrative = m_narrativeInput.GetValue().Trim();
		if (!narrative.IsEmpty())
			report += "\n\n" + Clean(narrative, richText);
		else if (richText)
			report += "\n\n" + Missing("Deputy's narrative", richText);

		int ticket = GetTicketInput();
		int jail = GetJailInput();
		string ticketValue = Val("$" + RL_Utils.FormatMoney(ticket, false), richText);

		if (jail > 0)
		{
			report += "\n\n" + BuildCustody(suspectValue, richText);
			report += "\n\n" + BuildOutcome(suspectValue, ticket, ticketValue, jail, richText);
		}
		else if (ticket > 0)
		{
			report += "\n\n" + string.Format("As a result of these facts, %1 was issued a %2 citation.", suspectValue, ticketValue);
		}
		else
		{
			report += "\n\n" + string.Format("As a result of these facts, %1 %2.", suspectValue, Missing("ticket amount or jail time", richText));
		}

		string licenseName = GetSelectedLicenseName();
		if (!licenseName.IsEmpty())
			report += string.Format(" %1's %2 was revoked.", suspectValue, Val(licenseName, richText));

		string assist = "";
		if (m_assistInput)
			assist = m_assistInput.GetValue().Trim();
		if (assist.IsEmpty())
			assist = "N/A";
		report += "\n\n" + string.Format("Assisting officer: %1.", Val(Clean(assist, richText), richText));

		return report;
	}

	protected string BuildCustody(string suspectValue, bool richText)
	{
		string plea = Missing("plea", richText);
		int pleaIndex = GetIndex(m_pleaSelector);
		if (pleaIndex == 1)
			plea = Val("guilty", richText);
		else if (pleaIndex == 2)
			plea = Val("not guilty", richText);

		string text = string.Format("%1 pleaded %2.", suspectValue, plea);

		switch (GetIndex(m_legalSelector))
		{
			case LEGAL_ATTORNEY:
				text += string.Format(" %1 %2, who did not arrive within 15 minutes.", suspectValue, Val("requested an attorney", richText));
				break;
			case LEGAL_JUDGE:
				text += string.Format(" %1 %2; a spot trial was declined or judges were unavailable to respond.", suspectValue, Val("requested a judge", richText));
				break;
			case LEGAL_DECLINED:
				text += string.Format(" %1 %2.", suspectValue, Val("declined legal representation", richText));
				break;
			default:
				text += " Legal representation: " + Missing("status", richText) + ".";
				break;
		}

		if (m_iMedical == 1)
			text += " Medical attention " + Val("was provided", richText) + ".";
		else if (m_iMedical == 0)
			text += " Medical attention " + Val("was not provided", richText) + ".";
		else
			text += " Medical attention: " + Missing("provided?", richText) + ".";

		return text;
	}

	protected string BuildOutcome(string suspectValue, int ticket, string ticketValue, int jail, bool richText)
	{
		string months = "months";
		if (jail == 1)
			months = "month";

		string sentence = string.Format("sentenced to %1", Val(string.Format("%1 %2", jail, months), richText));
		if (ticket > 0)
			sentence += string.Format(" with a %1 citation", ticketValue);

		switch (GetIndex(m_outcomeSelector))
		{
			case OUTCOME_GUILTY_DEFAULT:
				return string.Format("As a result of these facts, %1 was %2 and %3.", suspectValue, Val("found guilty by default", richText), sentence);
			case OUTCOME_RELEASED:
				return string.Format("As a result of these facts, %1 was %2.", suspectValue, Val("released due to emerging facts", richText));
			case OUTCOME_TRIAL_GUILTY:
				return string.Format("As a result of these facts, %1 was %2 and %3.", suspectValue, Val("taken to trial and found guilty", richText), sentence);
			case OUTCOME_TRIAL_NOT_GUILTY:
				return string.Format("As a result of these facts, %1 was %2.", suspectValue, Val("taken to trial and found not guilty", richText));
		}

		return string.Format("As a result of these facts, %1 was %2 and %3.", suspectValue, Missing("outcome", richText), sentence);
	}

	protected string Val(string value, bool richText)
	{
		if (!richText)
			return value;
		return VALUE_TAG + Clean(value, true) + TAG_CLOSE;
	}

	protected string Missing(string what, bool richText)
	{
		if (!richText)
			return "[" + what + "]";
		return MISSING_TAG + "[" + what + "]" + TAG_CLOSE;
	}

	protected string ValOrMissing(string value, string what, bool richText)
	{
		if (value.IsEmpty())
			return Missing(what, richText);
		return Val(value, richText);
	}

	// Typed text can't open rich text tags in the preview. The submitted report keeps it as written.
	protected string Clean(string value, bool richText)
	{
		if (!richText)
			return value;
		string cleaned = value;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	protected int GetIndex(SCR_ComboBoxComponent selector)
	{
		if (!selector)
			return 0;
		return selector.GetCurrentIndex();
	}

	protected int GetTicketInput()
	{
		if (!m_ticketInput)
			return 0;
		return ParseWholeNumber(m_ticketInput.GetValue());
	}

	protected int GetJailInput()
	{
		if (!m_jailInput)
			return 0;
		return ParseWholeNumber(m_jailInput.GetValue());
	}

	// 0 for an empty box or anything that isn't plain digits: ToInt throws "Wrong parameter value" on "" in 1.9,
	// and RefreshReport reads these boxes every frame, before a charge is picked.
	protected static int ParseWholeNumber(string text)
	{
		text = text.Trim();
		int length = text.Length();
		if (length == 0 || length > 9)
			return 0;
		for (int i = 0; i < length; i++)
		{
			if ("0123456789".IndexOf(text.Get(i)) == -1)
				return 0;
		}
		return text.ToInt();
	}

	protected string GetSelectedLicenseId()
	{
		if (!m_licenseSelector || !m_licenseIds)
			return "";
		int selectedIdx = m_licenseSelector.GetCurrentIndex();
		if (selectedIdx < 0 || selectedIdx >= m_licenseIds.Count())
			return "";
		return m_licenseIds[selectedIdx];
	}

	protected string GetSelectedLicenseName()
	{
		if (GetSelectedLicenseId().IsEmpty())
			return "";
		return m_licenseSelector.GetCurrentItem();
	}

	protected string GetGameTimeText()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world)
			return "";

		TimeAndWeatherManagerEntity timeMgr = world.GetTimeAndWeatherManager();
		if (!timeMgr)
			return "";

		float timeOfDay = timeMgr.GetTimeOfTheDay();
		int hours = Math.Floor(timeOfDay);
		int minutes = Math.Floor((timeOfDay - hours) * 60);

		string hoursStr = hours.ToString();
		if (hours < 10) hoursStr = "0" + hoursStr;
		string minutesStr = minutes.ToString();
		if (minutes < 10) minutesStr = "0" + minutesStr;

		return hoursStr + ":" + minutesStr;
	}

	// Returns what still needs answering before the builder's report can be filed, or "" when complete.
	protected string GetMissingReportField(int jailTime)
	{
		if (GetSuspectName().IsEmpty())
			return "Enter the suspect's name.";
		if (m_timeInput && m_timeInput.GetValue().Trim().IsEmpty())
			return "Enter the incident time.";
		if (GetIndex(m_basisSelector) < 1)
			return "Select the basis of knowledge.";

		if (jailTime < 1)
			return "";

		if (GetIndex(m_pleaSelector) < 1)
			return "Select the plea.";
		if (GetIndex(m_legalSelector) < 1)
			return "Select the legal representation status.";
		if (m_iMedical < 0)
			return "Answer whether medical attention was provided.";
		if (GetIndex(m_outcomeSelector) < 1)
			return "Select the outcome.";

		return "";
	}

	void OnSubmit(SCR_InputButtonComponent w)
	{
		if (m_fSubmitCooldown > 0 || IsFieldBusy())
			return;

		if (m_suspectCharacter && m_policeCharacter && !RL_Utils.WithinDistance(m_suspectCharacter, m_policeCharacter, 3)) {
			RL_Utils.Notify("They are too they away!", "CHARGE", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!m_policeCharacter)
			return;

		int ticketInputAmount = GetTicketInput();
		int jailInputAmount = GetJailInput();

		// Same rules the server applies; checked first so the officer gets the reason before the report.
		string chargeProblem = RL_ChargeRules.Validate(m_policeCharacter, m_SelectedCrime, ticketInputAmount, jailInputAmount, "");
		if (!chargeProblem.IsEmpty())
		{
			RL_Utils.Notify(chargeProblem, "CHARGE", 5, RL_NotificationType.ERROR);
			return;
		}

		string arrestNotes;
		if (m_bEditingReport && m_reportEditInput)
		{
			arrestNotes = m_reportEditInput.GetValue().Trim();
			if (arrestNotes.IsEmpty())
			{
				RL_Utils.Notify("The arrest report is empty.", "CHARGE", 5, RL_NotificationType.ERROR);
				return;
			}
		}
		else
		{
			string missing = GetMissingReportField(jailInputAmount);
			if (!missing.IsEmpty())
			{
				RL_Utils.Notify(missing, "ARREST REPORT", 5, RL_NotificationType.ERROR);
				return;
			}
			arrestNotes = BuildReport(false);
		}

		if (arrestNotes.Length() > RL_ChargeRules.MAX_NOTES_LENGTH)
		{
			RL_Utils.Notify(string.Format("The arrest report is too long (max %1 characters).", RL_ChargeRules.MAX_NOTES_LENGTH), "ARREST REPORT", 5, RL_NotificationType.ERROR);
			return;
		}

		m_fSubmitCooldown = SUBMIT_COOLDOWN;
		RplId suspectRplId = EPF_NetworkUtils.GetRplId(m_suspectCharacter);
		m_policeCharacter.ChargePlayer(this, suspectRplId, m_SelectedCrime.GetCrimeId(), GetChargeType(), ticketInputAmount, jailInputAmount, arrestNotes, GetSelectedLicenseId(), GetSuspectName());
	}

	void SetEntities(IEntity owner, IEntity player)
	{
		m_suspectCharacter = SCR_ChimeraCharacter.Cast(owner);
		m_policeCharacter = SCR_ChimeraCharacter.Cast(player);
		SetSuspectName();
		SetSuspectPreview();
		FillLicenseSelector();
		SetOfficerName();
		m_ChargeSelector.SetOfficer(m_policeCharacter);
		RefreshReport();

		// Clipboard and writing loop while the menu is open (RL_CitationLoiter); skipped when the officer can't loiter.
		if (m_policeCharacter && m_policeCharacter == RL_Utils.GetLocalCharacter())
			RL_CitationLoiter.Start(m_policeCharacter);
	}

	// B/Esc closes an open dropdown or leaves a text field first instead of the whole menu.
	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (IsFieldBusy())
			return;

		CloseMenu();
	}

	void CloseMenu()
	{
		RL_Utils.CloseMenu(this);
	}
}
