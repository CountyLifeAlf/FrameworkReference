modded enum ChimeraMenuPreset
{
	RL_MdtIntelMenu
}

//! MDT Intelligence app (UI/Layouts/Police/Intel/MdtIntel.layout, Tools/UILayouts/gen_plea_intel.py), for on-duty CID,
//! Marshals and Command: the places suspects gave up in plea deals this session, newest first, with when, by which
//! officer and from which suspect. Picking one sets the HUD waypoint there. The list comes from the server on open and
//! updates live when a new place is given up (RL_IntelRegistry.GetOnClientChanged).
class RL_MdtIntelMenu : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected Widget m_wEmpty;
	protected TextWidget m_wFooterText;
	protected SCR_ModularButtonComponent m_CloseButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected ref array<SCR_ModularButtonComponent> m_aRows = {};
	//! Entry shown in each row, newest first
	protected ref array<ref RL_IntelEntry> m_aShown = {};

	//------------------------------------------------------------------------------------------------
	static RL_MdtIntelMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		if (!RL_IntelRules.CanUseIntel(RL_Utils.GetLocalCharacter()))
		{
			RL_Utils.Notify("Intelligence is for on-duty CID, Marshals and Command.", "MDT", 5, RL_NotificationType.ERROR);
			return null;
		}
		return RL_MdtIntelMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_MdtIntelMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wEmpty = m_wRoot.FindAnyWidget("intelEmpty");
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		TextWidget intro = TextWidget.Cast(m_wRoot.FindAnyWidget("intelIntro"));
		if (intro)
			intro.SetText("Places suspects gave up in plea deals since the last restart. Every deputy sees them on the map. Select one to set a waypoint.");

		ButtonWidget close = ButtonWidget.Cast(m_wRoot.FindAnyWidget("IntelCloseButton"));
		if (close)
			m_CloseButton = SCR_ModularButtonComponent.FindComponent(close);
		if (m_CloseButton)
			m_CloseButton.m_OnClicked.Insert(OnCloseClicked);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("BackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		for (int i = 0; i < RL_IntelRules.MAX_INTEL_ROWS; i++)
		{
			ButtonWidget row = ButtonWidget.Cast(m_wRoot.FindAnyWidget("IntelRow" + i));
			SCR_ModularButtonComponent button;
			if (row)
				button = SCR_ModularButtonComponent.FindComponent(row);
			if (button)
				button.m_OnClicked.Insert(OnRowClicked);
			m_aRows.Insert(button);
		}

		RL_IntelRegistry.GetOnClientChanged().Insert(Render);
		Render();

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.RequestIntelSync();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		RL_IntelRegistry.GetOnClientChanged().Remove(Render);
		if (m_CloseButton)
			m_CloseButton.m_OnClicked.Remove(OnCloseClicked);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
		foreach (SCR_ModularButtonComponent row : m_aRows)
		{
			if (row)
				row.m_OnClicked.Remove(OnRowClicked);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Render()
	{
		// Newest first
		m_aShown.Clear();
		array<ref RL_IntelEntry> entries = RL_IntelRegistry.GetClientEntries();
		array<int> order = {};
		for (int i = 0; i < entries.Count(); i++)
		{
			order.Insert(i);
		}
		while (!order.IsEmpty() && m_aShown.Count() < m_aRows.Count())
		{
			int best = 0;
			for (int j = 1; j < order.Count(); j++)
			{
				if (entries[order[j]].m_iUnixTime > entries[order[best]].m_iUnixTime)
					best = j;
			}
			m_aShown.Insert(entries[order[best]]);
			order.Remove(best);
		}

		if (m_wEmpty)
			m_wEmpty.SetVisible(m_aShown.IsEmpty());

		RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
		string gold = "<color rgba=\"242,194,48,255\">";
		string muted = "<color rgba=\"150,165,185,255\">";
		string end = "</color>";
		int now = System.GetUnixTime();
		Widget firstShown;

		for (int r = 0; r < m_aRows.Count(); r++)
		{
			Widget sizer = m_wRoot.FindAnyWidget("IntelRow" + r + "Sizer");
			bool used = r < m_aShown.Count();
			if (sizer)
				sizer.SetVisible(used);
			if (!used)
				continue;

			RL_IntelEntry entry = m_aShown[r];
			string categoryLabel = "";
			RL_MapLegendCategory category = catalog.GetCategory(catalog.FindCategory(entry.m_sCategoryId));
			if (category)
			{
				categoryLabel = category.m_sLabel;
				categoryLabel.ToUpper();
			}

			RichTextWidget title = RichTextWidget.Cast(m_wRoot.FindAnyWidget("IntelRowTitle" + r));
			if (title)
			{
				title.SetFlags(WidgetFlags.NO_LOCALIZATION);
				title.SetText(gold + entry.m_sName + end + "   " + muted + categoryLabel + end);
			}
			RichTextWidget info = RichTextWidget.Cast(m_wRoot.FindAnyWidget("IntelRowInfo" + r));
			if (info)
			{
				info.SetFlags(WidgetFlags.NO_LOCALIZATION);
				info.SetText("Revealed " + entry.m_sTime + " (" + FormatAgo(now - entry.m_iUnixTime) + ")   -   Officer " + entry.m_sOfficer
					+ "   -   From " + entry.m_sSuspect);
			}
			if (!firstShown)
				firstShown = m_wRoot.FindAnyWidget("IntelRow" + r);
		}

		LinkRows(m_aShown.Count());
		if (firstShown && !GetGame().GetInputManager().IsUsingMouseAndKeyboard())
			GetGame().GetWorkspace().SetFocusedWidget(firstShown);

		if (m_wFooterText)
		{
			if (m_aShown.IsEmpty())
				m_wFooterText.SetText("Locations show here when a suspect accepts a plea deal.");
			else
				m_wFooterText.SetText(m_aShown.Count().ToString() + " revealed this session.");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string FormatAgo(int seconds)
	{
		if (seconds < 60)
			return "just now";
		int minutes = seconds / 60;
		if (minutes < 60)
			return minutes.ToString() + " min ago";
		return (minutes / 60).ToString() + " h " + (minutes % 60).ToString() + " min ago";
	}

	//------------------------------------------------------------------------------------------------
	protected void LinkRows(int count)
	{
		for (int i = 0; i < count; i++)
		{
			Widget row = m_wRoot.FindAnyWidget("IntelRow" + i);
			if (!row)
				continue;
			if (i > 0)
				row.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.EXPLICIT, "IntelRow" + (i - 1));
			else
				row.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.STOP, "");
			if (i < count - 1)
				row.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.EXPLICIT, "IntelRow" + (i + 1));
			else
				row.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.STOP, "");
			row.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.STOP, "");
			row.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.STOP, "");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Sets the HUD waypoint on the place, like a map waypoint
	protected void OnRowClicked(SCR_ModularButtonComponent button)
	{
		int index = m_aRows.Find(button);
		if (index < 0 || index >= m_aShown.Count())
			return;
		RL_IntelEntry entry = m_aShown[index];
		vector pos = entry.m_vPos;
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud)
			hud.SetWaypointPos(pos);
		RL_Utils.Notify("Waypoint set: " + entry.m_sName + ".", "INTELLIGENCE", 4, RL_NotificationType.PRIMARY);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBack(SCR_InputButtonComponent button)
	{
		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCloseClicked(SCR_ModularButtonComponent button)
	{
		Close();
	}
}
