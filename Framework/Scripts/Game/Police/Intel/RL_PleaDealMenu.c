modded enum ChimeraMenuPreset
{
	RL_PleaDealMenu
}

//! The restrained suspect's plea deal offer (UI/Layouts/Police/Intel/PleaDeal.layout, Tools/UILayouts/gen_plea_intel.py).
//! Page 1 shows the terms: accepting is a guilty plea and is recorded. Accept opens page 2, the hidden illegal places
//! the server listed; picking one sends it and closes. Decline, Esc, B, the X and any other close decline the deal;
//! the server also expires unanswered offers (RL_IntelRules.OFFER_SECONDS).
class RL_PleaDealMenu : ChimeraMenuBase
{
	//! Accept is ignored this long after the offer appears, so a key held from before can't accept it unseen
	protected static const float ACCEPT_GRACE = 1.0;

	protected static RL_PleaDealMenu s_Open;

	// An offer that arrived while another menu was open waits here until no menu is open (Blake): the timer keeps running
	protected static string s_sQueuedOfficer;
	protected static ref array<string> s_aQueuedKeys;
	protected static ref array<string> s_aQueuedNames;
	protected static ref array<string> s_aQueuedCategories;
	protected static float s_fQueuedExpiresAt;	// System.GetTickCount() seconds

	protected Widget m_wRoot;
	protected Widget m_wTermsPage;
	protected Widget m_wPickPage;
	protected Widget m_wAcceptSizer;
	protected TextWidget m_wOfferFrom;
	protected RichTextWidget m_wTermsBody;
	protected TextWidget m_wFooterText;
	protected TextWidget m_wExpiry;
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_AcceptButton;
	protected SCR_InputButtonComponent m_DeclineButton;
	protected ref array<SCR_ModularButtonComponent> m_aRows = {};
	protected ref array<string> m_aKeys = {};

	protected float m_fRemaining;
	protected float m_fGrace;
	protected int m_iShownSeconds = -1;
	protected bool m_bPicking;
	protected bool m_bAnswered;

	//------------------------------------------------------------------------------------------------
	//! Suspect client (RpcDo_PleaOffer)
	static void ShowOffer(string officerName, array<string> keys, array<string> names, array<string> categoryIds, int expiresInSeconds)
	{
		if (!s_Open && GetGame().GetMenuManager().IsAnyMenuOpen())
		{
			s_sQueuedOfficer = officerName;
			// Copies: the RPC's arrays aren't ours to keep
			s_aQueuedKeys = {};
			s_aQueuedKeys.Copy(keys);
			s_aQueuedNames = {};
			s_aQueuedNames.Copy(names);
			s_aQueuedCategories = {};
			s_aQueuedCategories.Copy(categoryIds);
			s_fQueuedExpiresAt = System.GetTickCount() / 1000.0 + expiresInSeconds;
			GetGame().GetCallqueue().Remove(TryShowQueued);
			GetGame().GetCallqueue().CallLater(TryShowQueued, 500, true);
			return;
		}
		OpenOffer(officerName, keys, names, categoryIds, expiresInSeconds);
	}

	//------------------------------------------------------------------------------------------------
	protected static void TryShowQueued()
	{
		float remaining = s_fQueuedExpiresAt - System.GetTickCount() / 1000.0;
		if (remaining <= 1 || !s_aQueuedKeys)
		{
			// Expired while waiting; the server expires it too
			GetGame().GetCallqueue().Remove(TryShowQueued);
			s_aQueuedKeys = null;
			return;
		}
		if (GetGame().GetMenuManager().IsAnyMenuOpen())
			return;

		GetGame().GetCallqueue().Remove(TryShowQueued);
		array<string> keys = s_aQueuedKeys;
		s_aQueuedKeys = null;
		OpenOffer(s_sQueuedOfficer, keys, s_aQueuedNames, s_aQueuedCategories, (int)remaining);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OpenOffer(string officerName, array<string> keys, array<string> names, array<string> categoryIds, int expiresInSeconds)
	{
		RL_PleaDealMenu menu = s_Open;
		if (!menu)
			menu = RL_PleaDealMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_PleaDealMenu));
		if (menu)
			menu.SetOffer(officerName, keys, names, categoryIds, expiresInSeconds);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		s_Open = this;
		m_wRoot = GetRootWidget();
		m_wTermsPage = m_wRoot.FindAnyWidget("termsPage");
		m_wPickPage = m_wRoot.FindAnyWidget("pickPage");
		m_wAcceptSizer = m_wRoot.FindAnyWidget("acceptSizer");
		m_wOfferFrom = TextWidget.Cast(m_wRoot.FindAnyWidget("offerFrom"));
		m_wTermsBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("termsBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wExpiry = TextWidget.Cast(m_wRoot.FindAnyWidget("headerTagline"));
		SetText(TextWidget.Cast(m_wRoot.FindAnyWidget("headerMotto")), "OFFERED IN CUSTODY");

		ButtonWidget close = ButtonWidget.Cast(m_wRoot.FindAnyWidget("PleaCloseButton"));
		if (close)
			m_CloseButton = SCR_ModularButtonComponent.FindComponent(close);
		if (m_CloseButton)
			m_CloseButton.m_OnClicked.Insert(OnCloseClicked);
		m_AcceptButton = RL_CoolButtonComponent.FindInputButton("AcceptRoot", m_wRoot);
		if (m_AcceptButton)
			m_AcceptButton.m_OnActivated.Insert(OnAccept);
		m_DeclineButton = RL_CoolButtonComponent.FindInputButton("DeclineRoot", m_wRoot);
		if (m_DeclineButton)
			m_DeclineButton.m_OnActivated.Insert(OnDecline);

		for (int i = 0; i < RL_IntelRules.MAX_PLACE_ROWS; i++)
		{
			ButtonWidget row = ButtonWidget.Cast(m_wRoot.FindAnyWidget("PlaceRow" + i));
			SCR_ModularButtonComponent button;
			if (row)
				button = SCR_ModularButtonComponent.FindComponent(row);
			if (button)
				button.m_OnClicked.Insert(OnPlaceClicked);
			m_aRows.Insert(button);
		}

		SetText(m_wFooterText, "Read the terms before you accept.");
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		if (m_CloseButton)
			m_CloseButton.m_OnClicked.Remove(OnCloseClicked);
		if (m_AcceptButton)
			m_AcceptButton.m_OnActivated.Remove(OnAccept);
		if (m_DeclineButton)
			m_DeclineButton.m_OnActivated.Remove(OnDecline);
		foreach (SCR_ModularButtonComponent row : m_aRows)
		{
			if (row)
				row.m_OnClicked.Remove(OnPlaceClicked);
		}

		// Closed any other way (another menu, death): decline, so the officer gets an answer
		if (!m_bAnswered)
			Answer(false, "");
		if (s_Open == this)
			s_Open = null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fGrace > 0)
			m_fGrace -= tDelta;
		if (m_bAnswered)
			return;

		m_fRemaining -= tDelta;
		if (m_fRemaining <= 0)
		{
			// The server expires it too; nothing to send
			m_bAnswered = true;
			Close();
			return;
		}
		UpdateExpiry();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetOffer(string officerName, array<string> keys, array<string> names, array<string> categoryIds, int expiresInSeconds)
	{
		m_fRemaining = expiresInSeconds;
		m_fGrace = ACCEPT_GRACE;
		m_bAnswered = false;
		m_iShownSeconds = -1;
		ShowPickPage(false);

		SetText(m_wOfferFrom, "Offered by " + officerName);
		string red = "<color rgba=\"255,110,100,255\">";
		string end = "</color>";
		string terms = red + "By accepting you plead GUILTY" + end + " to the charges against you.\n\n";
		terms += "In return you tell the investigators where one illegal operation is: a drug field or lab, a dealer, a chop shop or a capture point. ";
		terms += "Every deputy sees that place on their map right away.\n\n";
		terms += "The deal is recorded with your name, the officer's name and the time. Any reduction is decided later, when your case is processed; nothing changes now.\n\n";
		terms += "Declining has no effect on your charges.";
		if (m_wTermsBody)
			m_wTermsBody.SetText(terms);

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		m_aKeys.Clear();
		int count = Math.Min(keys.Count(), m_aRows.Count());
		for (int i = 0; i < m_aRows.Count(); i++)
		{
			Widget sizer = m_wRoot.FindAnyWidget("PlaceRow" + i + "Sizer");
			bool used = i < count && i < names.Count() && i < categoryIds.Count();
			if (sizer)
				sizer.SetVisible(used);
			if (!used)
				continue;

			m_aKeys.Insert(keys[i]);
			string label = names[i];
			RL_MapLegendCategory category = catalog.GetCategory(catalog.FindCategory(categoryIds[i]));
			if (category)
				label += "   -   " + category.m_sLabel;
			TextWidget text = TextWidget.Cast(m_wRoot.FindAnyWidget("PlaceRowText" + i));
			if (text)
			{
				text.SetFlags(WidgetFlags.NO_LOCALIZATION);
				text.SetText(label);
			}
		}
		LinkRows(count);
		UpdateExpiry();
	}

	//------------------------------------------------------------------------------------------------
	//! Explicit D-pad links down the list, stopping at both ends
	protected void LinkRows(int count)
	{
		for (int i = 0; i < count; i++)
		{
			Widget row = m_wRoot.FindAnyWidget("PlaceRow" + i);
			if (!row)
				continue;
			if (i > 0)
				row.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.EXPLICIT, "PlaceRow" + (i - 1));
			else
				row.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.STOP, "");
			if (i < count - 1)
				row.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.EXPLICIT, "PlaceRow" + (i + 1));
			else
				row.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.STOP, "");
			row.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.STOP, "");
			row.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.STOP, "");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowPickPage(bool picking)
	{
		m_bPicking = picking;
		if (m_wTermsPage)
			m_wTermsPage.SetVisible(!picking);
		if (m_wPickPage)
			m_wPickPage.SetVisible(picking);
		// Its key (A) would fire on the list too
		if (m_wAcceptSizer)
			m_wAcceptSizer.SetVisible(!picking);

		if (picking)
		{
			SetText(m_wFooterText, "Pick one location. Declining now cancels the deal.");
			Widget first = m_wRoot.FindAnyWidget("PlaceRow0");
			if (first)
				GetGame().GetWorkspace().SetFocusedWidget(first);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateExpiry()
	{
		int seconds = Math.Ceil(m_fRemaining);
		if (seconds == m_iShownSeconds)
			return;
		m_iShownSeconds = seconds;
		SetText(m_wExpiry, "EXPIRES IN " + seconds + " S");
	}

	//------------------------------------------------------------------------------------------------
	protected void Answer(bool accept, string key)
	{
		if (m_bAnswered)
			return;
		m_bAnswered = true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.RespondPleaDeal(accept, key);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAccept(SCR_InputButtonComponent button)
	{
		if (m_bAnswered || m_bPicking || m_fGrace > 0)
			return;
		ShowPickPage(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPlaceClicked(SCR_ModularButtonComponent button)
	{
		if (m_bAnswered || !m_bPicking)
			return;
		int index = m_aRows.Find(button);
		if (index < 0 || index >= m_aKeys.Count())
			return;
		Answer(true, m_aKeys[index]);
		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnDecline(SCR_InputButtonComponent button)
	{
		if (m_bAnswered)
			return;
		Answer(false, "");
		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCloseClicked(SCR_ModularButtonComponent button)
	{
		OnDecline(null);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetText(TextWidget widget, string text)
	{
		if (widget)
			widget.SetText(text);
	}
}
