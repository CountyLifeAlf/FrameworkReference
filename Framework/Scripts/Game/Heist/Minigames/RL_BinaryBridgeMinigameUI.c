class RL_BinaryBridgeMinigameUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wTitle;
	protected TextWidget m_wTargetValue;
	protected TextWidget m_wCurrentValueText;
	protected TextWidget m_wPacketsText;
	protected TextWidget m_wFeedbackText;
	protected ImageWidget m_wTimerBar;
	
	protected ref array<Widget> m_aBitContainers = {};
	protected ref array<ImageWidget> m_aBitBackgrounds = {};
	protected ref array<ImageWidget> m_aBitBorders = {};
	protected ref array<TextWidget> m_aBitValues = {};
	protected ref array<TextWidget> m_aBitWeights = {};
	
	protected SCR_InputButtonComponent m_ToggleButton;
	protected SCR_InputButtonComponent m_CancelButton;
	
	protected bool m_bIsActive = false;
	protected int m_iCursorPosition = 0;
	protected int m_iCurrentValue = 0;
	protected int m_iTargetValue = 0;
	protected int m_iPacketsCompleted = 0;
	protected int m_iPacketsRequired = 4;
	protected float m_fTimeRemaining = 35;
	protected float m_fMaxTime = 35;
	
	protected int m_iNumBits = 6;
	protected bool m_bShowWeights = true;
	
	protected ref array<int> m_aBitStates = {};
	
	protected const float UPDATE_INTERVAL = 0.016;
	
	protected static const ref Color COLOR_SUCCESS = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_FAIL = new Color(0.8, 0.2, 0.0, 1.0);
	protected static const ref Color COLOR_NORMAL = new Color(1.0, 1.0, 1.0, 1.0);
	protected static const ref Color COLOR_BIT_ON = new Color(0.2, 0.8, 1.0, 1.0);
	protected static const ref Color COLOR_BIT_OFF = new Color(0.6, 0.6, 0.6, 1.0);
	protected static const ref Color COLOR_CURSOR = new Color(1.0, 0.8, 0.0, 1.0);
	protected static const ref Color COLOR_CURSOR_BG = new Color(0.3, 0.25, 0.0, 1.0);
	protected static const ref Color COLOR_BIT_BG = new Color(0.15, 0.15, 0.15, 1.0);
	protected static const ref Color COLOR_BORDER_DEFAULT = new Color(0.3, 0.3, 0.3, 1.0);
	protected static const ref Color COLOR_MATCH = new Color(0.0, 1.0, 0.4, 1.0);
	
	ref ScriptInvoker m_OnComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();
	ref ScriptInvoker m_OnCancel = new ScriptInvoker();
	
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wTargetValue = TextWidget.Cast(m_wRoot.FindAnyWidget("TargetValue"));
		m_wCurrentValueText = TextWidget.Cast(m_wRoot.FindAnyWidget("CurrentValueText"));
		m_wPacketsText = TextWidget.Cast(m_wRoot.FindAnyWidget("PacketsText"));
		m_wFeedbackText = TextWidget.Cast(m_wRoot.FindAnyWidget("FeedbackText"));
		m_wTimerBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("TimerBar"));
		
		for (int i = 5; i >= 0; i--)
		{
			string containerName = string.Format("Bit%1Container", i);
			string bgName = string.Format("Bit%1Background", i);
			string borderName = string.Format("Bit%1Border", i);
			string valueName = string.Format("Bit%1Value", i);
			string weightName = string.Format("Bit%1Weight", i);
			
			Widget container = m_wRoot.FindAnyWidget(containerName);
			m_aBitContainers.Insert(container);
			m_aBitBackgrounds.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget(bgName)));
			m_aBitBorders.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget(borderName)));
			m_aBitValues.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget(valueName)));
			m_aBitWeights.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget(weightName)));
		}
		
		m_aBitStates.Clear();
		for (int i = 0; i < 6; i++)
		{
			m_aBitStates.Insert(0);
		}
		
		m_ToggleButton = SCR_InputButtonComponent.GetInputButtonComponent("ToggleButton", m_wRoot);
		m_CancelButton = SCR_InputButtonComponent.GetInputButtonComponent("CancelButton", m_wRoot);
		
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		GetGame().GetInputManager().AddActionListener("MenuLeft", EActionTrigger.DOWN, OnMoveLeftPressed);
		GetGame().GetInputManager().AddActionListener("MenuRight", EActionTrigger.DOWN, OnMoveRightPressed);
		GetGame().GetInputManager().AddActionListener("MenuSelect", EActionTrigger.DOWN, OnTogglePressed);
		
		StartGame();
	}
	
	override void OnMenuClose()
	{
		StopGame();
		
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		GetGame().GetInputManager().RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnMoveLeftPressed);
		GetGame().GetInputManager().RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnMoveRightPressed);
		GetGame().GetInputManager().RemoveActionListener("MenuSelect", EActionTrigger.DOWN, OnTogglePressed);
	}
	
	void Configure(int numBits, int packetsRequired, float timeLimit, bool showWeights)
	{
		m_iNumBits = Math.Clamp(numBits, 4, 6);
		m_iPacketsRequired = packetsRequired;
		m_fMaxTime = timeLimit;
		m_fTimeRemaining = timeLimit;
		m_bShowWeights = showWeights;
	}
	
	void ConfigureByDifficulty(int difficulty)
	{
		switch (difficulty)
		{
			case 0:
				Configure(4, 3, 45, true);
				break;
			case 1:
				Configure(5, 4, 35, true);
				break;
			case 2:
				Configure(6, 5, 25, false);
				break;
			default:
				Configure(5, 4, 35, true);
				break;
		}
	}
	
	protected void StartGame()
	{
		m_bIsActive = true;
		m_iPacketsCompleted = 0;
		m_fTimeRemaining = m_fMaxTime;
		m_iCursorPosition = m_iNumBits - 1;
		
		UpdateBitVisibility();
		
		ResetBits();
		
		GenerateNewTarget();
		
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
		
		UpdateTimerBar();
	}
	
	protected void UpdateBitVisibility()
	{
		for (int i = 0; i < 6; i++)
		{
			int bitIndex = 5 - i;
			Widget container = m_aBitContainers[i];
			if (container)
			{
				bool visible = bitIndex < m_iNumBits;
				container.SetVisible(visible);
			}
			
			TextWidget weightWidget = m_aBitWeights[i];
			if (weightWidget)
			{
				weightWidget.SetVisible(m_bShowWeights);
			}
		}
	}
	
	protected void ResetBits()
	{
		for (int i = 0; i < 6; i++)
		{
			m_aBitStates[i] = 0;
		}
		m_iCurrentValue = 0;
	}
	
	protected void GenerateNewTarget()
	{
		int maxValue = (1 << m_iNumBits) - 1;
		m_iTargetValue = Math.RandomInt(1, maxValue + 1);
		
		if (m_wTargetValue)
			m_wTargetValue.SetText(m_iTargetValue.ToString());
	}
	
	protected void CalculateCurrentValue()
	{
		m_iCurrentValue = 0;
		for (int i = 0; i < m_iNumBits; i++)
		{
			if (m_aBitStates[i] == 1)
			{
				m_iCurrentValue += (1 << i);
			}
		}
	}
	
	protected void UpdateUI()
	{
		if (m_wPacketsText)
			m_wPacketsText.SetText(string.Format("Packets: %1/%2", m_iPacketsCompleted, m_iPacketsRequired));
		
		if (m_wCurrentValueText)
		{
			m_wCurrentValueText.SetText(string.Format("= %1", m_iCurrentValue));
			
			if (m_iCurrentValue == m_iTargetValue)
				m_wCurrentValueText.SetColor(COLOR_MATCH);
			else
				m_wCurrentValueText.SetColor(COLOR_NORMAL);
		}
		
		UpdateBitDisplays();
		
		UpdateTimerBar();
	}
	
	protected void UpdateTimerBar()
	{
		if (m_wTimerBar)
			m_wTimerBar.SetMaskProgress(1.0 - (m_fTimeRemaining / m_fMaxTime));
	}
	
	protected void UpdateBitDisplays()
	{
		for (int i = 0; i < 6; i++)
		{
			int bitIndex = 5 - i;
			
			if (bitIndex >= m_iNumBits)
				continue;
			
			TextWidget valueWidget = m_aBitValues[i];
			if (valueWidget)
			{
				valueWidget.SetText(m_aBitStates[bitIndex].ToString());
				
				if (m_aBitStates[bitIndex] == 1)
					valueWidget.SetColor(COLOR_BIT_ON);
				else
					valueWidget.SetColor(COLOR_BIT_OFF);
			}
			
			ImageWidget bgWidget = m_aBitBackgrounds[i];
			ImageWidget borderWidget = m_aBitBorders[i];
			
			if (bitIndex == m_iCursorPosition)
			{
				if (bgWidget)
					bgWidget.SetColor(COLOR_CURSOR_BG);
				if (borderWidget)
					borderWidget.SetColor(COLOR_CURSOR);
			}
			else
			{
				if (bgWidget)
					bgWidget.SetColor(COLOR_BIT_BG);
				if (borderWidget)
					borderWidget.SetColor(COLOR_BORDER_DEFAULT);
			}
		}
	}
	
	protected void OnMoveLeftPressed()
	{
		if (!m_bIsActive) return;
		
		m_iCursorPosition++;
		if (m_iCursorPosition >= m_iNumBits)
			m_iCursorPosition = 0;
		
		PlaySound("SOUND_HEIST_MINIGAME_MOVE");
		UpdateBitDisplays();
	}
	
	protected void OnMoveRightPressed()
	{
		if (!m_bIsActive) return;
		
		m_iCursorPosition--;
		if (m_iCursorPosition < 0)
			m_iCursorPosition = m_iNumBits - 1;
		
		PlaySound("SOUND_HEIST_MINIGAME_MOVE");
		UpdateBitDisplays();
	}
	
	protected void OnTogglePressed()
	{
		if (!m_bIsActive) return;
		
		if (m_aBitStates[m_iCursorPosition] == 0)
			m_aBitStates[m_iCursorPosition] = 1;
		else
			m_aBitStates[m_iCursorPosition] = 0;
		
		CalculateCurrentValue();
		
		PlaySound("SOUND_HEIST_MINIGAME_TOGGLE");
		UpdateUI();
		
		CheckForMatch();
	}
	
	protected void CheckForMatch()
	{
		if (m_iCurrentValue == m_iTargetValue)
		{
			OnPacketDecrypted();
		}
	}
	
	protected void OnPacketDecrypted()
	{
		m_iPacketsCompleted++;
		
		ShowFeedback("DECRYPTED!", COLOR_SUCCESS);
		FlashAllBits(COLOR_SUCCESS);
		PlaySound("SOUND_HEIST_MINIGAME_SUCCESS");
		
		if (m_iPacketsCompleted >= m_iPacketsRequired)
		{
			OnGameWin();
		}
		else
		{
			GetGame().GetCallqueue().CallLater(PrepareNextPacket, 500, false);
		}
	}
	
	protected void PrepareNextPacket()
	{
		ResetBits();
		GenerateNewTarget();
		m_iCursorPosition = m_iNumBits - 1;
		UpdateUI();
	}
	
	protected void OnTimerExpired()
	{
		StopGame();
		ShowFeedback("ACCESS DENIED", COLOR_FAIL);
		PlaySound("SOUND_HEIST_MINIGAME_TIMEOUT");
		
		GetGame().GetCallqueue().CallLater(DoFail, 1500, false);
	}
	
	protected void OnGameWin()
	{
		StopGame();
		ShowFeedback("ACCESS GRANTED!", COLOR_SUCCESS);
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
	
	protected void FlashAllBits(Color color)
	{
		for (int i = 0; i < 6; i++)
		{
			int bitIndex = 5 - i;
			if (bitIndex >= m_iNumBits)
				continue;
			
			ImageWidget borderWidget = m_aBitBorders[i];
			if (borderWidget)
				borderWidget.SetColor(color);
		}
		
		GetGame().GetCallqueue().CallLater(ResetBitColors, 200, false);
	}
	
	protected void ResetBitColors()
	{
		UpdateBitDisplays();
	}
	
	protected void PlaySound(string soundName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.PlayCommonSoundLocally(soundName);
	}
	
	bool IsActive() { return m_bIsActive; }
	int GetPacketsCompleted() { return m_iPacketsCompleted; }
	int GetPacketsRequired() { return m_iPacketsRequired; }
	float GetTimeRemaining() { return m_fTimeRemaining; }
	int GetCurrentValue() { return m_iCurrentValue; }
	int GetTargetValue() { return m_iTargetValue; }
}
