// Stingray cell-site simulator, full screen (opened from the MDT). Left: active warrants; right: the selected target
// and a tracking console. While a scan runs the console prints a triangulation readout; the server decides the
// result (RL_StingrayCharacter: department, vehicle, phone and cooldown checks) and this screen only shows it.
class RL_StingrayMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 50;
	protected static const int LOAD_TIMEOUT_MS = 15000;
	protected static const int TRACK_TIMEOUT_MS = 15000;
	protected static const int SCAN_SOUND_MS = 3100;
	protected static const int CONSOLE_STEP_MS = 330;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const int CAMERA_LOG_SHOWN = 50;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string GREEN = "<color rgba=\"127,224,160,255\">";
	protected static const string AMBER = "<color rgba=\"242,153,64,255\">";
	protected static const string RED = "<color rgba=\"255,90,90,255\">";
	protected static const string MUTED = "<color rgba=\"110,130,150,255\">";
	protected static const string END = "</color>";
	protected static ref array<string> s_aTowers = {"LV-N04 Lakeside North", "LV-C11 Central", "LV-E07 Morton", "LV-W02 Docks", "LV-S09 Highway 4", "LV-R03 Ridge"};

	protected Widget m_wRoot;
	protected TextWidget m_wCount;
	protected TextWidget m_wEmpty;
	protected TextWidget m_wTitle;
	protected TextWidget m_wSubtitle;
	protected RichTextWidget m_wConsole;
	protected TextWidget m_wStatus;
	protected TextWidget m_wFooterText;
	protected ScrollLayoutWidget m_wListScroll;
	protected ScrollLayoutWidget m_wConsoleScroll;

	protected ref array<Widget> m_aRowRoots = {};
	protected ref array<SCR_ModularButtonComponent> m_aRowButtons = {};
	protected ref array<TextWidget> m_aRowTexts = {};
	protected ref array<ref RL_WarrantData> m_aWarrants = {};
	protected int m_iRowCount;
	protected int m_iSelected = -1;

	protected SCR_InputButtonComponent m_PingButton;
	protected SCR_InputButtonComponent m_RefreshButton;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	protected SCR_ChimeraCharacter m_Character;
	protected bool m_bLoading;
	protected bool m_bTracking;
	protected SCR_AudioSource m_ScanSound;
	protected ref array<string> m_aConsole = {};
	protected int m_iStep;
	protected Widget m_wLastFocused;
	protected bool m_bGamepad;

	static RL_StingrayMenu Open()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !character.CanPingWarrantPhone())
			return null;
		return RL_StingrayMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_StingrayMenu));
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_Character = RL_Utils.GetLocalCharacter();
		m_wCount = TextWidget.Cast(m_wRoot.FindAnyWidget("targetCount"));
		m_wEmpty = TextWidget.Cast(m_wRoot.FindAnyWidget("targetEmpty"));
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("targetTitle"));
		m_wSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("targetSubtitle"));
		m_wConsole = RichTextWidget.Cast(m_wRoot.FindAnyWidget("consoleBody"));
		m_wStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("statusText"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wListScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("targetScroll"));
		m_wConsoleScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("consoleScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("TargetRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("TargetRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("targetRowText" + i)));
		}
		m_CloseButton = HookButton("StingrayCloseButton");

		m_PingButton = RL_CoolButtonComponent.FindInputButton("PingRoot", m_wRoot);
		if (m_PingButton)
			m_PingButton.m_OnActivated.Insert(OnPing);
		m_RefreshButton = SCR_InputButtonComponent.GetInputButtonComponent("RefreshButton", m_wRoot);
		if (m_RefreshButton)
			m_RefreshButton.m_OnActivated.Insert(OnRefresh);
		m_BackButton = RL_CoolButtonComponent.FindInputButton("StingrayBackRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);

		ShowIdle();
		Reload();
		UpdateButtons();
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
		if (m_PingButton)
			m_PingButton.m_OnActivated.Remove(OnPing);
		if (m_RefreshButton)
			m_RefreshButton.m_OnActivated.Remove(OnRefresh);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);

		StopTimers();
		StopScanSound();
		if (m_Character && !m_Character.IsDeleted())
			m_Character.ReleaseStingrayMenu(this);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		bool gamepad = IsUsingGamepad();
		if (gamepad != m_bGamepad)
		{
			m_bGamepad = gamepad;
			UpdateButtons();
		}
		UpdateFocus();
		UpdateScroll(tDelta);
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
	// Warrant list
	//------------------------------------------------------------------------------------------------
	protected void Reload()
	{
		if (m_bLoading || m_bTracking || !CanUse())
			return;
		m_bLoading = true;
		m_aWarrants.Clear();
		FillRows();
		SetEmpty("Loading warrants...");
		SetStatus("Requesting the warrant list...");
		GetGame().GetCallqueue().CallLater(OnLoadTimeout, LOAD_TIMEOUT_MS, false);
		m_Character.LoadStingrayWarrants(this);
		UpdateButtons();
	}

	void FillWarrantsList(bool success, array<ref RL_WarrantData> results)
	{
		if (!m_bLoading)
			return;
		GetGame().GetCallqueue().Remove(OnLoadTimeout);
		m_bLoading = false;
		m_aWarrants.Clear();
		if (success && results)
		{
			foreach (RL_WarrantData warrant : results)
			{
				if (warrant && warrant.GetCharacterId() > 0)
					m_aWarrants.Insert(warrant);
			}
		}
		FillRows();
		if (!success)
		{
			SetEmpty("Could not load warrants.");
			SetStatus("Could not load warrants. Press Refresh.");
		}
		else if (m_aWarrants.IsEmpty())
		{
			SetEmpty("No active warrants.");
			SetStatus("No active warrants to track.");
		}
		else
		{
			SetStatus("Select a warrant, then ping their cellphone.");
			Select(0);
		}
		UpdateButtons();
	}

	protected void FillRows()
	{
		m_iRowCount = Math.Min(m_aWarrants.Count(), ROW_POOL);
		for (int i = 0; i < ROW_POOL; i++)
		{
			bool used = i < m_iRowCount;
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(used);
			if (used && m_aRowTexts[i])
			{
				RL_WarrantData warrant = m_aWarrants[i];
				m_aRowTexts[i].SetText(warrant.GetCharacterName() + "\n" + RL_CrimeLaws.FormatWarrantCrime(warrant.GetCrimeId()));
			}
		}
		if (m_wCount)
			m_wCount.SetText(string.Format("%1 active", m_aWarrants.Count()));
		if (m_wEmpty)
			m_wEmpty.SetVisible(m_iRowCount == 0);
		if (m_iSelected >= m_iRowCount)
			m_iSelected = -1;
	}

	protected void OnLoadTimeout()
	{
		if (!m_bLoading)
			return;
		m_bLoading = false;
		if (m_Character && !m_Character.IsDeleted())
			m_Character.ReleaseStingrayMenu(this);
		SetEmpty("Request timed out.");
		SetStatus("Request timed out. Press Refresh.");
		UpdateButtons();
	}

	protected void Select(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;
		m_iSelected = row;
		RL_WarrantData warrant = m_aWarrants[row];
		if (m_wTitle)
			m_wTitle.SetText(warrant.GetCharacterName());
		if (m_wSubtitle)
			m_wSubtitle.SetText(RL_CrimeLaws.FormatWarrantCrime(warrant.GetCrimeId()) + "\nIssued by " + warrant.GetIssuerName());
		if (!m_bTracking)
			ShowIdle();
		UpdateButtons();
	}

	//------------------------------------------------------------------------------------------------
	// Tracking (called by RL_StingrayCharacter)
	//------------------------------------------------------------------------------------------------
	void BeginTracking()
	{
		m_bTracking = true;
		m_iStep = 0;
		m_aConsole.Clear();
		SetStatus("Track in progress. STANDBY.");
		StopScanSound();
		if (m_Character && GetGame().GetWorld() && SCR_SoundManagerModule.GetInstance(GetGame().GetWorld()))
			m_ScanSound = m_Character.PlayCommonSoundLocally("SOUND_STINGRAYSCAN");
		GetGame().GetCallqueue().CallLater(StopScanSound, SCAN_SOUND_MS, false);
		GetGame().GetCallqueue().CallLater(OnTrackingTimeout, TRACK_TIMEOUT_MS, false);
		GetGame().GetCallqueue().CallLater(ConsoleStep, CONSOLE_STEP_MS, true);
		ConsoleStep();
		UpdateButtons();
	}

	// Server result: a fix (marker already placed by the character) or a failure message.
	void ShowFix(string name, float distance, float elevation)
	{
		GetGame().GetCallqueue().Remove(ConsoleStep);
		AddLine(GREEN + "[##########] 100%" + END);
		AddLine(GREEN + "FIX ACQUIRED" + END + "  +/- " + Math.RandomIntInclusive(6, 18).ToString() + " m");
		AddLine(string.Format("TARGET   %1", Esc(name)));
		AddLine(string.Format("RANGE    %1 m", Math.Round(distance)));
		AddLine(string.Format("ELEV     %1 m ASL", Math.Round(elevation)));
		AddLine(MUTED + "Map marker placed for 2 minutes." + END);
	}

	// A message for the operator (refused ping, marker problem), printed here instead of a notification.
	void Report(string message, bool error)
	{
		if (error)
			AddLine(RED + "> ERROR  " + END + Esc(message));
		else
			AddLine(GREEN + "> " + END + Esc(message));
		SetStatus(message);
	}

	void EndTracking(string message)
	{
		if (!m_bTracking)
			return;
		m_bTracking = false;
		GetGame().GetCallqueue().Remove(OnTrackingTimeout);
		GetGame().GetCallqueue().Remove(ConsoleStep);
		StopScanSound();
		if (!message.Contains("complete"))
			AddLine(RED + "SIGNAL LOST - " + END + Esc(message));
		SetStatus(message);
		UpdateButtons();
	}

	void OnStingrayCharacterDeleted()
	{
		// Do not query the character during native teardown.
		m_Character = null;
		m_bLoading = false;
		m_bTracking = false;
		StopTimers();
		StopScanSound();
		SetStatus("Tracking canceled. Your character is no longer available.");
		UpdateButtons();
	}

	protected void OnTrackingTimeout()
	{
		EndTracking("Tracking timed out. Try again shortly.");
		if (m_Character && !m_Character.IsDeleted())
			m_Character.ReleaseStingrayTracking(this);
	}

	// Cosmetic readout while the server scan runs (about 3 s); the result comes from the server.
	protected void ConsoleStep()
	{
		switch (m_iStep)
		{
			case 0: AddLine(GOLD + "> STINGRAY II  cell-site simulator online" + END); break;
			case 1: AddLine("> Broadcasting as " + s_aTowers[Math.RandomInt(0, s_aTowers.Count())] + " (LTE B12)"); break;
			case 2: AddLine("> Forcing handset downgrade... " + GREEN + "OK" + END); break;
			case 3: AddLine(string.Format("> IMSI captured  310-%1-%2", Math.RandomIntInclusive(100, 999), Math.RandomIntInclusive(1000000, 9999999))); break;
			default:
			{
				int tower = m_iStep - 4;
				if (tower < 3)
				{
					AddLine(string.Format("> Tower %1  %2  RSSI -%3 dBm  TA %4", tower + 1, s_aTowers[(m_iStep * 2) % s_aTowers.Count()],
						Math.RandomIntInclusive(64, 98), Math.RandomIntInclusive(1, 30)));
				}
				else
				{
					int percent = Math.Min(15 + (tower - 3) * 17, 95);
					AddLine(AMBER + "> Triangulating " + Bar(percent) + " " + percent.ToString() + "%" + END);
				}
			}
		}
		m_iStep++;
	}

	protected static string Bar(int percent)
	{
		string bar = "[";
		for (int i = 0; i < 10; i++)
		{
			if (i < percent / 10)
				bar += "#";
			else
				bar += "-";
		}
		return bar + "]";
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
		if (row >= 0 && row < m_iRowCount && !m_bTracking)
			Select(row);
	}

	protected void OnPing(SCR_InputButtonComponent btn)
	{
		if (m_bLoading || m_bTracking || !CanUse() || m_iSelected < 0 || m_iSelected >= m_iRowCount)
			return;
		m_Character.PingWarrantPhone(m_aWarrants[m_iSelected].GetCharacterId());
	}

	protected void OnRefresh(SCR_InputButtonComponent btn)
	{
		if (m_bLoading || m_bTracking || !CanUse() || m_Character.IsSpamming())
			return;
		Reload();
	}

	protected void OnBack(SCR_InputButtonComponent btn)
	{
		Close();
	}

	//------------------------------------------------------------------------------------------------
	// Helpers
	//------------------------------------------------------------------------------------------------
	protected bool CanUse()
	{
		return m_Character && !m_Character.IsDeleted() && m_Character.CanPingWarrantPhone();
	}

	protected void ShowIdle()
	{
		m_aConsole.Clear();
		AddLine(MUTED + "STINGRAY II standing by." + END);
		AddLine(MUTED + "Requires a Tahoe PPV (VIP, PSD or SERT) and your Roleplay Radio cellphone." + END);
		ShowCameraLog();
	}

	//! 2026-11-26: the aircraft camera's identifications from this PC (RL_CameraIdLog), newest first.
	protected void ShowCameraLog()
	{
		array<string> log = RL_CameraIdLog.GetLines();
		AddLine("");
		AddLine(GOLD + "AIRCRAFT CAMERA LOG" + END + MUTED + "  (this PC, newest first)" + END);
		if (log.IsEmpty())
		{
			AddLine(MUTED + "No camera identifications yet." + END);
			return;
		}
		int shown;
		for (int i = log.Count() - 1; i >= 0 && shown < CAMERA_LOG_SHOWN; i--)
		{
			string when, name, freqs, tuned, grid;
			bool wanted;
			if (!RL_CameraIdLog.Parse(log[i], when, name, wanted, freqs, tuned, grid))
				continue;
			shown++;
			string who = GREEN + name + END;
			if (wanted)
				who = RED + name + "  WANTED" + END;
			string line = MUTED + when + END + "  " + who + "  radio " + freqs + MUTED + "  grid " + grid + END;
			if (!tuned.IsEmpty())
				line += MUTED + "  (" + tuned + ")" + END;
			AddLine(line);
		}
	}

	protected void AddLine(string line)
	{
		m_aConsole.Insert(line);
		if (!m_wConsole)
			return;
		string text = "";
		foreach (int i, string entry : m_aConsole)
		{
			if (i > 0)
				text += "\n";
			text += entry;
		}
		m_wConsole.SetText(text);
		if (m_wConsoleScroll)
			m_wConsoleScroll.SetSliderPos(0, 1);
	}

	protected void SetStatus(string text)
	{
		if (m_wStatus)
			m_wStatus.SetText(text);
	}

	protected void SetEmpty(string text)
	{
		if (m_wEmpty)
			m_wEmpty.SetText(text);
	}

	protected void UpdateButtons()
	{
		bool canPing = !m_bLoading && !m_bTracking && CanUse() && m_iSelected >= 0 && m_iSelected < m_iRowCount;
		Widget ping = m_wRoot.FindAnyWidget("pingSizer");
		if (ping)
			ping.SetVisible(canPing);
		if (m_RefreshButton)
			m_RefreshButton.GetRootWidget().SetVisible(!m_bLoading && !m_bTracking && CanUse());
		if (!m_wFooterText)
			return;
		if (m_bTracking)
			m_wFooterText.SetText("Tracking... stay in the vehicle.");
		else if (IsUsingGamepad())
			m_wFooterText.SetText("D-pad: choose a warrant     X: ping     Menu: refresh     RS: scroll console     B: back");
		else
			m_wFooterText.SetText("Click a warrant, then Ping phone. Esc closes.");
	}

	protected void StopTimers()
	{
		if (!GetGame())
			return;
		GetGame().GetCallqueue().Remove(OnTrackingTimeout);
		GetGame().GetCallqueue().Remove(OnLoadTimeout);
		GetGame().GetCallqueue().Remove(ConsoleStep);
	}

	protected void StopScanSound()
	{
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(StopScanSound);
			if (m_ScanSound && GetGame().GetWorld())
			{
				SCR_SoundManagerModule manager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
				if (manager)
					manager.TerminateAudioSource(m_ScanSound);
			}
		}
		m_ScanSound = null;
	}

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
		// Opened from the MDT, focus is still on its (hidden) tile: drop it, so the D-pad starts here and A cannot
		// press the tile again.
		if (focused && !SCR_WidgetTools.InHierarchy(focused, m_wRoot) && GetGame().GetMenuManager().GetTopMenu() == this)
		{
			GetGame().GetWorkspace().SetFocusedWidget(null);
			focused = null;
		}
		int focusRow = m_iSelected;
		if (focusRow < 0)
			focusRow = 0;
		if (!focused && IsUsingGamepad() && m_iRowCount > 0 && m_aRowButtons[focusRow])
		{
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[focusRow].GetRootWidget());
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}
		if (focused == m_wLastFocused)
			return;
		m_wLastFocused = focused;
		for (int i = 0; i < m_iRowCount; i++)
		{
			if (m_aRowButtons[i] && m_aRowButtons[i].GetRootWidget() == focused)
			{
				if (i != m_iSelected && !m_bTracking)
					Select(i);
				if (IsUsingGamepad() && m_wListScroll && m_iRowCount > 1)
					m_wListScroll.SetSliderPos(0, i / (m_iRowCount - 1.0));
				return;
			}
		}
	}

	protected void UpdateScroll(float tDelta)
	{
		if (!m_wConsoleScroll)
			return;
		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;
		// From the slider's real position: new console lines jump it to the bottom.
		float x, y;
		m_wConsoleScroll.GetSliderPos(x, y);
		m_wConsoleScroll.SetSliderPos(0, Math.Clamp(y - value * SCROLL_SPEED * tDelta, 0, 1));
	}
}
