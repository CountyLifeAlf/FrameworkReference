class RL_SlotsUI : ChimeraMenuBase
{
	protected Widget m_wRoot;

	protected ImageWidget m_wSlotOne;
	protected ImageWidget m_wSlotTwo;
	protected ImageWidget m_wSlotThree;
	protected TextWidget m_wSpinAmount;
	protected TextWidget m_wStatus;
	protected TextWidget m_wCash;
	// Big gold result in the middle of the machine (win / try again / errors); hidden while the reels spin.
	protected TextWidget m_wResult;

	// Click areas over the buttons painted into the machine art: red HIT, green down, purple up, blue exit.
	protected RL_SlotsHotspotComponent m_SpinButton;
	protected RL_SlotsHotspotComponent m_SpinDecreaseButton;
	protected RL_SlotsHotspotComponent m_SpinIncreaseButton;
	protected RL_SlotsHotspotComponent m_QuitButton;

	// Keyboard/gamepad prompts above the painted buttons (WLib_InputButton). They show the right glyph for the
	// active device and fire on their action: Select = HIT, Back = EXIT, Tab Left/Right (LB/RB, Q/E) = bet -/+.
	protected SCR_InputButtonComponent m_SpinHint;
	protected SCR_InputButtonComponent m_DecreaseHint;
	protected SCR_InputButtonComponent m_IncreaseHint;
	protected SCR_InputButtonComponent m_QuitHint;

	protected int m_minBet = 100;
	protected int m_maxBet = 1000;
	protected int m_betIncrement = 100;

	protected int m_currentBet = 100;
	protected bool m_isSpinning = false;
	protected int m_spinDuration = 3500;
	protected int m_cachedCash = 0;
	// Win amount that arrived while the reels were still turning; shown once they stop. -1 = none.
	protected int m_iPendingWin = -1;
	protected bool m_bClosed;

	// Symbols with a multiplier of at least this play the bonus sound instead of the regular win sound.
	protected static const int BONUS_SOUND_MIN_MULTIPLIER = 3;
	protected static const string SOUND_WIN = "SOUND_SLOTSWIN";
	protected static const string SOUND_WIN_BONUS = "SOUND_PLATE_BONUS";
	protected static const int SPIN_FRAME_MS = 90;
	// Reels stop left to right, this far apart, finishing just before the server pays out.
	protected static const int REEL_STOP_GAP_MS = 500;

	protected ref array<ref RL_SlotSymbol> m_slotSymbols = {};
	protected ref array<ref RL_SlotReel> m_slotReels = {};
	protected const ResourceName m_slotImageSet = "{0A09C46D79C6D698}UI/Imagesets/MapMarkers/mapMarkerIcons.imageset";

	protected ref array<int> m_currentSlots = {0, 0, 0};
	protected ref array<int> m_targetSlots = {0, 0, 0};
	protected ref array<bool> m_aReelStopped = {true, true, true};

	protected int m_sessionStartTime;
	protected int m_sessionSpent = 0;
	protected int m_sessionNetProfit = 0;
	protected int m_sessionBiggestWin = 0;
	protected int m_sessionTotalSpins = 0;
	protected int m_sessionTotalWins = 0;
	protected int m_sessionTotalLosses = 0;
	protected int m_sessionTotalBets = 0;

	protected RplId m_slotMacheRplId;

	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_bClosed = false;

		m_wSlotOne = ImageWidget.Cast(m_wRoot.FindAnyWidget("slotOne"));
		m_wSlotTwo = ImageWidget.Cast(m_wRoot.FindAnyWidget("slotTwo"));
		m_wSlotThree = ImageWidget.Cast(m_wRoot.FindAnyWidget("slotThree"));
		m_wSpinAmount = TextWidget.Cast(m_wRoot.FindAnyWidget("spinAmount"));
		m_wStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("status"));
		m_wCash = TextWidget.Cast(m_wRoot.FindAnyWidget("cash"));
		m_wResult = TextWidget.Cast(m_wRoot.FindAnyWidget("resultText"));
		HideResult();

		m_SpinButton = FindHotspot("spinButton");
		m_SpinDecreaseButton = FindHotspot("spinDecrease");
		m_SpinIncreaseButton = FindHotspot("spinIncrease");
		m_QuitButton = FindHotspot("quitButton");

		if (m_SpinButton)
			m_SpinButton.m_OnClicked.Insert(OnSpinButtonClicked);
		if (m_SpinDecreaseButton)
			m_SpinDecreaseButton.m_OnClicked.Insert(OnSpinDecreaseClicked);
		if (m_SpinIncreaseButton)
			m_SpinIncreaseButton.m_OnClicked.Insert(OnSpinIncreaseClicked);
		if (m_QuitButton)
			m_QuitButton.m_OnClicked.Insert(CloseMenu);

		// Each prompt listens to its own action. If one is missing from the layout, listen directly instead
		// so the action still works (never both, or a press would fire twice).
		InputManager inputManager = GetGame().GetInputManager();
		m_SpinHint = SCR_InputButtonComponent.GetInputButtonComponent("spinHint", m_wRoot);
		m_DecreaseHint = SCR_InputButtonComponent.GetInputButtonComponent("decreaseHint", m_wRoot);
		m_IncreaseHint = SCR_InputButtonComponent.GetInputButtonComponent("increaseHint", m_wRoot);
		m_QuitHint = SCR_InputButtonComponent.GetInputButtonComponent("quitHint", m_wRoot);

		if (m_SpinHint) m_SpinHint.m_OnActivated.Insert(OnSpinButtonClicked);
		else inputManager.AddActionListener("MenuSelect", EActionTrigger.DOWN, OnSpinButtonClicked);
		if (m_DecreaseHint) m_DecreaseHint.m_OnActivated.Insert(OnSpinDecreaseClicked);
		else inputManager.AddActionListener("MenuTabLeft", EActionTrigger.DOWN, OnSpinDecreaseClicked);
		if (m_IncreaseHint) m_IncreaseHint.m_OnActivated.Insert(OnSpinIncreaseClicked);
		else inputManager.AddActionListener("MenuTabRight", EActionTrigger.DOWN, OnSpinIncreaseClicked);
		if (m_QuitHint) m_QuitHint.m_OnActivated.Insert(CloseMenu);
		else inputManager.AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		// Gamepad A clicks whatever button has focus. Nothing here may take focus, otherwise A could press
		// EXIT instead of HIT; A only reaches the HIT prompt's MenuSelect action and B is the only close.
		array<string> promptNames = {"spinHint", "decreaseHint", "increaseHint", "quitHint"};
		foreach (string promptName : promptNames)
		{
			Widget prompt = m_wRoot.FindAnyWidget(promptName);
			if (prompt) prompt.SetFlags(WidgetFlags.NOFOCUS);
		}
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (workspace) workspace.SetFocusedWidget(null);

		// D-pad / arrow keys also change the bet.
		inputManager.AddActionListener("MenuLeft", EActionTrigger.DOWN, OnSpinDecreaseClicked);
		inputManager.AddActionListener("MenuRight", EActionTrigger.DOWN, OnSpinIncreaseClicked);

		UpdateBetDisplay();
		InitializeCashDisplay();
		UpdateStatusText("Press HIT to spin");
		InitializeSessionTracking();
	}

	// Forced closes (another menu, death, CloseAllMenus) skip CloseMenu, so all teardown lives here.
	override void OnMenuClose()
	{
		if (!m_bClosed)
		{
			m_bClosed = true;
			InputManager inputManager = GetGame().GetInputManager();
			inputManager.RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
			inputManager.RemoveActionListener("MenuSelect", EActionTrigger.DOWN, OnSpinButtonClicked);
			inputManager.RemoveActionListener("MenuTabLeft", EActionTrigger.DOWN, OnSpinDecreaseClicked);
			inputManager.RemoveActionListener("MenuTabRight", EActionTrigger.DOWN, OnSpinIncreaseClicked);
			inputManager.RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnSpinDecreaseClicked);
			inputManager.RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnSpinIncreaseClicked);

			ScriptCallQueue callQueue = GetGame().GetCallqueue();
			callQueue.Remove(SpinAnimation);
			callQueue.Remove(StopReel);
			callQueue.Remove(StopSpinServerValidated);

			UpdateSlotsStatsOnClose();
		}
		super.OnMenuClose();
	}

	protected RL_SlotsHotspotComponent FindHotspot(string name)
	{
		Widget w = m_wRoot.FindAnyWidget(name);
		if (!w) return null;
		return RL_SlotsHotspotComponent.Cast(w.FindHandler(RL_SlotsHotspotComponent));
	}

	void SetConfig(int minBet, int maxBet, int betIncrement, IEntity eSlotMachine)
	{
		m_minBet = minBet;
		m_maxBet = maxBet;
		m_betIncrement = betIncrement;

		m_currentBet = m_minBet;
		m_slotMacheRplId = EPF_NetworkUtils.GetRplId(eSlotMachine);
		UpdateBetDisplay();
	}

	void SetSymbolsAndReels(array<ref RL_SlotReel> reels)
	{
		RL_SlotsConfig config = SCR_ConfigHelperT<RL_SlotsConfig>.GetConfigObject("{019695DEAB8F7E4E}Configs/Casino/RL_SlotsConfig.conf");
		if (!config) return;
		m_slotSymbols = config.m_aSlotSymbols;
		m_slotReels = reels;
		InitializeSlots();
	}

	protected void InitializeSlots()
	{
		for (int i = 0; i < 3; i++)
		{
			m_currentSlots[i] = RandomSymbol(i);
		}

		UpdateSlotImages();
	}

	protected int RandomSymbol(int reelIndex)
	{
		if (reelIndex < m_slotReels.Count())
			return m_slotReels[reelIndex].GetRandomSymbol();
		return Math.RandomInt(0, m_slotSymbols.Count());
	}

	protected void OnSpinButtonClicked() {
		if (m_isSpinning || m_bClosed) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) {
			ShowResult("Character not found");
			return;
		}

		if (character.GetCash() < m_currentBet) {
			ShowResult("Not enough cash. Need " + RL_Utils.FormatMoney(m_currentBet));
			return;
		}

		HideResult();
		character.SpinSlotsSvr(m_currentBet, m_slotMacheRplId);
		m_isSpinning = true;
		UpdateStatusText("Processing bet...");
		SetButtonsEnabled(false);
	}

	protected void OnSpinDecreaseClicked()
	{
		if (m_isSpinning || m_bClosed)
			return;

		if (m_currentBet > m_minBet)
		{
			m_currentBet = Math.Max(m_currentBet - m_betIncrement, m_minBet);
			UpdateBetDisplay();
		}
	}

	protected void OnSpinIncreaseClicked()
	{
		if (m_isSpinning || m_bClosed)
			return;

		if (m_currentBet < m_maxBet)
		{
			m_currentBet = Math.Min(m_currentBet + m_betIncrement, m_maxBet);
			UpdateBetDisplay();
		}
	}

	protected void UpdateBetDisplay()
	{
		if (m_wSpinAmount)
			m_wSpinAmount.SetText("BET " + RL_Utils.FormatMoney(m_currentBet));
	}

	protected void ShowResult(string text)
	{
		if (!m_wResult) return;
		m_wResult.SetText(text);
		m_wResult.SetVisible(true);
	}

	protected void HideResult()
	{
		if (m_wResult) m_wResult.SetVisible(false);
	}

	protected void UpdateStatusText(string text)
	{
		if (m_wStatus)
			m_wStatus.SetText(text);
	}

	protected void InitializeCashDisplay()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
		{
			m_cachedCash = character.GetCash();
			UpdateCashDisplay();
		}
	}

	protected void UpdateCashDisplay()
	{
		if (m_wCash)
			m_wCash.SetText(RL_Utils.FormatMoney(m_cachedCash));
	}

	// Cycles every reel that has not stopped yet.
	protected void SpinAnimation()
	{
		if (!m_isSpinning || m_bClosed)
			return;

		for (int i = 0; i < 3; i++)
		{
			if (!m_aReelStopped[i])
				m_currentSlots[i] = RandomSymbol(i);
		}

		UpdateSlotImages();

		GetGame().GetCallqueue().CallLater(SpinAnimation, SPIN_FRAME_MS);
	}

	protected void StopReel(int reelIndex)
	{
		if (m_bClosed || reelIndex < 0 || reelIndex > 2) return;
		m_aReelStopped[reelIndex] = true;
		if (m_targetSlots && reelIndex < m_targetSlots.Count())
			m_currentSlots[reelIndex] = m_targetSlots[reelIndex];
		UpdateSlotImages();
	}

	protected void StopSpinServerValidated(int winnings)
	{
		if (m_bClosed) return;
		m_isSpinning = false;
		for (int i = 0; i < 3; i++)
		{
			StopReel(i);
		}

		if (m_iPendingWin >= 0)
		{
			int pendingWin = m_iPendingWin;
			m_iPendingWin = -1;
			ShowWin(pendingWin);
			return;
		}

		// A win is confirmed separately by the server once it has paid out (OnSpinWin).
		if (winnings < 1)
		{
			ShowResult("No luck. Try again!");
			UpdateStatusText("Press HIT to spin");
			TrackSpinResult(false, 0);
			SetButtonsEnabled(true);
		}
		else
		{
			UpdateStatusText("Paying out...");
		}
	}

	protected void UpdateSlotImages()
	{
		SetSlotImage(m_wSlotOne, m_currentSlots[0]);
		SetSlotImage(m_wSlotTwo, m_currentSlots[1]);
		SetSlotImage(m_wSlotThree, m_currentSlots[2]);
	}

	protected void SetSlotImage(ImageWidget slotWidget, int symbolIndex)
	{
		if (!slotWidget || !m_slotSymbols || symbolIndex < 0 || symbolIndex >= m_slotSymbols.Count())
			return;

		string symbolName = m_slotSymbols[symbolIndex].name;

		slotWidget.LoadImageFromSet(0, m_slotImageSet, symbolName);
	}

	protected void SetButtonsEnabled(bool enabled)
	{
		if (m_SpinButton)
			m_SpinButton.SetEnabled(enabled);
		if (m_SpinDecreaseButton)
			m_SpinDecreaseButton.SetEnabled(enabled);
		if (m_SpinIncreaseButton)
			m_SpinIncreaseButton.SetEnabled(enabled);
		// Exit stays available while the reels spin; the bet is already placed on the server.
		if (m_SpinHint)
			m_SpinHint.SetEnabled(enabled);
		if (m_DecreaseHint)
			m_DecreaseHint.SetEnabled(enabled);
		if (m_IncreaseHint)
			m_IncreaseHint.SetEnabled(enabled);
	}

	// Symbol that produced the win on the final reels, or -1 when nothing matched.
	protected int GetWinningSymbol()
	{
		if (!m_targetSlots || m_targetSlots.Count() < 3) return -1;
		int slot1 = m_targetSlots[0];
		int slot2 = m_targetSlots[1];
		int slot3 = m_targetSlots[2];
		if (slot1 == slot2 || slot1 == slot3) return slot1;
		if (slot2 == slot3) return slot2;
		return -1;
	}

	protected void InitializeSessionTracking()
	{
		m_sessionStartTime = System.GetTickCount();
		m_sessionSpent = 0;
		m_sessionNetProfit = 0;
		m_sessionBiggestWin = 0;
		m_sessionTotalSpins = 0;
		m_sessionTotalWins = 0;
		m_sessionTotalLosses = 0;
		m_sessionTotalBets = 0;
	}

	protected void TrackSpinStart()
	{
		m_sessionSpent += m_currentBet;
		m_sessionNetProfit -= m_currentBet;
		m_sessionTotalSpins++;
		m_sessionTotalBets += m_currentBet;
	}

	protected void TrackSpinResult(bool isWin, int winnings)
	{
		if (isWin)
		{
			m_sessionTotalWins++;
			m_sessionNetProfit += winnings;

			if (winnings > m_sessionBiggestWin)
				m_sessionBiggestWin = winnings;
		}
		else
		{
			m_sessionTotalLosses++;
		}
	}

	protected void UpdateSlotsStatsOnClose()
	{
		if (m_sessionTotalSpins == 0)
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted())
		{
			Print("RL_SlotsUI: Character not found when updating slots stats", LogLevel.ERROR);
			return;
		}

		int sessionTimeSpent = (System.GetTickCount() - m_sessionStartTime) / 1000;
		int sessionAverageBet = m_sessionTotalBets / m_sessionTotalSpins;

		character.UpdateSlotsStats(
			m_sessionSpent,
			m_sessionNetProfit,
			m_sessionBiggestWin,
			m_sessionTotalSpins,
			m_sessionTotalWins,
			m_sessionTotalLosses,
			sessionTimeSpent,
			sessionAverageBet
		);
	}

	void OnSpinValidated(int betAmount, array<int> targetSlots, int winnings)
	{
		if (m_bClosed) return;
		m_cachedCash -= betAmount;
		UpdateCashDisplay();

		TrackSpinStart();
		m_targetSlots = targetSlots;
		m_iPendingWin = -1;
		for (int i = 0; i < 3; i++)
		{
			m_aReelStopped[i] = false;
		}
		HideResult();
		UpdateStatusText("Spinning...");

		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		callQueue.CallLater(SpinAnimation, SPIN_FRAME_MS);
		callQueue.CallLater(StopReel, m_spinDuration - 2 * REEL_STOP_GAP_MS, false, 0);
		callQueue.CallLater(StopReel, m_spinDuration - REEL_STOP_GAP_MS, false, 1);
		callQueue.CallLater(StopSpinServerValidated, m_spinDuration, false, winnings);
	}

	void OnSpinValidationFailed(string reason) {
		if (m_bClosed) return;
		m_isSpinning = false;
		SetButtonsEnabled(true);
		ShowResult(reason);
		UpdateStatusText("Press HIT to spin");
	}

	void OnSpinWin(int winnings) {
		if (m_bClosed) return;
		// The payout can land just before the last reel stops; hold it until the reels finish.
		if (m_isSpinning)
		{
			m_iPendingWin = winnings;
			return;
		}
		ShowWin(winnings);
	}

	protected void ShowWin(int winnings)
	{
		m_cachedCash += winnings;
		UpdateCashDisplay();

		if (winnings < 1) {
			ShowResult("No luck. Try again!");
			UpdateStatusText("Press HIT to spin");
			SetButtonsEnabled(true);
			return;
		}

		ShowResult("YOU WIN " + RL_Utils.FormatMoney(winnings) + "!");
		UpdateStatusText("Press HIT to spin");

		// Gold Bars, Ruby, Car and Diamond (multiplier 3+) get the bonus sound used for blackjack 21s.
		string sound = SOUND_WIN;
		int winningSymbol = GetWinningSymbol();
		if (winningSymbol >= 0 && winningSymbol < m_slotSymbols.Count() && m_slotSymbols[winningSymbol].multiplier >= BONUS_SOUND_MIN_MULTIPLIER)
			sound = SOUND_WIN_BONUS;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) character.PlayCommonSoundLocally(sound);

		TrackSpinResult(true, winnings);
		SetButtonsEnabled(true);
	}

	void CloseMenu() {
		RL_Utils.CloseMenu(this);
	}
}
