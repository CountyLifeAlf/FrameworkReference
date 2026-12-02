class RL_TemperatureBalanceMinigameUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wTitle;
	protected TextWidget m_wStabilizeText;
	protected TextWidget m_wFeedbackText;
	protected ImageWidget m_wTimerBar;
	protected ImageWidget m_wStabilizeBar;
	
	protected ImageWidget m_wPressureBackground;
	protected ImageWidget m_wPressureSafeZone;
	protected ImageWidget m_wPressureIndicator;
	
	protected ImageWidget m_wTemperatureBackground;
	protected ImageWidget m_wTemperatureSafeZone;
	protected ImageWidget m_wTemperatureIndicator;
	
	protected SCR_InputButtonComponent m_CoolButton;
	protected SCR_InputButtonComponent m_VentButton;
	protected SCR_InputButtonComponent m_CancelButton;
	
	protected bool m_bIsActive = false;
	protected float m_fPressure = 0.5;
	protected float m_fTemperature = 0.5;
	protected float m_fStabilizeTime = 0;
	protected float m_fTimeRemaining = 16;
	protected float m_fMaxTime = 16;
	
	protected bool m_bCoolingActive = false;
	protected bool m_bVentingActive = false;
	
	protected float m_fSafeZoneSize = 0.3;
	protected float m_fSafeZoneCenter = 0.5;
	protected float m_fDriftSpeed = 0.08;
	protected float m_fCoolRate = 0.5;
	protected float m_fVentRate = 0.5;
	protected float m_fRequiredStableTime = 4.5;
	protected float m_fSpikeChance = 0.15;
	
	protected const float GAUGE_HEIGHT = 180;
	protected const float INDICATOR_HEIGHT = 6;
	protected const float UPDATE_INTERVAL = 0.016;
	
	protected static const ref Color COLOR_SAFE = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_WARNING = new Color(0.9, 0.7, 0.0, 1.0);
	protected static const ref Color COLOR_DANGER = new Color(0.8, 0.2, 0.0, 1.0);
	protected static const ref Color COLOR_NORMAL = new Color(1.0, 1.0, 1.0, 1.0);
	protected static const ref Color COLOR_STABILIZING = new Color(0.2, 0.8, 0.3, 1.0);
	
	ref ScriptInvoker m_OnComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();
	ref ScriptInvoker m_OnCancel = new ScriptInvoker();
	
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wStabilizeText = TextWidget.Cast(m_wRoot.FindAnyWidget("StabilizeText"));
		m_wFeedbackText = TextWidget.Cast(m_wRoot.FindAnyWidget("FeedbackText"));
		m_wTimerBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("TimerBar"));
		m_wStabilizeBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("StabilizeBar"));
		
		m_wPressureBackground = ImageWidget.Cast(m_wRoot.FindAnyWidget("PressureBackground"));
		m_wPressureSafeZone = ImageWidget.Cast(m_wRoot.FindAnyWidget("PressureSafeZone"));
		m_wPressureIndicator = ImageWidget.Cast(m_wRoot.FindAnyWidget("PressureIndicator"));
		
		m_wTemperatureBackground = ImageWidget.Cast(m_wRoot.FindAnyWidget("TemperatureBackground"));
		m_wTemperatureSafeZone = ImageWidget.Cast(m_wRoot.FindAnyWidget("TemperatureSafeZone"));
		m_wTemperatureIndicator = ImageWidget.Cast(m_wRoot.FindAnyWidget("TemperatureIndicator"));
		
		m_CoolButton = SCR_InputButtonComponent.GetInputButtonComponent("CoolButton", m_wRoot);
		if (m_CoolButton)
			m_CoolButton.m_OnActivated.Insert(OnCoolPressed);
		
		m_VentButton = SCR_InputButtonComponent.GetInputButtonComponent("VentButton", m_wRoot);
		if (m_VentButton)
			m_VentButton.m_OnActivated.Insert(OnVentPressed);
		
		m_CancelButton = SCR_InputButtonComponent.GetInputButtonComponent("CancelButton", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnCancelPressed);
		
		GetGame().GetInputManager().AddActionListener("MenuLeft", EActionTrigger.DOWN, OnCoolDown);
		GetGame().GetInputManager().AddActionListener("MenuLeft", EActionTrigger.UP, OnCoolUp);
		GetGame().GetInputManager().AddActionListener("MenuRight", EActionTrigger.DOWN, OnVentDown);
		GetGame().GetInputManager().AddActionListener("MenuRight", EActionTrigger.UP, OnVentUp);
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		GetGame().GetInputManager().ActivateContext("MenuContext");
		
		StartGame();
	}
	
	override void OnMenuClose()
	{
		StopGame();
		
		GetGame().GetInputManager().RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnCoolDown);
		GetGame().GetInputManager().RemoveActionListener("MenuLeft", EActionTrigger.UP, OnCoolUp);
		GetGame().GetInputManager().RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnVentDown);
		GetGame().GetInputManager().RemoveActionListener("MenuRight", EActionTrigger.UP, OnVentUp);
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		
		if (m_CoolButton)
			m_CoolButton.m_OnActivated.Remove(OnCoolPressed);
		if (m_VentButton)
			m_VentButton.m_OnActivated.Remove(OnVentPressed);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnCancelPressed);
	}
	
	void Configure(float safeZoneSize, float driftSpeed, float requiredStableTime, float timeLimit, float spikeChance = 0)
	{
		m_fSafeZoneSize = safeZoneSize;
		m_fDriftSpeed = driftSpeed;
		m_fRequiredStableTime = requiredStableTime;
		m_fMaxTime = timeLimit;
		m_fSpikeChance = spikeChance;
		m_fTimeRemaining = timeLimit;
		UpdateSafeZoneVisuals();
	}
	
	protected void StartGame()
	{
		m_bIsActive = true;
		m_fStabilizeTime = 0;
		m_fTimeRemaining = m_fMaxTime;
		m_bCoolingActive = false;
		m_bVentingActive = false;
		
		m_fPressure = Math.RandomFloat(0.3, 0.7);
		m_fTemperature = Math.RandomFloat(0.3, 0.7);
		
		Print(string.Format("[TempBalance] StartGame - Pressure: %1, Temperature: %2", m_fPressure, m_fTemperature));
		Print(string.Format("[TempBalance] Widgets - PressureIndicator: %1, TempIndicator: %2, TimerBar: %3", 
			m_wPressureIndicator != null, m_wTemperatureIndicator != null, m_wTimerBar != null));
		
		UpdateSafeZoneVisuals();
		
		UpdateUI();
		ClearFeedback();
		
		GetGame().GetCallqueue().CallLater(GameLoop, UPDATE_INTERVAL * 1000, true);
	}
	
	protected void StopGame()
	{
		m_bIsActive = false;
		m_bCoolingActive = false;
		m_bVentingActive = false;
		GetGame().GetCallqueue().Remove(GameLoop);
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
		
		ApplyDrift();
		
		ApplyPlayerInput();
		
		ApplyRandomSpikes();
		
		m_fPressure = Math.Clamp(m_fPressure, 0.0, 1.0);
		m_fTemperature = Math.Clamp(m_fTemperature, 0.0, 1.0);
		
		if (m_fPressure <= 0.02 || m_fPressure >= 0.98 || m_fTemperature <= 0.02 || m_fTemperature >= 0.98)
		{
			OnCriticalFailure();
			return;
		}
		
		UpdateStabilization();
		
		UpdateUI();
	}
	
	protected void ApplyDrift()
	{
		m_fPressure += m_fDriftSpeed * UPDATE_INTERVAL;
		m_fTemperature += m_fDriftSpeed * UPDATE_INTERVAL;
	}
	
	protected void ApplyPlayerInput()
	{
		if (m_bCoolingActive)
		{
			m_fTemperature -= m_fCoolRate * UPDATE_INTERVAL;
			m_fPressure -= (m_fCoolRate * 0.5) * UPDATE_INTERVAL;
		}
		
		if (m_bVentingActive)
		{
			m_fPressure -= m_fVentRate * UPDATE_INTERVAL;
			m_fTemperature += (m_fVentRate * 0.3) * UPDATE_INTERVAL;
		}
	}
	
	protected void ApplyRandomSpikes()
	{
		if (m_fSpikeChance <= 0) return;
		
		if (Math.RandomFloat(0, 1) < m_fSpikeChance * UPDATE_INTERVAL)
		{
			if (Math.RandomInt(0, 2) == 0)
			{
				m_fPressure += Math.RandomFloat(0.05, 0.15);
				ShowFeedback("PRESSURE SPIKE!", COLOR_WARNING);
			}
			else
			{
				m_fTemperature += Math.RandomFloat(0.05, 0.15);
				ShowFeedback("TEMP SPIKE!", COLOR_WARNING);
			}
			PlaySound("SOUND_HEIST_MINIGAME_WARNING");
		}
	}
	
	protected void UpdateStabilization()
	{
		bool pressureInZone = IsInSafeZone(m_fPressure);
		bool temperatureInZone = IsInSafeZone(m_fTemperature);
		
		if (pressureInZone && temperatureInZone)
		{
			m_fStabilizeTime += UPDATE_INTERVAL;
			
			if (m_wFeedbackText)
			{
				m_wFeedbackText.SetText("STABILIZING...");
				m_wFeedbackText.SetColor(COLOR_STABILIZING);
			}
			
			if (m_fStabilizeTime >= m_fRequiredStableTime)
			{
				OnGameWin();
				return;
			}
		}
		else
		{
			if (m_fStabilizeTime > 0)
			{
				m_fStabilizeTime = Math.Max(0, m_fStabilizeTime - UPDATE_INTERVAL * 2);
				ShowFeedback("WARNING!", COLOR_WARNING);
			}
		}
	}
	
	protected bool IsInSafeZone(float value)
	{
		float safeMin = m_fSafeZoneCenter - (m_fSafeZoneSize / 2);
		float safeMax = m_fSafeZoneCenter + (m_fSafeZoneSize / 2);
		return value >= safeMin && value <= safeMax;
	}
	
	protected void UpdateSafeZoneVisuals()
	{
		float safeZoneHeight = GAUGE_HEIGHT * m_fSafeZoneSize;
		float safeZoneTop = GAUGE_HEIGHT * (1.0 - m_fSafeZoneCenter - m_fSafeZoneSize / 2);
		
		Print(string.Format("[TempBalance] SafeZone - Height: %1, Top: %2, Center: %3, Size: %4", safeZoneHeight, safeZoneTop, m_fSafeZoneCenter, m_fSafeZoneSize));
		
		if (m_wPressureSafeZone)
		{
			m_wPressureSafeZone.SetSize(80, safeZoneHeight);
			OverlaySlot.SetPadding(m_wPressureSafeZone, 0, safeZoneTop, 0, 0);
		}
		
		if (m_wTemperatureSafeZone)
		{
			m_wTemperatureSafeZone.SetSize(80, safeZoneHeight);
			OverlaySlot.SetPadding(m_wTemperatureSafeZone, 0, safeZoneTop, 0, 0);
		}
	}
	
	protected void UpdateUI()
	{
		if (m_wTimerBar)
			m_wTimerBar.SetMaskProgress(1.0 - (m_fTimeRemaining / m_fMaxTime));
		
		if (m_wStabilizeBar)
			m_wStabilizeBar.SetMaskProgress(1.0 - (m_fStabilizeTime / m_fRequiredStableTime));
		
		if (m_wStabilizeText)
			m_wStabilizeText.SetText(string.Format("Stabilize: %1 sec", m_fStabilizeTime.ToString(1, 1)));
		
		if (m_wPressureIndicator)
		{
			float pressureY = GAUGE_HEIGHT * (1.0 - m_fPressure) - (INDICATOR_HEIGHT / 2);
			pressureY = Math.Clamp(pressureY, 0, GAUGE_HEIGHT - INDICATOR_HEIGHT);
			OverlaySlot.SetPadding(m_wPressureIndicator, 0, pressureY, 0, 0);
			
			m_wPressureIndicator.SetColor(GetIndicatorColor(m_fPressure));
		}
		
		if (m_wTemperatureIndicator)
		{
			float tempY = GAUGE_HEIGHT * (1.0 - m_fTemperature) - (INDICATOR_HEIGHT / 2);
			tempY = Math.Clamp(tempY, 0, GAUGE_HEIGHT - INDICATOR_HEIGHT);
			OverlaySlot.SetPadding(m_wTemperatureIndicator, 0, tempY, 0, 0);
			
			m_wTemperatureIndicator.SetColor(GetIndicatorColor(m_fTemperature));
		}
	}
	
	protected Color GetIndicatorColor(float value)
	{
		if (IsInSafeZone(value))
			return COLOR_SAFE;
		
		float safeMin = m_fSafeZoneCenter - (m_fSafeZoneSize / 2);
		float safeMax = m_fSafeZoneCenter + (m_fSafeZoneSize / 2);
		float warningMargin = 0.15;
		
		if (value >= safeMin - warningMargin && value <= safeMax + warningMargin)
			return COLOR_WARNING;
		
		return COLOR_DANGER;
	}
	
	protected void OnCoolPressed()
	{
		if (!m_bIsActive) return;
		m_fTemperature -= m_fCoolRate * 0.1;
		m_fPressure -= m_fCoolRate * 0.05;
	}
	
	protected void OnVentPressed()
	{
		if (!m_bIsActive) return;
		m_fPressure -= m_fVentRate * 0.1;
		m_fTemperature += m_fVentRate * 0.03;
	}
	
	protected void OnCoolDown()
	{
		m_bCoolingActive = true;
	}
	
	protected void OnCoolUp()
	{
		m_bCoolingActive = false;
	}
	
	protected void OnVentDown()
	{
		m_bVentingActive = true;
	}
	
	protected void OnVentUp()
	{
		m_bVentingActive = false;
	}
	
	protected void OnCriticalFailure()
	{
		StopGame();
		
		string failMessage;
		if (m_fPressure <= 0.02)
			failMessage = "PRESSURE CRITICAL LOW!";
		else if (m_fPressure >= 0.98)
			failMessage = "PRESSURE OVERLOAD!";
		else if (m_fTemperature <= 0.02)
			failMessage = "SYSTEM FROZEN!";
		else
			failMessage = "OVERHEAT!";
		
		ShowFeedback(failMessage, COLOR_DANGER);
		PlaySound("SOUND_HEIST_MINIGAME_FAIL");
		
		GetGame().GetCallqueue().CallLater(DoFail, 1500, false);
	}
	
	protected void OnTimerExpired()
	{
		StopGame();
		ShowFeedback("TIME'S UP!", COLOR_DANGER);
		PlaySound("SOUND_HEIST_MINIGAME_TIMEOUT");
		
		GetGame().GetCallqueue().CallLater(DoFail, 1500, false);
	}
	
	protected void OnGameWin()
	{
		StopGame();
		ShowFeedback("SYSTEM STABLE!", COLOR_SAFE);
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
		
		if (text != "STABILIZING...")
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
	float GetPressure() { return m_fPressure; }
	float GetTemperature() { return m_fTemperature; }
	float GetStabilizeTime() { return m_fStabilizeTime; }
	float GetRequiredStableTime() { return m_fRequiredStableTime; }
	float GetTimeRemaining() { return m_fTimeRemaining; }
}
