// Charge picker shared by the arrest menu and the warrant form: search box, live results
// ("Crime - Class - MIN / MAX"), selected-crime card and a Browse Code of Laws button that opens the law
// browser in picker mode. Widget names come from Tools/UILayouts/layout_kit.charge_selector().
// The arrest menu also sets a charge type (Attempted, Conspiracy...): ranges and plea follow it, and a type chosen in the
// Code of Laws picker comes back with the crime. Warrants only store the crime id, so they stay Generic.
class RL_ChargeSelector
{
	static const int RESULT_ROWS = 4;

	protected Widget m_wRoot;
	protected SCR_EditBoxComponent m_SearchInput;
	protected ref array<SCR_ModularButtonComponent> m_aResultButtons = {};
	protected ref array<Widget> m_aResultRoots = {};
	protected ref array<TextWidget> m_aResultTexts = {};
	protected ref array<int> m_aResultIds = {};
	protected SCR_ModularButtonComponent m_BrowseButton;
	protected Widget m_wSearchResults;
	protected Widget m_wSearchEmpty;
	protected Widget m_wCrimeCard;
	protected TextWidget m_wCardTitle;
	protected TextWidget m_wCardDetails;
	protected TextWidget m_wCardNote;

	protected RL_CrimeData m_Selected;
	protected SCR_ChimeraCharacter m_Officer;
	protected bool m_bCharging = true;
	protected RL_EChargeType m_iChargeType = RL_EChargeType.GENERIC;

	// Invoked with the RL_CrimeData that was picked.
	ref ScriptInvoker m_OnSelected = new ScriptInvoker();

	void Init(notnull Widget root)
	{
		m_wRoot = root;
		m_SearchInput = SCR_EditBoxComponent.GetEditBoxComponent("SearchEditBox", root);
		if (m_SearchInput)
			m_SearchInput.m_OnChanged.Insert(OnSearchChanged);

		m_wSearchResults = root.FindAnyWidget("searchResults");
		m_wSearchEmpty = root.FindAnyWidget("searchEmpty");
		m_wCrimeCard = root.FindAnyWidget("crimeCard");
		m_wCardTitle = TextWidget.Cast(root.FindAnyWidget("crimeCardTitle"));
		m_wCardDetails = TextWidget.Cast(root.FindAnyWidget("crimeCardDetails"));
		m_wCardNote = TextWidget.Cast(root.FindAnyWidget("crimeCardNote"));

		for (int i = 0; i < RESULT_ROWS; i++)
		{
			m_aResultButtons.Insert(HookButton("ResultRow" + i));
			m_aResultRoots.Insert(root.FindAnyWidget("ResultRow" + i + "Sizer"));
			m_aResultTexts.Insert(TextWidget.Cast(root.FindAnyWidget("resultRowText" + i)));
			m_aResultIds.Insert(0);
		}
		m_BrowseButton = HookButton("BrowseLawsButton");

		ShowCard();
	}

	void Detach()
	{
		if (m_SearchInput)
			m_SearchInput.m_OnChanged.Remove(OnSearchChanged);
		foreach (SCR_ModularButtonComponent button : m_aResultButtons)
		{
			if (button)
				button.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_BrowseButton)
			m_BrowseButton.m_OnClicked.Remove(OnButtonClicked);
	}

	// Used for the "Requires a Justice" note on the card.
	void SetOfficer(SCR_ChimeraCharacter officer)
	{
		m_Officer = officer;
		ShowCard();
	}

	// Warrants are not charges, so the "you cannot charge this" note only applies when charging.
	void SetChargingContext(bool charging)
	{
		m_bCharging = charging;
		if (!charging)
			m_iChargeType = RL_EChargeType.GENERIC;
		ShowCard();
	}

	RL_CrimeData GetSelected()
	{
		return m_Selected;
	}

	// Charging only; the shown ranges and the card title follow it.
	void SetChargeType(RL_EChargeType chargeType)
	{
		if (!m_bCharging || !RL_ChargeTypes.IsValid(chargeType))
			chargeType = RL_EChargeType.GENERIC;
		m_iChargeType = chargeType;

		string query;
		if (m_SearchInput)
			query = m_SearchInput.GetValue().Trim();
		if (query.IsEmpty())
			ShowCard();
		else
			ShowResults(query);
	}

	RL_EChargeType GetChargeType()
	{
		return m_iChargeType;
	}

	SCR_EditBoxComponent GetSearchInput()
	{
		return m_SearchInput;
	}

	array<SCR_ModularButtonComponent> GetResultButtons()
	{
		return m_aResultButtons;
	}

	SCR_ModularButtonComponent GetBrowseButton()
	{
		return m_BrowseButton;
	}

	void Select(RL_CrimeData crime)
	{
		if (!crime || !crime.IsStatute())
			return;

		m_Selected = crime;
		if (m_SearchInput)
			m_SearchInput.SetValue("");
		ShowCard();
		m_OnSelected.Invoke(crime);
	}

	//------------------------------------------------------------------------------------------------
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

	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button)
			return;

		if (button == m_BrowseButton)
		{
			RL_CodeOfLawsMenu picker = RL_CodeOfLawsMenu.OpenPicker();
			if (picker)
			{
				picker.SetPickerChargeType(m_iChargeType, m_bCharging);
				picker.m_OnLawPicked.Insert(OnLawPicked);
			}
			return;
		}

		int row = m_aResultButtons.Find(button);
		if (row >= 0)
		{
			Select(RL_CrimeLaws.GetById(m_aResultIds[row]));
			// The row hides with the results; keep D-pad focus on the charge field, not the form's first field.
			if (m_SearchInput)
				GetGame().GetWorkspace().SetFocusedWidget(m_SearchInput.GetRootWidget());
		}
	}

	// chargeType is what the picker's dropdown showed; Select() then tells the menu, which reads it back.
	protected void OnLawPicked(int crimeId, int chargeType = RL_EChargeType.GENERIC)
	{
		if (m_bCharging && RL_ChargeTypes.IsValid(chargeType))
			m_iChargeType = chargeType;
		Select(RL_CrimeLaws.GetById(crimeId));
		if (m_SearchInput)
			GetGame().GetWorkspace().SetFocusedWidget(m_SearchInput.GetRootWidget());
	}

	// Typing shows up to RESULT_ROWS matches; D-pad down + A picks one.
	protected void OnSearchChanged(SCR_EditBoxComponent editBox, string text)
	{
		string query = text.Trim();
		if (query.IsEmpty())
		{
			ShowCard();
			return;
		}
		ShowResults(query);
	}

	protected void ShowResults(string query)
	{
		array<RL_CrimeData> results = RL_CrimeLaws.Search(query, RESULT_ROWS);
		for (int i = 0; i < RESULT_ROWS; i++)
		{
			bool used = i < results.Count();
			if (m_aResultRoots[i])
				m_aResultRoots[i].SetVisible(used);
			if (!used)
				continue;
			m_aResultIds[i] = results[i].GetCrimeId();
			if (m_aResultTexts[i])
				m_aResultTexts[i].SetText(RL_CrimeLaws.FormatSentenceLine(results[i], m_iChargeType));
		}

		if (m_wSearchEmpty)
			m_wSearchEmpty.SetVisible(results.IsEmpty());
		if (m_wSearchResults)
			m_wSearchResults.SetVisible(true);
		if (m_wCrimeCard)
			m_wCrimeCard.SetVisible(false);
	}

	protected void ShowCard()
	{
		if (m_wSearchResults)
			m_wSearchResults.SetVisible(false);
		if (m_wCrimeCard)
			m_wCrimeCard.SetVisible(true);

		if (!m_Selected)
		{
			SetCardText("No charge selected", "Search above or browse the Code of Laws.", "");
			return;
		}

		RL_CrimeData crime = m_Selected;
		string details = string.Format("%1  -  Fine %2", crime.GetCode(), crime.GetFineText());
		int plea = RL_ChargeTypes.GetPleaMonths(crime, m_iChargeType);
		if (plea < 0)
			details += "  -  No plea";
		else
			details += string.Format("  -  Plea %1", plea);
		details += "  -  SoL " + crime.GetStatuteOfLimitations();

		string note = crime.GetJudgeNote();
		RL_ChargePermission permission = RL_ChargeRules.GetPermission(m_Officer);
		if (m_bCharging && RL_CrimeLaws.NeedsJudge(crime) && (!permission || !permission.m_bJudgeAuthority))
			note = "Requires a Justice - you cannot charge this.";
		else if (note.IsEmpty() && !crime.GetAggravating().IsEmpty())
			note = "Aggravating: " + crime.GetAggravating();

		SetCardText(RL_CrimeLaws.FormatSentenceLine(crime, m_iChargeType, true), details, note);
	}

	protected void SetCardText(string title, string details, string note)
	{
		if (m_wCardTitle)
			m_wCardTitle.SetText(title);
		if (m_wCardDetails)
			m_wCardDetails.SetText(details);
		if (m_wCardNote)
			m_wCardNote.SetText(note);
	}
}
