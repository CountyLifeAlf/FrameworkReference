//! Government Services phone app. Home: tiles for the Code of Laws reader and Request Government. Request: dropdowns
//! (what, about, when, where, how many people) plus an optional note build the message shown in a live preview;
//! Send pings every on-duty Government employee (RL_GovServicesCharacter).
//! Controller: D-pad moves focus, A opens a tile or a dropdown, Y sends, LB (the phone's own back button) goes back.
enum RL_EGovServicesView
{
	HOME,
	REQUEST
}

sealed class RL_GovServicesWidget : RL_AppBaseWidget
{
	protected static const ResourceName TILE_LAYOUT = "{79A9C5E8DCA1B10D}UI/Layouts/Phone/Apps/GovServices/GovServicesTile.layout";
	protected static const ResourceName GLYPH_LAWS = "{788CA8DD909CAEB4}UI/Textures/Phone/GovServices/glyph_laws.edds";
	protected static const ResourceName GLYPH_REQUEST = "{89FA95C3A21CA114}UI/Textures/Phone/GovServices/glyph_request.edds";
	protected static const int ACTION_CODE_OF_LAWS = 0;
	protected static const int ACTION_REQUEST = 1;
	protected static const int NOTICE_CLEAR_MS = 6000;

	protected RL_EGovServicesView m_eView = RL_EGovServicesView.HOME;
	protected bool m_bSending;

	protected TextWidget m_wTitle;
	protected TextWidget m_wTitleRight;
	protected ImageWidget m_wAccent;
	protected TextWidget m_wNotice;
	protected Widget m_wHomeView;
	protected Widget m_wRequestView;
	protected TextWidget m_wPreview;
	protected TextWidget m_wStatus;

	protected ref array<RL_GovServicesTileComponent> m_aTiles = {};
	protected ref array<SCR_ComboBoxComponent> m_aCombos = {};
	protected SCR_ComboBoxComponent m_TypeBox;
	protected SCR_ComboBoxComponent m_AboutBox;
	protected SCR_ComboBoxComponent m_WhenBox;
	protected SCR_ComboBoxComponent m_WhereBox;
	protected SCR_ComboBoxComponent m_PeopleBox;
	protected SCR_EditBoxComponent m_NoteBox;

	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_SendButton;
	protected SCR_InputButtonComponent m_BackHint;

	//------------------------------------------------------------------------------------------------
	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		if (!m_wRoot) return;

		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("viewTitle"));
		m_wTitleRight = TextWidget.Cast(m_wRoot.FindAnyWidget("viewCount"));
		m_wAccent = ImageWidget.Cast(m_wRoot.FindAnyWidget("accentLine"));
		m_wNotice = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeText"));
		m_wHomeView = m_wRoot.FindAnyWidget("homeView");
		m_wRequestView = m_wRoot.FindAnyWidget("requestView");
		m_wPreview = TextWidget.Cast(m_wRoot.FindAnyWidget("previewText"));
		m_wStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("requestStatus"));
		if (m_wPreview) m_wPreview.SetFlags(WidgetFlags.NO_LOCALIZATION);

		m_TypeBox = InitCombo("TypeBox", RL_GovServicesRules.GetTypes());
		m_AboutBox = InitCombo("AboutBox", RL_GovServicesRules.GetAbout());
		m_WhenBox = InitCombo("WhenBox", RL_GovServicesRules.GetWhen());
		m_WhereBox = InitCombo("WhereBox", RL_GovServicesRules.GetWhere());
		m_PeopleBox = InitCombo("PeopleBox", RL_GovServicesRules.GetPeople());

		Widget noteWidget = m_wRoot.FindAnyWidget("NoteBox");
		if (noteWidget) m_NoteBox = SCR_EditBoxComponent.Cast(noteWidget.FindHandler(SCR_EditBoxComponent));
		if (m_NoteBox)
		{
			m_NoteBox.SetPlaceholderText("Optional, e.g. selling my Charger to Sam");
			m_NoteBox.m_OnTextChange.Insert(OnNoteChanged);
		}

		m_SelectHint = SCR_InputButtonComponent.GetInputButtonComponent("SelectHint", m_wRoot);
		m_SendButton = SCR_InputButtonComponent.GetInputButtonComponent("SendButton", m_wRoot);
		if (m_SendButton) m_SendButton.m_OnActivated.Insert(OnSend);
		m_BackHint = SCR_InputButtonComponent.GetInputButtonComponent("BackHint", m_wRoot);
		if (m_BackHint) m_BackHint.m_OnActivated.Insert(OnBackHint);
		// Footer keys are pressed with their buttons; keep the D-pad on tiles and fields.
		array<SCR_InputButtonComponent> footerButtons = {m_SelectHint, m_SendButton, m_BackHint};
		foreach (SCR_InputButtonComponent footerButton : footerButtons)
		{
			if (!footerButton) continue;
			Widget footerRoot = footerButton.GetRootWidget();
			if (footerRoot) footerRoot.SetFlags(WidgetFlags.NOFOCUS);
		}

		BuildTiles();
		LinkNavigation();

		if (m_character)
		{
			m_character.SetGovServicesAppOpen(true);
			m_character.GetOnGovServicesNotice().Insert(OnNotice);
		}
		ShowHome();
	}

	//------------------------------------------------------------------------------------------------
	//! On-duty Government employees: the event manager's replicated count, like the Emergency app's police / EMS counts.
	protected int GetOnlineCount()
	{
		return RL_GovServicesRules.GetOnlineCount();
	}

	//------------------------------------------------------------------------------------------------
	//! "3 on duty" / "No one on duty" on the right of the header.
	protected void UpdateHeaderCount()
	{
		if (!m_wTitleRight) return;
		int count = GetOnlineCount();
		if (count <= 0)
		{
			m_wTitleRight.SetText("No one on duty");
			m_wTitleRight.SetColor(Color.FromSRGBA(255, 120, 110, 255));
		}
		else
		{
			m_wTitleRight.SetText(count.ToString() + " on duty");
			m_wTitleRight.SetColor(Color.FromSRGBA(120, 230, 140, 255));
		}
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);

		foreach (SCR_ComboBoxComponent combo : m_aCombos)
		{
			if (combo) combo.m_OnChanged.Remove(OnComboChanged);
		}
		if (m_NoteBox) m_NoteBox.m_OnTextChange.Remove(OnNoteChanged);
		if (m_SendButton) m_SendButton.m_OnActivated.Remove(OnSend);
		if (m_BackHint) m_BackHint.m_OnActivated.Remove(OnBackHint);
		if (m_character)
		{
			m_character.SetGovServicesAppOpen(false);
			m_character.GetOnGovServicesNotice().Remove(OnNotice);
		}
		GetGame().GetCallqueue().Remove(ClearNotice);
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ComboBoxComponent InitCombo(string name, notnull array<string> items)
	{
		SCR_ComboBoxComponent combo = SCR_ComboBoxComponent.GetComboBoxComponent(name, m_wRoot);
		if (!combo) return null;
		combo.ClearAll();
		foreach (string item : items)
			combo.AddItem(item);
		combo.SetCurrentItem(0);
		combo.m_OnChanged.Insert(OnComboChanged);
		m_aCombos.Insert(combo);
		return combo;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildTiles()
	{
		Widget list = m_wRoot.FindAnyWidget("tileList");
		if (!list) return;
		CreateTile(list, ACTION_REQUEST, "Request Government", "Mediator, judge, prosecutor, defender, notary...", GLYPH_REQUEST, Color.FromSRGBA(59, 130, 246, 255));
		CreateTile(list, ACTION_CODE_OF_LAWS, "Code of Laws", "Every law, charge and sentence in the city", GLYPH_LAWS, Color.FromSRGBA(250, 204, 70, 255));
	}

	//------------------------------------------------------------------------------------------------
	//! Explicit D-pad up/down through the tiles and through the form fields; the edges stop.
	protected void LinkNavigation()
	{
		array<Widget> tiles = {};
		foreach (RL_GovServicesTileComponent tile : m_aTiles)
		{
			if (tile) tiles.Insert(tile.GetRootWidget());
		}
		RL_MarketplaceVisuals.LinkGrid(tiles, 1, "govTile");

		array<Widget> fields = {};
		foreach (SCR_ComboBoxComponent combo : m_aCombos)
		{
			if (combo) fields.Insert(combo.GetRootWidget());
		}
		if (m_NoteBox) fields.Insert(m_NoteBox.GetRootWidget());
		RL_MarketplaceVisuals.LinkGrid(fields, 1, "");
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateTile(notnull Widget list, int action, string name, string detail, ResourceName glyph, Color color)
	{
		Widget w = GetGame().GetWorkspace().CreateWidgets(TILE_LAYOUT, list);
		if (!w)
		{
			Print("[RL_GovServicesWidget] Tile layout did not load: " + TILE_LAYOUT, LogLevel.ERROR);
			return;
		}
		RL_GovServicesTileComponent tile = RL_GovServicesTileComponent.Cast(w.FindHandler(RL_GovServicesTileComponent));
		if (!tile)
		{
			w.RemoveFromHierarchy();
			return;
		}
		tile.Init(this, action, name, detail, glyph, color);
		m_aTiles.Insert(tile);
	}

	//------------------------------------------------------------------------------------------------
	void OnTileClicked(int action)
	{
		if (action == ACTION_CODE_OF_LAWS)
		{
			// Full-screen reader, as the old Code of Laws app opened it
			if (m_phoneMenu) m_phoneMenu.CloseMenu();
			RL_CodeOfLawsMenu.OpenReader();
			return;
		}
		ShowRequest();
	}

	//------------------------------------------------------------------------------------------------
	// Views
	//------------------------------------------------------------------------------------------------
	protected void ShowHome()
	{
		m_eView = RL_EGovServicesView.HOME;
		if (m_wHomeView) m_wHomeView.SetVisible(true);
		if (m_wRequestView) m_wRequestView.SetVisible(false);
		SetHeader("SERVICES", Color.FromSRGBA(250, 204, 70, 255));
		UpdateFooter();
		if (!m_aTiles.IsEmpty() && m_aTiles[0]) FocusWidget(m_aTiles[0].GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowRequest()
	{
		m_eView = RL_EGovServicesView.REQUEST;
		m_bSending = false;
		if (m_wHomeView) m_wHomeView.SetVisible(false);
		if (m_wRequestView) m_wRequestView.SetVisible(true);
		SetHeader("REQUEST GOVERNMENT", Color.FromSRGBA(59, 130, 246, 255));
		UpdatePreview();
		UpdateFooter();
		if (m_TypeBox) FocusWidget(m_TypeBox.GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	//! The right side of the header always shows the on-duty count.
	protected void SetHeader(string title, Color accent)
	{
		if (m_wTitle) m_wTitle.SetText(title);
		if (m_wAccent) m_wAccent.SetColor(accent);
		UpdateHeaderCount();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateFooter()
	{
		bool request = m_eView == RL_EGovServicesView.REQUEST;
		SetFooterButton(m_SelectHint, true, "Open");
		if (request) SetFooterButton(m_SelectHint, true, "Choose");
		SetFooterButton(m_SendButton, request, "Send request");
		SetFooterButton(m_BackHint, true, "Back");
	}

	//------------------------------------------------------------------------------------------------
	protected void SetFooterButton(SCR_InputButtonComponent button, bool visible, string label)
	{
		if (!button) return;
		Widget root = button.GetRootWidget();
		if (root) root.SetVisible(visible);
		if (visible) button.SetLabel(label);
	}

	//------------------------------------------------------------------------------------------------
	protected void FocusWidget(Widget w)
	{
		if (w) GetGame().GetWorkspace().SetFocusedWidget(w);
	}

	//------------------------------------------------------------------------------------------------
	//! A dropdown open or the note being typed: the footer keys belong to it.
	protected bool IsBusy()
	{
		foreach (SCR_ComboBoxComponent combo : m_aCombos)
		{
			if (combo && combo.IsOpened()) return true;
		}
		return m_NoteBox && m_NoteBox.IsInWriteMode();
	}

	//------------------------------------------------------------------------------------------------
	//! The phone's back button (LB / Q) leaves the request form before leaving the app.
	override void OnBack()
	{
		if (IsBusy()) return;
		if (m_eView == RL_EGovServicesView.REQUEST)
		{
			ShowHome();
			return;
		}
		super.OnBack();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBackHint(SCR_InputButtonComponent button)
	{
		// The phone's own back button already reacts to the key; this handles a mouse click on the hint.
		if (GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.MOUSE) return;
		OnBack();
	}

	//------------------------------------------------------------------------------------------------
	// Request form
	//------------------------------------------------------------------------------------------------
	protected int GetIndex(SCR_ComboBoxComponent combo)
	{
		if (!combo) return 0;
		return combo.GetCurrentIndex();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetNote()
	{
		if (!m_NoteBox) return string.Empty;
		return m_NoteBox.GetValue();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnComboChanged(SCR_ComboBoxComponent combo, int index)
	{
		UpdatePreview();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnNoteChanged(string text)
	{
		UpdatePreview();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetProblem()
	{
		return RL_GovServicesRules.GetProblem(GetIndex(m_TypeBox), GetIndex(m_AboutBox), GetIndex(m_WhenBox), GetIndex(m_WhereBox), GetIndex(m_PeopleBox), GetNote());
	}

	//------------------------------------------------------------------------------------------------
	//! The message as government employees will read it, rebuilt on every change.
	protected void UpdatePreview()
	{
		if (m_wPreview && m_character)
		{
			string message = RL_GovServicesRules.BuildMessage(GetIndex(m_TypeBox), GetIndex(m_AboutBox), GetIndex(m_WhenBox), GetIndex(m_WhereBox), GetIndex(m_PeopleBox), GetNote(), m_character.GetCharacterName(), m_character.GetCharacterId());
			m_wPreview.SetText(message);
		}
		if (!m_wStatus) return;

		if (m_bSending)
		{
			m_wStatus.SetText("Sending...");
			m_wStatus.SetColor(Color.FromSRGBA(200, 210, 225, 255));
			return;
		}
		string problem = GetProblem();
		if (problem.IsEmpty() && GetOnlineCount() == 0)
		{
			m_wStatus.SetText("No government employees are on duty right now. You can still send it; it waits up to 30 minutes.");
			m_wStatus.SetColor(Color.FromSRGBA(250, 204, 70, 255));
		}
		else if (problem.IsEmpty())
		{
			m_wStatus.SetText("Ready. Press Send request to ping government staff.");
			m_wStatus.SetColor(Color.FromSRGBA(120, 230, 140, 255));
		}
		else
		{
			m_wStatus.SetText(problem);
			m_wStatus.SetColor(Color.FromSRGBA(255, 160, 120, 255));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Y / F on the form.
	protected void OnSend(SCR_InputButtonComponent button)
	{
		if (m_eView != RL_EGovServicesView.REQUEST || m_bSending || IsBusy() || !m_character) return;

		string problem = GetProblem();
		if (!problem.IsEmpty())
		{
			ShowNotice(false, problem);
			UpdatePreview();
			return;
		}

		m_bSending = true;
		UpdatePreview();
		string note = RL_MarketplaceRules.Clean(GetNote(), RL_GovServicesRules.MAX_NOTE);
		m_character.RequestGovService(GetIndex(m_TypeBox), GetIndex(m_AboutBox), GetIndex(m_WhenBox), GetIndex(m_WhereBox), GetIndex(m_PeopleBox), note);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnNotice(bool ok, string message)
	{
		m_bSending = false;
		ShowNotice(ok, message);
		if (!ok)
		{
			UpdatePreview();
			return;
		}

		// Sent: clear the form and go home, where the notice stays visible
		foreach (SCR_ComboBoxComponent combo : m_aCombos)
		{
			if (combo) combo.SetCurrentItem(0);
		}
		if (m_NoteBox) m_NoteBox.SetValue("");
		ShowHome();
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowNotice(bool ok, string message)
	{
		if (!m_wNotice) return;
		m_wNotice.SetText(message);
		if (ok)
			m_wNotice.SetColor(Color.FromSRGBA(120, 230, 140, 255));
		else
			m_wNotice.SetColor(Color.FromSRGBA(255, 120, 110, 255));
		m_wNotice.SetVisible(true);
		GetGame().GetCallqueue().Remove(ClearNotice);
		GetGame().GetCallqueue().CallLater(ClearNotice, NOTICE_CLEAR_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearNotice()
	{
		if (m_wNotice) m_wNotice.SetVisible(false);
	}
}
