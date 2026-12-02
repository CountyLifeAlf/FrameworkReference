// Dispatch screen for police, EMS and DPW (opened from the phone). Left: this job's active calls, new ones first;
// right: the selected call. X responds / cancels, the map button shows the call, hold Y resolves.
// The server checks the job and uses the caller as responder (RL_DispatchCharacter).
class RL_DispatchMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 40;
	protected static const float REFRESH_SECONDS = 15;
	protected static const float ACTION_COOLDOWN = 1.5;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const int PHONE_CLOSE_DELAY_MS = 100;
	protected static const int MAP_OPEN_DELAY_MS = 200;
	protected static const int MAP_RETRY_DELAY_MS = 100;
	protected static const int MAP_MAX_RETRIES = 10;
	protected static const float MAP_DEFAULT_ZOOM = 0.75;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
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
	protected ref array<ref RL_DispatchData> m_aCalls = {};
	protected int m_iRowCount;
	protected int m_iFocusedRow = -1;
	protected int m_iSelectedCallId;

	protected SCR_InputButtonComponent m_RespondButton;
	protected SCR_InputButtonComponent m_MapButton;
	protected SCR_InputButtonComponent m_ResolveButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	protected string m_sJobType;
	protected float m_fRefreshTimer;
	protected float m_fActionCooldown;
	protected Widget m_wLastFocused;
	protected int m_iLastHintKey = -1;

	// callId: select that call once the list arrives (MDT rail rows); 0 = newest call.
	static RL_DispatchMenu Open(int callId = 0)
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		RL_DispatchMenu menu = RL_DispatchMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_DispatchMenu));
		if (menu && callId > 0)
			menu.m_iSelectedCallId = callId;
		return menu;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wCount = TextWidget.Cast(m_wRoot.FindAnyWidget("callCount"));
		m_wEmpty = TextWidget.Cast(m_wRoot.FindAnyWidget("callEmpty"));
		m_wDetailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailTitle"));
		m_wDetailSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailSubtitle"));
		m_wDetailBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("detailBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wListScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("callScroll"));
		m_wDetailScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("detailScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("CallRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("CallRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("callRowText" + i)));
		}
		m_CloseButton = HookButton("DispatchCloseButton");

		m_RespondButton = SCR_InputButtonComponent.GetInputButtonComponent("RespondButton", m_wRoot);
		if (m_RespondButton)
			m_RespondButton.m_OnActivated.Insert(OnRespond);
		m_MapButton = SCR_InputButtonComponent.GetInputButtonComponent("MapButton", m_wRoot);
		if (m_MapButton)
			m_MapButton.m_OnActivated.Insert(OnMap);
		m_ResolveButton = RL_CoolButtonComponent.FindInputButton("ResolveRoot", m_wRoot);
		if (m_ResolveButton)
			m_ResolveButton.m_OnActivated.Insert(OnResolve);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("DispatchBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		SetJobHeader();
		SetDetail("No call selected", "", MUTED + "Active calls appear on the left." + END);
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
		if (m_RespondButton)
			m_RespondButton.m_OnActivated.Remove(OnRespond);
		if (m_MapButton)
			m_MapButton.m_OnActivated.Remove(OnMap);
		if (m_ResolveButton)
			m_ResolveButton.m_OnActivated.Remove(OnResolve);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (m_fActionCooldown > 0)
			m_fActionCooldown -= tDelta;

		m_fRefreshTimer += tDelta;
		if (m_fRefreshTimer >= REFRESH_SECONDS)
			Reload();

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

	protected void SetJobHeader()
	{
		m_sJobType = RL_DispatchService.GetDispatchType(RL_Utils.GetLocalCharacter());

		// Department badge in place of the DPS seal: the same art Chatter-Bait uses for department posts.
		string title = "DISPATCH";
		string subtitle = "LAKESIDE VALLEY DEPARTMENT OF PUBLIC SAFETY";
		RL_EDepartmentBadge badge = RL_EDepartmentBadge.NONE;
		if (m_sJobType == "police")
		{
			title = "LVSO / DISPATCH";
			badge = RL_EDepartmentBadge.LVSO;
		}
		else if (m_sJobType == "ems")
		{
			title = "LVFR / DISPATCH";
			badge = RL_EDepartmentBadge.LVFR;
		}
		else if (m_sJobType == "dpw")
		{
			title = "DPW / DISPATCH";
			subtitle = "LAKESIDE VALLEY DEPARTMENT OF PUBLIC WORKS";
			badge = RL_EDepartmentBadge.DPW;
		}
		else if (m_sJobType == RL_GovServicesRules.DISPATCH_TYPE)
		{
			title = "GOV / REQUESTS";
			subtitle = "LAKESIDE VALLEY GOVERNMENT SERVICES";
			badge = RL_EDepartmentBadge.GOVERNMENT;
		}

		ResourceName badgeTexture = RL_CityFeedVisuals.GetDepartmentTexture(badge);
		ImageWidget seal = ImageWidget.Cast(m_wRoot.FindAnyWidget("seal"));
		if (seal && !badgeTexture.IsEmpty())
			seal.LoadImageTexture(0, badgeTexture);

		TextWidget titleWidget = TextWidget.Cast(m_wRoot.FindAnyWidget("headerTitle"));
		if (titleWidget)
			titleWidget.SetText(title);
		TextWidget subtitleWidget = TextWidget.Cast(m_wRoot.FindAnyWidget("headerSubtitle"));
		if (subtitleWidget)
			subtitleWidget.SetText(subtitle);
	}

	//------------------------------------------------------------------------------------------------
	// Data
	//------------------------------------------------------------------------------------------------
	protected void Reload()
	{
		m_fRefreshTimer = 0;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.RequestDispatches(this);
	}

	void FillCalls(bool success, array<ref RL_DispatchData> calls)
	{
		m_aCalls.Clear();
		if (success && calls)
		{
			foreach (RL_DispatchData call : calls)
			{
				if (call && call.GetType() == m_sJobType)
					m_aCalls.Insert(call);
			}
		}
		SortCalls();

		m_iRowCount = Math.Min(m_aCalls.Count(), ROW_POOL);
		int keepRow = -1;
		for (int i = 0; i < ROW_POOL; i++)
		{
			bool used = i < m_iRowCount;
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(used);
			if (!used)
				continue;
			if (m_aRowTexts[i])
				m_aRowTexts[i].SetText(RowText(m_aCalls[i]));
			if (m_aCalls[i].GetId() == m_iSelectedCallId)
				keepRow = i;
		}

		if (m_wCount)
			m_wCount.SetText(string.Format("%1 active", m_aCalls.Count()));
		if (m_wEmpty)
		{
			if (!success)
				m_wEmpty.SetText("Could not load calls.");
			else
				m_wEmpty.SetText("No active calls.");
			m_wEmpty.SetVisible(m_iRowCount == 0);
		}

		if (m_iRowCount == 0)
		{
			m_iFocusedRow = -1;
			m_iSelectedCallId = 0;
			SetDetail("No call selected", "", MUTED + "Active calls appear on the left." + END);
			return;
		}

		// Keep the same call selected across refreshes; first open lands on the newest call.
		bool firstFill = m_iFocusedRow < 0;
		if (keepRow < 0)
			keepRow = 0;
		ShowDetail(keepRow);
		if (firstFill)
			FocusRow(keepRow);
	}

	// New calls first, then calls someone is responding to; newest first within each.
	protected void SortCalls()
	{
		int count = m_aCalls.Count();
		for (int i = 0; i < count - 1; i++)
		{
			for (int j = 0; j < count - i - 1; j++)
			{
				RL_DispatchData a = m_aCalls[j];
				RL_DispatchData b = m_aCalls[j + 1];
				bool swap = (a.IsResponding() && b.IsActive()) || (a.GetStatus() == b.GetStatus() && a.GetId() < b.GetId());
				if (swap)
				{
					m_aCalls[j] = b;
					m_aCalls[j + 1] = a;
				}
			}
		}
	}

	void OnDispatchResult(bool success, RL_EDispatchAction action)
	{
		if (success)
		{
			if (action == RL_EDispatchAction.RESPOND)
				SetWaypointToSelected();
			else
				ClearWaypoint();
		}
		Reload();
	}

	//------------------------------------------------------------------------------------------------
	// List / detail
	//------------------------------------------------------------------------------------------------
	protected static string StatusText(RL_DispatchData call)
	{
		if (call.IsResponding())
			return "RESPONDING";
		if (call.IsActive())
			return "NEW";
		string status = call.GetStatus();
		status.ToUpper();
		return status;
	}

	protected static string CallerText(RL_DispatchData call)
	{
		string caller = call.GetCallerName();
		if (caller.IsEmpty())
			return "Unknown";
		return caller;
	}

	protected static string RowText(RL_DispatchData call)
	{
		string line = string.Format("%1  -  %2 - %3", StatusText(call), call.GetCategory(), call.GetTitle());
		string second = string.Format("Caller: %1  -  %2", CallerText(call), call.GetTimeAgo());
		if (call.IsResponding())
			second += "  -  " + call.GetResponderName();
		return line + "\n" + second;
	}

	protected RL_DispatchData GetSelected()
	{
		if (m_iFocusedRow < 0 || m_iFocusedRow >= m_iRowCount)
			return null;
		return m_aCalls[m_iFocusedRow];
	}

	protected bool IsMine(RL_DispatchData call)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		return call != null && character != null && call.IsResponding() && call.GetResponderCid() == character.GetCharacterId().ToInt();
	}

	protected void ShowDetail(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;
		m_iFocusedRow = row;
		RL_DispatchData call = m_aCalls[row];
		m_iSelectedCallId = call.GetId();

		string type = call.GetType();
		type.ToUpper();
		string subtitle = string.Format("%1  -  %2  -  %3", call.GetCategory(), type, StatusText(call));

		string message = call.GetMessage();
		if (message.IsEmpty())
			message = MUTED + "No details given." + END;
		else
			message = Esc(message);

		string responder = MUTED + "Nobody yet" + END;
		if (call.IsResponding())
			responder = Esc(call.GetResponderName());

		string location = MUTED + "No location" + END;
		if (call.GetLocationVector() != vector.Zero)
			location = "Use Show on map to open it";

		string body = GOLD + "DETAILS" + END + "\n" + message;
		body += "\n\n" + GOLD + "CALLER" + END + "\n" + Esc(CallerText(call));
		body += "\n\n" + GOLD + "RECEIVED" + END + "\n" + call.GetTimeAgo();
		body += "\n\n" + GOLD + "RESPONDING" + END + "\n" + responder;
		body += "\n\n" + GOLD + "LOCATION" + END + "\n" + location;
		body += "\n\n" + MUTED + "Call #" + call.GetId() + END;

		SetDetail(call.GetTitle(), subtitle, body);
		m_iLastHintKey = -1;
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

	//------------------------------------------------------------------------------------------------
	// Actions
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

	// X: respond, or cancel my response. Nothing when someone else is already responding.
	protected void OnRespond(SCR_InputButtonComponent btn)
	{
		RL_DispatchData call = GetSelected();
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!call || !character || m_fActionCooldown > 0)
			return;

		if (IsMine(call))
		{
			m_fActionCooldown = ACTION_COOLDOWN;
			character.UnrespondToEmergency(this, call.GetId());
		}
		else if (!call.IsResponding())
		{
			m_fActionCooldown = ACTION_COOLDOWN;
			character.RespondToEmergency(this, call.GetId());
		}
	}

	protected void OnResolve(SCR_InputButtonComponent btn)
	{
		RL_DispatchData call = GetSelected();
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!call || !character || m_fActionCooldown > 0)
			return;
		m_fActionCooldown = ACTION_COOLDOWN;
		character.ResolveEmergency(this, call.GetId());
	}

	protected void OnMap(SCR_InputButtonComponent btn)
	{
		RL_DispatchData call = GetSelected();
		if (!call)
			return;

		vector position = call.GetLocationVector();
		if (position == vector.Zero)
		{
			RL_Utils.Notify("No location data available", "DISPATCH", 5, RL_NotificationType.ERROR);
			return;
		}

		Close();
		GetGame().GetCallqueue().CallLater(OpenMapToLocation, PHONE_CLOSE_DELAY_MS, false, position);
	}

	protected void OnBack(SCR_InputButtonComponent btn)
	{
		Close();
	}

	protected void SetWaypointToSelected()
	{
		RL_DispatchData call = GetSelected();
		if (!call)
			return;
		vector position = call.GetLocationVector();
		if (position == vector.Zero)
			return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud)
			hud.SetWaypointPos(position);
	}

	protected void ClearWaypoint()
	{
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud)
			hud.SetWaypointPos(vector.Zero);
	}

	//------------------------------------------------------------------------------------------------
	// Map (moved from the old phone widget)
	//------------------------------------------------------------------------------------------------
	static void OpenMapToLocation(vector position)
	{
		MenuBase mapMenu = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.MapMenu);
		if (!mapMenu)
			return;

		GetGame().GetInputManager().ActivateContext("MapContext");
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseDispatchMap);
		GetGame().GetCallqueue().CallLater(PanMapToPosition, MAP_OPEN_DELAY_MS, false, position, 0);
	}

	static void CloseDispatchMap()
	{
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseDispatchMap);
		GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);
	}

	static void PanMapToPosition(vector position, int retryCount)
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!mapEntity || !mapEntity.IsOpen())
		{
			if (retryCount < MAP_MAX_RETRIES)
				GetGame().GetCallqueue().CallLater(PanMapToPosition, MAP_RETRY_DELAY_MS, false, position, retryCount + 1);
			return;
		}
		mapEntity.ZoomPanSmooth(MAP_DEFAULT_ZOOM, position[0], position[2]);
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
		// Opened from the MDT, focus is still on its (hidden) tile or rail row: drop it, so A cannot press it again.
		if (focused && !SCR_WidgetTools.InHierarchy(focused, m_wRoot) && GetGame().GetMenuManager().GetTopMenu() == this)
		{
			GetGame().GetWorkspace().SetFocusedWidget(null);
			focused = null;
		}
		if (!focused && IsUsingGamepad() && m_iRowCount > 0)
		{
			FocusRow(Math.Max(m_iFocusedRow, 0));
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}

		if (focused == m_wLastFocused)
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
		if (!m_wDetailScroll)
			return;
		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;
		float x, y;
		m_wDetailScroll.GetSliderPos(x, y);
		m_wDetailScroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}

	// Footer follows the selected call: Respond / Cancel response / hidden when someone else has it.
	protected void UpdateFooter()
	{
		RL_DispatchData call = GetSelected();
		bool gamepad = IsUsingGamepad();
		bool hasCall = call != null;
		bool mine = IsMine(call);
		bool takenByOther = hasCall && call.IsResponding() && !mine;
		bool hasLocation = hasCall && call.GetLocationVector() != vector.Zero;

		int key = 0;
		if (hasCall) key += 1;
		if (mine) key += 2;
		if (takenByOther) key += 4;
		if (hasLocation) key += 8;
		if (gamepad) key += 16;
		if (key == m_iLastHintKey)
			return;
		m_iLastHintKey = key;

		if (m_RespondButton)
		{
			m_RespondButton.GetRootWidget().SetVisible(hasCall && !takenByOther);
			if (mine)
				m_RespondButton.SetLabel("Cancel response");
			else
				m_RespondButton.SetLabel("Respond");
		}
		if (m_MapButton)
			m_MapButton.GetRootWidget().SetVisible(hasLocation);
		Widget resolveRoot = m_wRoot.FindAnyWidget("resolveSizer");
		if (resolveRoot)
			resolveRoot.SetVisible(hasCall);

		if (!m_wFooterText)
			return;
		if (takenByOther)
			m_wFooterText.SetText(call.GetResponderName() + " is responding to this call.");
		else if (gamepad)
			m_wFooterText.SetText("D-pad: browse calls     RS: scroll details");
		else
			m_wFooterText.SetText("Click a call to open it. Esc closes.");
	}
}
