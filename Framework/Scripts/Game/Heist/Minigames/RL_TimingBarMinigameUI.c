class RL_TimingBarMinigameUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wTitle;
	protected TextWidget m_wRoundsText;
	protected TextWidget m_wFeedbackText;
	protected ImageWidget m_wTimerBar;
	protected ImageWidget m_wBarBackground;
	protected ImageWidget m_wSweetSpot;
	protected ImageWidget m_wIndicator;
	protected SCR_InputButtonComponent m_ActionButton;
	protected SCR_InputButtonComponent m_CancelButton;
	
	protected bool m_bIsActive = false;
	protected bool m_bIsMovingRight = true;
	protected float m_fIndicatorPosition = 0;
	protected int m_iCurrentRound = 0;
	protected int m_iRequiredRounds = 4;
	protected float m_fTimeRemaining = 10;
	protected float m_fMaxTime = 10;
	
	protected float m_fSweetSpotWidth = 0.08;
	protected float m_fSweetSpotStart = 0;
	protected float m_fIndicatorSpeed = 1.2;
	
	protected const float BAR_WIDTH = 500;
	protected const float INDICATOR_WIDTH = 6;
	protected const float UPDATE_INTERVAL = 0.016;
	
	protected static const ref Color COLOR_SUCCESS = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_FAIL = new Color(0.8, 0.2, 0.0, 1.0);
	protected static const ref Color COLOR_NORMAL = new Color(1.0, 1.0, 1.0, 1.0);
	protected static const ref Color COLOR_SWEETSPOT = new Color(0.0, 0.6, 0.17, 1.0);
	protected static const ref Color COLOR_SWEETSPOT_PULSE = new Color(0.0, 0.8, 0.27, 1.0);
	
	ref ScriptInvoker m_OnComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();
	ref ScriptInvoker m_OnCancel = new ScriptInvoker();
	
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wRoundsText = TextWidget.Cast(m_wRoot.FindAnyWidget("RoundsText"));
		m_wFeedbackText = TextWidget.Cast(m_wRoot.FindAnyWidget("FeedbackText"));
		m_wTimerBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("TimerBar"));
		m_wBarBackground = ImageWidget.Cast(m_wRoot.FindAnyWidget("BarBackground"));
		m_wSweetSpot = ImageWidget.Cast(m_wRoot.FindAnyWidget("SweetSpot"));
		m_wIndicator = ImageWidget.Cast(m_wRoot.FindAnyWidget("Indicator"));
		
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
	
	void Configure(float sweetSpotWidth, float indicatorSpeed, int requiredRounds, float timeLimit)
	{
		m_fSweetSpotWidth = sweetSpotWidth;
		m_fIndicatorSpeed = indicatorSpeed;
		m_iRequiredRounds = requiredRounds;
		m_fMaxTime = timeLimit;
		m_fTimeRemaining = timeLimit;
	}
	
	protected void StartGame()
	{
		m_bIsActive = true;
		m_iCurrentRound = 0;
		m_fIndicatorPosition = 0;
		m_bIsMovingRight = true;
		m_fTimeRemaining = m_fMaxTime;
		
		RandomizeSweetSpot();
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
	
	protected void GameLoop()
	{
		if (!m_bIsActive) return;
		
		m_fTimeRemaining -= UPDATE_INTERVAL;
		if (m_fTimeRemaining <= 0)
		{
			OnTimerExpired();
			return;
		}
		
		UpdateIndicatorPosition();
		
		UpdateUI();
	}
	
	protected void UpdateIndicatorPosition()
	{
		float movement = m_fIndicatorSpeed * UPDATE_INTERVAL;
		
		if (m_bIsMovingRight)
		{
			m_fIndicatorPosition += movement;
			if (m_fIndicatorPosition >= 1.0)
			{
				m_fIndicatorPosition = 1.0;
				m_bIsMovingRight = false;
			}
		}
		else
		{
			m_fIndicatorPosition -= movement;
			if (m_fIndicatorPosition <= 0.0)
			{
				m_fIndicatorPosition = 0.0;
				m_bIsMovingRight = true;
			}
		}
	}
	
	protected void RandomizeSweetSpot()
	{
		float margin = m_fSweetSpotWidth / 2;
		m_fSweetSpotStart = Math.RandomFloat(margin, 1.0 - m_fSweetSpotWidth - margin);
		
		UpdateSweetSpotVisual();
	}
	
	protected void UpdateSweetSpotVisual()
	{
		if (!m_wSweetSpot) return;
		
		float spotWidth = BAR_WIDTH * m_fSweetSpotWidth;
		float spotX = BAR_WIDTH * m_fSweetSpotStart;
		
		m_wSweetSpot.SetSize(spotWidth, 50);
		
		OverlaySlot.SetPadding(m_wSweetSpot, spotX, 0, BAR_WIDTH - spotX - spotWidth, 0);
		OverlaySlot.SetHorizontalAlign(m_wSweetSpot, 0);
		
		Print(string.Format("[TimingBar] SweetSpot visual - X: %1, Width: %2, Start: %3, End: %4", spotX, spotWidth, m_fSweetSpotStart, m_fSweetSpotStart + m_fSweetSpotWidth));
	}
	
	protected void UpdateUI()
	{
		if (m_wRoundsText)
			m_wRoundsText.SetText(string.Format("Rounds: %1/%2", m_iCurrentRound, m_iRequiredRounds));
		
		if (m_wTimerBar)
			m_wTimerBar.SetMaskProgress(1.0 - (m_fTimeRemaining / m_fMaxTime));
		
		if (m_wIndicator)
		{
			float indicatorX = BAR_WIDTH * m_fIndicatorPosition - (INDICATOR_WIDTH / 2);
			OverlaySlot.SetPadding(m_wIndicator, indicatorX, 0, 0, 0);
		}
	}
	
	protected void OnActionPressed()
	{
		Print("[TimingBar] OnActionPressed called, m_bIsActive: " + m_bIsActive);
		if (!m_bIsActive) return;
		
		bool isInSweetSpot = CheckSweetSpotHit();
		
		if (isInSweetSpot)
		{
			OnHitSuccess();
		}
		else
		{
			OnHitFail();
		}
	}
	
	protected bool CheckSweetSpotHit()
	{
		float tolerance = 0.02;
		
		float sweetSpotStart = m_fSweetSpotStart - tolerance;
		float sweetSpotEnd = m_fSweetSpotStart + m_fSweetSpotWidth + tolerance;
		
		bool hit = (m_fIndicatorPosition >= sweetSpotStart && m_fIndicatorPosition <= sweetSpotEnd);
		Print(string.Format("[TimingBar] Indicator: %1, SweetSpot: %2 - %3 (with tolerance), Hit: %4", m_fIndicatorPosition, sweetSpotStart, sweetSpotEnd, hit));
		return hit;
	}
	
	protected void OnHitSuccess()
	{
		m_iCurrentRound++;
		
		ShowFeedback("GOOD!", COLOR_SUCCESS);
		FlashIndicator(COLOR_SUCCESS);
		PlaySound("SOUND_HEIST_MINIGAME_SUCCESS");
		
		if (m_iCurrentRound >= m_iRequiredRounds)
		{
			OnGameWin();
		}
		else
		{
			RandomizeSweetSpot();
		}
	}
	
	protected void OnHitFail()
	{
		m_iCurrentRound = 0;
		
		m_fIndicatorPosition = 0;
		m_bIsMovingRight = true;
		
		ShowFeedback("MISS!", COLOR_FAIL);
		FlashIndicator(COLOR_FAIL);
		PlaySound("SOUND_HEIST_MINIGAME_FAIL");
		
		RandomizeSweetSpot();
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
		
		GetGame().GetCallqueue().CallLater(ClearFeedback, 800, false);
	}
	
	protected void ClearFeedback()
	{
		if (m_wFeedbackText)
			m_wFeedbackText.SetText(" ");
	}
	
	protected void FlashIndicator(Color color)
	{
		if (!m_wIndicator) return;
		
		m_wIndicator.SetColor(color);
		
		GetGame().GetCallqueue().CallLater(ResetIndicatorColor, 200, false);
	}
	
	protected void ResetIndicatorColor()
	{
		if (m_wIndicator)
			m_wIndicator.SetColor(COLOR_NORMAL);
	}
	
	protected void PlaySound(string soundName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.PlayCommonSoundLocally(soundName);
	}
	
	bool IsActive() { return m_bIsActive; }
	int GetCurrentRound() { return m_iCurrentRound; }
	int GetRequiredRounds() { return m_iRequiredRounds; }
	float GetTimeRemaining() { return m_fTimeRemaining; }
}
