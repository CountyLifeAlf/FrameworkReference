class RL_SpinToStopMinigameUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wTitle;
	protected TextWidget m_wAttemptsText;
	protected TextWidget m_wFeedbackText;
	protected ImageWidget m_wTimerBar;
	
	protected TextWidget m_wTargetSymbol1;
	protected TextWidget m_wTargetSymbol2;
	protected TextWidget m_wTargetSymbol3;
	
	protected TextWidget m_wReelSymbol1;
	protected TextWidget m_wReelSymbol2;
	protected TextWidget m_wReelSymbol3;
	
	protected ImageWidget m_wReel1Border;
	protected ImageWidget m_wReel2Border;
	protected ImageWidget m_wReel3Border;
	
	protected TextWidget m_wReel1Status;
	protected TextWidget m_wReel2Status;
	protected TextWidget m_wReel3Status;
	
	protected SCR_InputButtonComponent m_ActionButton;
	protected SCR_InputButtonComponent m_CancelButton;
	
	protected bool m_bIsActive = false;
	protected int m_iActiveReel = 0;
	protected int m_iAttemptsRemaining = 2;
	protected float m_fTimeRemaining = 15;
	
	protected ref array<int> m_aReelStates = {-1, -1, -1};
	protected ref array<int> m_aTargetPattern = {0, 0, 0};
	protected ref array<int> m_aCurrentSymbols = {0, 0, 0};
	
	protected ref array<string> m_aSymbols = {"1", "2", "3", "4", "5", "6"};
	
	protected float m_fSpinAccumulator = 0;
	
	protected const int MAX_ATTEMPTS = 3;
	protected const float MAX_TIME = 15;
	protected const float SPIN_SPEED = 4.0;
	
	protected const float UPDATE_INTERVAL = 0.016;
	
	protected static const ref Color COLOR_SUCCESS = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_FAIL = new Color(0.8, 0.2, 0.0, 1.0);
	protected static const ref Color COLOR_NORMAL = new Color(1.0, 1.0, 1.0, 1.0);
	protected static const ref Color COLOR_ACTIVE = new Color(0.2, 0.6, 1.0, 1.0);
	protected static const ref Color COLOR_LOCKED = new Color(0.3, 0.3, 0.3, 1.0);
	protected static const ref Color COLOR_MATCH = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_MISMATCH = new Color(0.8, 0.2, 0.0, 1.0);
	
	ref ScriptInvoker m_OnComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();
	ref ScriptInvoker m_OnCancel = new ScriptInvoker();
	
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wAttemptsText = TextWidget.Cast(m_wRoot.FindAnyWidget("AttemptsText"));
		m_wFeedbackText = TextWidget.Cast(m_wRoot.FindAnyWidget("FeedbackText"));
		m_wTimerBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("TimerBar"));
		
		m_wTargetSymbol1 = TextWidget.Cast(m_wRoot.FindAnyWidget("TargetSymbol1"));
		m_wTargetSymbol2 = TextWidget.Cast(m_wRoot.FindAnyWidget("TargetSymbol2"));
		m_wTargetSymbol3 = TextWidget.Cast(m_wRoot.FindAnyWidget("TargetSymbol3"));
		
		m_wReelSymbol1 = TextWidget.Cast(m_wRoot.FindAnyWidget("ReelSymbol1"));
		m_wReelSymbol2 = TextWidget.Cast(m_wRoot.FindAnyWidget("ReelSymbol2"));
		m_wReelSymbol3 = TextWidget.Cast(m_wRoot.FindAnyWidget("ReelSymbol3"));
		
		m_wReel1Border = ImageWidget.Cast(m_wRoot.FindAnyWidget("Reel1Border"));
		m_wReel2Border = ImageWidget.Cast(m_wRoot.FindAnyWidget("Reel2Border"));
		m_wReel3Border = ImageWidget.Cast(m_wRoot.FindAnyWidget("Reel3Border"));
		
		m_wReel1Status = TextWidget.Cast(m_wRoot.FindAnyWidget("Reel1Status"));
		m_wReel2Status = TextWidget.Cast(m_wRoot.FindAnyWidget("Reel2Status"));
		m_wReel3Status = TextWidget.Cast(m_wRoot.FindAnyWidget("Reel3Status"));
		
		m_ActionButton = SCR_InputButtonComponent.GetInputButtonComponent("ActionButton", m_wRoot);
		if (m_ActionButton)
			m_ActionButton.m_OnActivated.Insert(OnActionPressed);
		
		m_CancelButton = SCR_InputButtonComponent.GetInputButtonComponent("CancelButton", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnCancelPressed);
		
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		
		StartGame();
	}
	
	override void OnMenuClose()
	{
		StopGame();
		
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		
		if (m_ActionButton)
			m_ActionButton.m_OnActivated.Remove(OnActionPressed);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnCancelPressed);
	}
	
	protected void StartGame()
	{
		m_bIsActive = true;
		m_iActiveReel = 0;
		m_iAttemptsRemaining = MAX_ATTEMPTS;
		m_fTimeRemaining = MAX_TIME;
		m_fSpinAccumulator = 0;
		
		m_aReelStates = {-1, -1, -1};
		
		GenerateTargetPattern();
		
		int symbolCount = m_aSymbols.Count();
		for (int i = 0; i < 3; i++)
		{
			m_aCurrentSymbols[i] = Math.RandomInt(0, symbolCount);
		}
		
		UpdateUI();
		ClearFeedback();
		
		GetGame().GetCallqueue().CallLater(GameLoop, UPDATE_INTERVAL * 1000, true);
	}
	
	protected void StopGame()
	{
		m_bIsActive = false;
		GetGame().GetCallqueue().Remove(GameLoop);
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
	}
	
	protected void GenerateTargetPattern()
	{
		int symbolCount = m_aSymbols.Count();
		for (int i = 0; i < 3; i++)
		{
			m_aTargetPattern[i] = Math.RandomInt(0, symbolCount);
		}
		
		if (m_wTargetSymbol1) m_wTargetSymbol1.SetText(m_aSymbols[m_aTargetPattern[0]]);
		if (m_wTargetSymbol2) m_wTargetSymbol2.SetText(m_aSymbols[m_aTargetPattern[1]]);
		if (m_wTargetSymbol3) m_wTargetSymbol3.SetText(m_aSymbols[m_aTargetPattern[2]]);
	}
	
	protected void GameLoop()
	{
		if (!m_bIsActive) return;
		
		m_fTimeRemaining -= UPDATE_INTERVAL;
		if (m_fTimeRemaining <= 0)
		{
			OnTimerExpired();
			return;
		}
		
		UpdateSpinningReels();
		
		UpdateUI();
	}
	
	protected void UpdateSpinningReels()
	{
		m_fSpinAccumulator += UPDATE_INTERVAL * SPIN_SPEED;
		
		while (m_fSpinAccumulator >= 1.0)
		{
			m_fSpinAccumulator -= 1.0;
			
			int symbolCount = m_aSymbols.Count();
			for (int i = 0; i < 3; i++)
			{
				if (m_aReelStates[i] == -1)
				{
					m_aCurrentSymbols[i] = (m_aCurrentSymbols[i] + 1) % symbolCount;
				}
			}
		}
	}
	
	protected void UpdateUI()
	{
		if (m_wAttemptsText)
			m_wAttemptsText.SetText(string.Format("Attempts: %1/%2", m_iAttemptsRemaining, MAX_ATTEMPTS));
		
		if (m_wTimerBar)
			m_wTimerBar.SetMaskProgress(1.0 - (m_fTimeRemaining / MAX_TIME));
		
		if (m_wReelSymbol1) m_wReelSymbol1.SetText(m_aSymbols[m_aCurrentSymbols[0]]);
		if (m_wReelSymbol2) m_wReelSymbol2.SetText(m_aSymbols[m_aCurrentSymbols[1]]);
		if (m_wReelSymbol3) m_wReelSymbol3.SetText(m_aSymbols[m_aCurrentSymbols[2]]);
		
		UpdateReelBorder(m_wReel1Border, 0);
		UpdateReelBorder(m_wReel2Border, 1);
		UpdateReelBorder(m_wReel3Border, 2);
		
		UpdateReelStatus(m_wReel1Status, 0);
		UpdateReelStatus(m_wReel2Status, 1);
		UpdateReelStatus(m_wReel3Status, 2);
	}
	
	protected void UpdateReelBorder(ImageWidget border, int reelIndex)
	{
		if (!border) return;
		
		if (m_aReelStates[reelIndex] == -1)
		{
			if (reelIndex == m_iActiveReel)
				border.SetColor(COLOR_ACTIVE);
			else
				border.SetColor(COLOR_LOCKED);
		}
		else
		{
			if (m_aCurrentSymbols[reelIndex] == m_aTargetPattern[reelIndex])
				border.SetColor(COLOR_MATCH);
			else
				border.SetColor(COLOR_MISMATCH);
		}
	}
	
	protected void UpdateReelStatus(TextWidget status, int reelIndex)
	{
		if (!status) return;
		
		if (m_aReelStates[reelIndex] == -1)
		{
			status.SetText("·");
			status.SetColor(COLOR_NORMAL);
		}
		else
		{
			if (m_aCurrentSymbols[reelIndex] == m_aTargetPattern[reelIndex])
			{
				status.SetText("✓");
				status.SetColor(COLOR_SUCCESS);
			}
			else
			{
				status.SetText("✗");
				status.SetColor(COLOR_FAIL);
			}
		}
	}
	
	protected void OnActionPressed()
	{
		Print("[SpinToStop] OnActionPressed called, m_bIsActive: " + m_bIsActive + ", m_iActiveReel: " + m_iActiveReel);
		if (!m_bIsActive) return;
		if (m_iActiveReel > 2) return;
		
		LockCurrentReel();
	}
	
	protected void LockCurrentReel()
	{
		int reelIndex = m_iActiveReel;
		
		m_aReelStates[reelIndex] = m_aCurrentSymbols[reelIndex];
		
		bool matches = (m_aCurrentSymbols[reelIndex] == m_aTargetPattern[reelIndex]);
		
		if (matches)
		{
			ShowFeedback("MATCH!", COLOR_SUCCESS);
			PlaySound("SOUND_HEIST_MINIGAME_SUCCESS");
		}
		else
		{
			ShowFeedback("MISS!", COLOR_FAIL);
			PlaySound("SOUND_HEIST_MINIGAME_FAIL");
		}
		
		Print(string.Format("[SpinToStop] Reel %1 locked at symbol %2, target was %3, match: %4", 
			reelIndex, m_aCurrentSymbols[reelIndex], m_aTargetPattern[reelIndex], matches));
		
		m_iActiveReel++;
		
		if (m_iActiveReel > 2)
		{
			GetGame().GetCallqueue().CallLater(EvaluateResult, 500, false);
		}
	}
	
	protected void EvaluateResult()
	{
		int matchCount = 0;
		for (int i = 0; i < 3; i++)
		{
			if (m_aCurrentSymbols[i] == m_aTargetPattern[i])
				matchCount++;
		}
		
		Print(string.Format("[SpinToStop] EvaluateResult: %1/3 matches", matchCount));
		
		if (matchCount == 3)
		{
			OnGameWin();
		}
		else
		{
			m_iAttemptsRemaining--;
			
			if (m_iAttemptsRemaining <= 0)
			{
				OnGameLose();
			}
			else
			{
				ShowFeedback(string.Format("%1/3 - TRY AGAIN!", matchCount), COLOR_FAIL);
				GetGame().GetCallqueue().CallLater(ResetReels, 1000, false);
			}
		}
	}
	
	protected void ResetReels()
	{
		m_aReelStates = {-1, -1, -1};
		m_iActiveReel = 0;
		
		int symbolCount = m_aSymbols.Count();
		for (int i = 0; i < 3; i++)
		{
			m_aCurrentSymbols[i] = Math.RandomInt(0, symbolCount);
		}
		
		ClearFeedback();
		UpdateUI();
	}
	
	protected void OnTimerExpired()
	{
		StopGame();
		ShowFeedback("TIME'S UP!", COLOR_FAIL);
		PlaySound("SOUND_HEIST_MINIGAME_TIMEOUT");
		
		GetGame().GetCallqueue().CallLater(DoFail, 1500, false);
	}
	
	protected void OnGameWin()
	{
		StopGame();
		ShowFeedback("SUCCESS!", COLOR_SUCCESS);
		PlaySound("SOUND_HEIST_MINIGAME_WIN");
		
		GetGame().GetCallqueue().CallLater(DoComplete, 1000, false);
	}
	
	protected void OnGameLose()
	{
		StopGame();
		ShowFeedback("FAILED!", COLOR_FAIL);
		PlaySound("SOUND_HEIST_MINIGAME_FAIL");
		
		GetGame().GetCallqueue().CallLater(DoFail, 1500, false);
	}
	
	protected void DoComplete()
	{
		if (m_OnComplete) m_OnComplete.Invoke(this);
		CloseMenu();
	}
	
	protected void DoFail()
	{
		if (m_OnFail) m_OnFail.Invoke(this);
		CloseMenu();
	}
	
	protected void OnCancelPressed()
	{
		StopGame();
		if (m_OnCancel) m_OnCancel.Invoke(this);
		CloseMenu();
	}
	
	protected void CloseMenu()
	{
		GetGame().GetMenuManager().CloseMenu(this);
	}
	
	protected void ShowFeedback(string text, Color color)
	{
		if (!m_wFeedbackText) return;
		
		m_wFeedbackText.SetText(text);
		m_wFeedbackText.SetColor(color);
		
		if (m_bIsActive)
			GetGame().GetCallqueue().CallLater(ClearFeedback, 800, false);
	}
	
	protected void ClearFeedback()
	{
		if (m_wFeedbackText)
			m_wFeedbackText.SetText(" ");
	}
	
	protected void PlaySound(string soundName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.PlayCommonSoundLocally(soundName);
	}
	
	bool IsActive() { return m_bIsActive; }
	int GetAttemptsRemaining() { return m_iAttemptsRemaining; }
	float GetTimeRemaining() { return m_fTimeRemaining; }
	int GetActiveReel() { return m_iActiveReel; }
}
