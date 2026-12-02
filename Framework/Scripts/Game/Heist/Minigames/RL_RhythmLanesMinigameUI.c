enum RL_RhythmHitResult
{
	MISS = 0,
	OK = 1,
	GOOD = 2,
	PERFECT = 3
}

class RL_RhythmNote
{
	int m_iLane;           // 0, 1, or 2
	float m_fPosition;     // 0.0 = spawn point (top), 1.0 = hit zone, >1.0 = past
	bool m_bHit;           // Whether the note has been hit
	bool m_bMissed;        // Whether the note has passed without being hit
	Widget m_wWidget;      // Visual widget for this note
	
	void RL_RhythmNote(int lane, float position)
	{
		m_iLane = lane;
		m_fPosition = position;
		m_bHit = false;
		m_bMissed = false;
		m_wWidget = null;
	}
}

class RL_FloatingFeedback
{
	TextWidget m_wWidget;
	float m_fLifetime;
	float m_fMaxLifetime;    // Total lifetime before removal
	float m_fStartY;         // Starting Y position
	float m_fTravelDistance; // How far to travel (negative = up)
	
	void RL_FloatingFeedback(TextWidget widget, float startY)
	{
		m_wWidget = widget;
		m_fLifetime = 0;
		m_fMaxLifetime = 0.8;
		m_fStartY = startY;
		m_fTravelDistance = -50;
	}
}

class RL_RhythmLanesMinigameUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected TextWidget m_wTitle;
	protected TextWidget m_wScoreText;
	protected TextWidget m_wComboText;
	protected TextWidget m_wFeedbackText;
	protected ImageWidget m_wTimerBar;
	
	protected Widget m_wLane0Container;
	protected Widget m_wLane1Container;
	protected Widget m_wLane2Container;
	
	protected ImageWidget m_wHitZone0;
	protected ImageWidget m_wHitZone1;
	protected ImageWidget m_wHitZone2;
	
	protected Widget m_wLane0Overlay;
	protected Widget m_wLane1Overlay;
	protected Widget m_wLane2Overlay;
	
	protected ref array<ref RL_FloatingFeedback> m_aFloatingFeedbacks = {};
	
	protected SCR_InputButtonComponent m_Lane0Button;
	protected SCR_InputButtonComponent m_Lane1Button;
	protected SCR_InputButtonComponent m_Lane2Button;
	protected SCR_InputButtonComponent m_CancelButton;
	
	protected bool m_bIsActive = false;
	protected int m_iScore = 0;
	protected int m_iCombo = 0;
	protected int m_iMaxCombo = 0;
	protected int m_iNotesHit = 0;
	protected int m_iTotalNotes = 0;
	protected int m_iPerfectCount = 0;
	protected int m_iGoodCount = 0;
	protected int m_iOkCount = 0;
	protected int m_iMissCount = 0;
	protected float m_fTimeRemaining = 30;
	protected float m_fMaxTime = 30;
	
	protected ref array<ref RL_RhythmNote> m_aNotes = {};
	protected float m_fNoteSpawnTimer = 0;
	protected float m_fNoteSpeed = 0.8;  // How fast notes travel (0-1 per second)
	protected float m_fSpawnInterval = 0.6;  // Time between note spawns
	
	protected const float HIT_PERFECT_WINDOW = 0.04;  // Within 4%
	protected const float HIT_GOOD_WINDOW = 0.08;     // Within 8%
	protected const float HIT_OK_WINDOW = 0.12;       // Within 12%
	protected const float HIT_MISS_THRESHOLD = 1.15;  // Past this, auto miss
	
	protected const int SCORE_PERFECT = 100;
	protected const int SCORE_GOOD = 50;
	protected const int SCORE_OK = 25;
	protected const int SCORE_MISS_PENALTY = 25;       // Points lost on miss
	protected const int SCORE_EMPTY_PRESS_PENALTY = 10; // Points lost on pressing with no note
	protected const float COMBO_MULTIPLIER = 0.1;  // 10% bonus per combo
	
	protected const float LANE_HEIGHT = 420;
	protected const float NOTE_HEIGHT = 30;
	protected const float NOTE_WIDTH = 50;
	protected const float UPDATE_INTERVAL = 0.016;
	
	protected static const ref Color COLOR_PERFECT = new Color(1.0, 0.0, 0.8, 1.0);    // Hot Pink
	protected static const ref Color COLOR_GOOD = new Color(0.0, 1.0, 0.6, 1.0);       // Neon Cyan/Green
	protected static const ref Color COLOR_OK = new Color(1.0, 0.8, 0.0, 1.0);         // Bright Yellow
	protected static const ref Color COLOR_MISS = new Color(0.6, 0.0, 0.0, 1.0);       // Dark Red
	protected static const ref Color COLOR_NORMAL = new Color(1.0, 1.0, 1.0, 1.0);
	protected static const ref Color COLOR_NOTE_LANE0 = new Color(1.0, 0.2, 0.6, 1.0); // Hot Pink arrow
	protected static const ref Color COLOR_NOTE_LANE1 = new Color(0.2, 1.0, 0.8, 1.0); // Cyan arrow
	protected static const ref Color COLOR_NOTE_LANE2 = new Color(0.8, 0.4, 1.0, 1.0); // Purple arrow

	protected static const ref Color COLOR_HITZONE_LANE0 = new Color(1.0, 0.2, 0.6, 0.5);        // Pink
	protected static const ref Color COLOR_HITZONE_LANE1 = new Color(0.2, 1.0, 0.8, 0.5);        // Cyan
	protected static const ref Color COLOR_HITZONE_LANE2 = new Color(0.8, 0.4, 1.0, 0.5);        // Purple
	protected static const ref Color COLOR_HITZONE_LANE0_ACTIVE = new Color(1.0, 0.4, 0.7, 1.0); // Bright Pink
	protected static const ref Color COLOR_HITZONE_LANE1_ACTIVE = new Color(0.4, 1.0, 0.9, 1.0); // Bright Cyan
	protected static const ref Color COLOR_HITZONE_LANE2_ACTIVE = new Color(0.9, 0.5, 1.0, 1.0); // Bright Purple
	
	ref ScriptInvoker m_OnComplete = new ScriptInvoker();
	ref ScriptInvoker m_OnCancel = new ScriptInvoker();
	
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;
		
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wScoreText = TextWidget.Cast(m_wRoot.FindAnyWidget("ScoreText"));
		m_wComboText = TextWidget.Cast(m_wRoot.FindAnyWidget("ComboText"));
		m_wFeedbackText = TextWidget.Cast(m_wRoot.FindAnyWidget("FeedbackText"));
		m_wTimerBar = ImageWidget.Cast(m_wRoot.FindAnyWidget("TimerBar"));
		
		m_wLane0Container = m_wRoot.FindAnyWidget("Lane0Container");
		m_wLane1Container = m_wRoot.FindAnyWidget("Lane1Container");
		m_wLane2Container = m_wRoot.FindAnyWidget("Lane2Container");
		
		m_wHitZone0 = ImageWidget.Cast(m_wRoot.FindAnyWidget("HitZone0"));
		m_wHitZone1 = ImageWidget.Cast(m_wRoot.FindAnyWidget("HitZone1"));
		m_wHitZone2 = ImageWidget.Cast(m_wRoot.FindAnyWidget("HitZone2"));
		
		m_wLane0Overlay = m_wRoot.FindAnyWidget("Lane0Overlay");
		m_wLane1Overlay = m_wRoot.FindAnyWidget("Lane1Overlay");
		m_wLane2Overlay = m_wRoot.FindAnyWidget("Lane2Overlay");
		
		m_Lane0Button = SCR_InputButtonComponent.GetInputButtonComponent("Lane0Button", m_wRoot);
		if (m_Lane0Button)
			m_Lane0Button.m_OnActivated.Insert(OnLane0Pressed);
		
		m_Lane1Button = SCR_InputButtonComponent.GetInputButtonComponent("Lane1Button", m_wRoot);
		if (m_Lane1Button)
			m_Lane1Button.m_OnActivated.Insert(OnLane1Pressed);
		
		m_Lane2Button = SCR_InputButtonComponent.GetInputButtonComponent("Lane2Button", m_wRoot);
		if (m_Lane2Button)
			m_Lane2Button.m_OnActivated.Insert(OnLane2Pressed);
		
		m_CancelButton = SCR_InputButtonComponent.GetInputButtonComponent("CancelButton", m_wRoot);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Insert(OnCancelPressed);
		
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		GetGame().GetInputManager().AddActionListener("MenuLeft", EActionTrigger.DOWN, OnLane0Pressed);
		GetGame().GetInputManager().AddActionListener("MenuDown", EActionTrigger.DOWN, OnLane1Pressed);
		GetGame().GetInputManager().AddActionListener("MenuRight", EActionTrigger.DOWN, OnLane2Pressed);
		
		StartGame();
	}
	
	override void OnMenuClose()
	{
		StopGame();
		
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		GetGame().GetInputManager().RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnLane0Pressed);
		GetGame().GetInputManager().RemoveActionListener("MenuDown", EActionTrigger.DOWN, OnLane1Pressed);
		GetGame().GetInputManager().RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnLane2Pressed);
		
		if (m_Lane0Button)
			m_Lane0Button.m_OnActivated.Remove(OnLane0Pressed);
		if (m_Lane1Button)
			m_Lane1Button.m_OnActivated.Remove(OnLane1Pressed);
		if (m_Lane2Button)
			m_Lane2Button.m_OnActivated.Remove(OnLane2Pressed);
		if (m_CancelButton)
			m_CancelButton.m_OnActivated.Remove(OnCancelPressed);
	}
	
	void Configure(float noteSpeed, float spawnInterval, float timeLimit)
	{
		m_fNoteSpeed = noteSpeed;
		m_fSpawnInterval = spawnInterval;
		m_fMaxTime = timeLimit;
		m_fTimeRemaining = timeLimit;
	}
	
	void ConfigureByDifficulty(int difficulty)
	{
		switch (difficulty)
		{
			case 0:
				Configure(0.6, 0.8, 35);
				break;
			case 1:
				Configure(0.8, 0.6, 30);
				break;
			case 2:
				Configure(1.0, 0.45, 25);
				break;
			default:
				Configure(0.8, 0.6, 30);
				break;
		}
	}
	
	protected void StartGame()
	{
		m_bIsActive = true;
		m_iScore = 0;
		m_iCombo = 0;
		m_iMaxCombo = 0;
		m_iNotesHit = 0;
		m_iTotalNotes = 0;
		m_iPerfectCount = 0;
		m_iGoodCount = 0;
		m_iOkCount = 0;
		m_iMissCount = 0;
		m_fTimeRemaining = m_fMaxTime;
		m_fNoteSpawnTimer = 0;
		
		ClearAllNotes();
		
		if (m_wHitZone0) m_wHitZone0.SetColor(COLOR_HITZONE_LANE0);
		if (m_wHitZone1) m_wHitZone1.SetColor(COLOR_HITZONE_LANE1);
		if (m_wHitZone2) m_wHitZone2.SetColor(COLOR_HITZONE_LANE2);
		
		UpdateUI();
		ClearFeedback();
		ClearAllFloatingFeedbacks();
		
		GetGame().GetCallqueue().CallLater(GameLoop, UPDATE_INTERVAL * 1000, true);
	}
	
	protected void StopGame()
	{
		m_bIsActive = false;
		GetGame().GetCallqueue().Remove(GameLoop);
		
		ClearAllNotes();
		ClearAllFloatingFeedbacks();
	}
	
	protected void ClearAllNotes()
	{
		foreach (RL_RhythmNote note : m_aNotes)
		{
			if (note && note.m_wWidget)
			{
				note.m_wWidget.RemoveFromHierarchy();
			}
		}
		m_aNotes.Clear();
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
		
		m_fNoteSpawnTimer += UPDATE_INTERVAL;
		if (m_fNoteSpawnTimer >= m_fSpawnInterval)
		{
			SpawnNote();
			m_fNoteSpawnTimer = 0;
		}
		
		UpdateNotes();
		
		UpdateFloatingFeedbacks();
		
		UpdateUI();
	}
	
	protected void SpawnNote()
	{
		int lane = Math.RandomInt(0, 3);
		
		bool spawnDouble = Math.RandomFloat(0, 1) < 0.2;
		
		RL_RhythmNote note = new RL_RhythmNote(lane, 0);
		m_aNotes.Insert(note);
		m_iTotalNotes++;
		
		CreateNoteWidget(note);
		
		if (spawnDouble)
		{
			int secondLane = (lane + 1 + Math.RandomInt(0, 2)) % 3;
			RL_RhythmNote secondNote = new RL_RhythmNote(secondLane, 0);
			m_aNotes.Insert(secondNote);
			m_iTotalNotes++;
			CreateNoteWidget(secondNote);
		}
	}
	
	protected void CreateNoteWidget(RL_RhythmNote note)
	{
		Widget laneContainer = GetLaneContainer(note.m_iLane);
		if (!laneContainer) return;
		
		Widget noteWidget = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE, Color.White, 0, laneContainer);
		
		if (noteWidget)
		{
			ImageWidget img = ImageWidget.Cast(noteWidget);
			if (img)
			{
				img.SetColor(GetNoteColor(note.m_iLane));
				img.SetSize(NOTE_WIDTH, NOTE_HEIGHT);
			}
			
			note.m_wWidget = noteWidget;
			UpdateNotePosition(note);
		}
	}
	
	protected Widget GetLaneContainer(int lane)
	{
		switch (lane)
		{
			case 0: return m_wLane0Container;
			case 1: return m_wLane1Container;
			case 2: return m_wLane2Container;
		}
		return null;
	}
	
	protected Color GetNoteColor(int lane)
	{
		switch (lane)
		{
			case 0: return COLOR_NOTE_LANE0;
			case 1: return COLOR_NOTE_LANE1;
			case 2: return COLOR_NOTE_LANE2;
		}
		return COLOR_NORMAL;
	}
	
	protected void UpdateNotes()
	{
		array<ref RL_RhythmNote> notesToRemove = {};
		
		foreach (RL_RhythmNote note : m_aNotes)
		{
			if (!note || note.m_bHit) continue;
			
			note.m_fPosition += m_fNoteSpeed * UPDATE_INTERVAL;
			
			UpdateNotePosition(note);
			
			if (!note.m_bMissed && note.m_fPosition > HIT_MISS_THRESHOLD)
			{
				OnNoteMissed(note);
			}
			
			if (note.m_fPosition > 1.5 || note.m_bHit)
			{
				notesToRemove.Insert(note);
			}
		}
		
		foreach (RL_RhythmNote noteToRemove : notesToRemove)
		{
			if (noteToRemove.m_wWidget)
			{
				noteToRemove.m_wWidget.RemoveFromHierarchy();
			}
			m_aNotes.RemoveItem(noteToRemove);
		}
	}
	
	protected void UpdateNotePosition(RL_RhythmNote note)
	{
		if (!note || !note.m_wWidget) return;
		
		float yPos = note.m_fPosition * (LANE_HEIGHT - NOTE_HEIGHT);
		
		FrameSlot.SetPos(note.m_wWidget, 0, yPos);
	}
	
	protected void OnLane0Pressed()
	{
		if (!m_bIsActive) return;
		ProcessLaneInput(0);
		FlashHitZone(0);
	}
	
	protected void OnLane1Pressed()
	{
		if (!m_bIsActive) return;
		ProcessLaneInput(1);
		FlashHitZone(1);
	}
	
	protected void OnLane2Pressed()
	{
		if (!m_bIsActive) return;
		ProcessLaneInput(2);
		FlashHitZone(2);
	}
	
	protected void FlashHitZone(int lane)
	{
		ImageWidget hitZone;
		Color activeColor;
		switch (lane)
		{
			case 0: 
				hitZone = m_wHitZone0; 
				activeColor = COLOR_HITZONE_LANE0_ACTIVE;
				break;
			case 1: 
				hitZone = m_wHitZone1; 
				activeColor = COLOR_HITZONE_LANE1_ACTIVE;
				break;
			case 2: 
				hitZone = m_wHitZone2; 
				activeColor = COLOR_HITZONE_LANE2_ACTIVE;
				break;
		}
		
		if (hitZone)
		{
			hitZone.SetColor(activeColor);
			GetGame().GetCallqueue().CallLater(ResetHitZoneColor, 100, false, lane);
		}
	}
	
	protected void ResetHitZoneColor(int lane)
	{
		ImageWidget hitZone;
		Color normalColor;
		switch (lane)
		{
			case 0: 
				hitZone = m_wHitZone0; 
				normalColor = COLOR_HITZONE_LANE0;
				break;
			case 1: 
				hitZone = m_wHitZone1; 
				normalColor = COLOR_HITZONE_LANE1;
				break;
			case 2: 
				hitZone = m_wHitZone2; 
				normalColor = COLOR_HITZONE_LANE2;
				break;
		}
		
		if (hitZone)
			hitZone.SetColor(normalColor);
	}
	
	protected void ProcessLaneInput(int lane)
	{
		RL_RhythmNote closestNote = null;
		float closestDistance = float.MAX;
		
		foreach (RL_RhythmNote note : m_aNotes)
		{
			if (!note || note.m_bHit || note.m_bMissed || note.m_iLane != lane) continue;
			
			float distance = Math.AbsFloat(note.m_fPosition - 1.0);
			
			if (distance < closestDistance && note.m_fPosition >= (1.0 - HIT_OK_WINDOW) && note.m_fPosition <= HIT_MISS_THRESHOLD)
			{
				closestDistance = distance;
				closestNote = note;
			}
		}
		
		if (closestNote)
		{
			RL_RhythmHitResult result = EvaluateHit(closestNote.m_fPosition);
			OnNoteHit(closestNote, result);
		}
		else
		{
			OnEmptyPress(lane);
		}
	}
	
	protected RL_RhythmHitResult EvaluateHit(float notePosition)
	{
		float distance = Math.AbsFloat(notePosition - 1.0);
		
		if (distance <= HIT_PERFECT_WINDOW)
			return RL_RhythmHitResult.PERFECT;
		else if (distance <= HIT_GOOD_WINDOW)
			return RL_RhythmHitResult.GOOD;
		else if (distance <= HIT_OK_WINDOW)
			return RL_RhythmHitResult.OK;
		else
			return RL_RhythmHitResult.MISS;
	}
	
	protected void OnNoteHit(RL_RhythmNote note, RL_RhythmHitResult result)
	{
		note.m_bHit = true;
		m_iNotesHit++;
		
		int baseScore = 0;
		string feedbackText;
		Color feedbackColor;
		
		switch (result)
		{
			case RL_RhythmHitResult.PERFECT:
				baseScore = SCORE_PERFECT;
				feedbackText = "PERFECT!";
				feedbackColor = COLOR_PERFECT;
				m_iPerfectCount++;
				PlaySound("SOUND_DANCE_MINIGAME_PERFECT");
				break;
			case RL_RhythmHitResult.GOOD:
				baseScore = SCORE_GOOD;
				feedbackText = "GOOD!";
				feedbackColor = COLOR_GOOD;
				m_iGoodCount++;
				PlaySound("SOUND_DANCE_MINIGAME_GOOD");
				break;
			case RL_RhythmHitResult.OK:
				baseScore = SCORE_OK;
				feedbackText = "OK";
				feedbackColor = COLOR_OK;
				m_iOkCount++;
				PlaySound("SOUND_DANCE_MINIGAME_OK");
				break;
			default:
				OnNoteMissed(note);
				return;
		}
		
		float comboBonus = 1.0 + (m_iCombo * COMBO_MULTIPLIER);
		int finalScore = Math.Round(baseScore * comboBonus);
		m_iScore += finalScore;
		
		m_iCombo++;
		if (m_iCombo > m_iMaxCombo)
			m_iMaxCombo = m_iCombo;
		
		ShowLaneFeedback(note.m_iLane, feedbackText, feedbackColor);
		
		if (note.m_wWidget)
		{
			note.m_wWidget.RemoveFromHierarchy();
			note.m_wWidget = null;
		}
	}
	
	protected void OnNoteMissed(RL_RhythmNote note)
	{
		if (note.m_bMissed || note.m_bHit) return;
		
		note.m_bMissed = true;
		m_iMissCount++;
		
		m_iCombo = 0;
		
		m_iScore = Math.Max(0, m_iScore - SCORE_MISS_PENALTY);
		
		ShowLaneFeedback(note.m_iLane, "MISS", COLOR_MISS);
		PlaySound("SOUND_DANCE_MINIGAME_MISS");
	}
	
	protected void OnEmptyPress(int lane)
	{
		m_iScore = Math.Max(0, m_iScore - SCORE_EMPTY_PRESS_PENALTY);
		
		m_iCombo = 0;
		
		ShowLaneFeedback(lane, "TOO EARLY!", COLOR_MISS);
		PlaySound("SOUND_DANCE_MINIGAME_MISS");
	}
	
	protected void ShowLaneFeedback(int lane, string text, Color color)
	{
		Widget laneContainer;
		switch (lane)
		{
			case 0: laneContainer = m_wLane0Container; break;
			case 1: laneContainer = m_wLane1Container; break;
			case 2: laneContainer = m_wLane2Container; break;
		}
		
		if (!laneContainer) return;
		
		Widget textWidget = GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE, color, 0, laneContainer);
		if (!textWidget) return;
		
		TextWidget floatingText = TextWidget.Cast(textWidget);
		if (!floatingText) return;
		
		floatingText.SetText(text);
		floatingText.SetColor(color);
		floatingText.SetExactFontSize(16);
		
		float startY = LANE_HEIGHT - 50;
		FrameSlot.SetPos(floatingText, 0, startY);
		FrameSlot.SetSize(floatingText, NOTE_WIDTH + 20, 25);
		
		RL_FloatingFeedback feedback = new RL_FloatingFeedback(floatingText, startY);
		m_aFloatingFeedbacks.Insert(feedback);
	}
	
	protected void UpdateFloatingFeedbacks()
	{
		array<ref RL_FloatingFeedback> toRemove = {};
		
		foreach (RL_FloatingFeedback feedback : m_aFloatingFeedbacks)
		{
			if (!feedback || !feedback.m_wWidget) continue;
			
			feedback.m_fLifetime += UPDATE_INTERVAL;
			
			float progress = feedback.m_fLifetime / feedback.m_fMaxLifetime;
			
			if (progress >= 1.0)
			{
				toRemove.Insert(feedback);
				continue;
			}
			
			float newY = feedback.m_fStartY + (feedback.m_fTravelDistance * progress);
			
			FrameSlot.SetPos(feedback.m_wWidget, 0, newY);
			
			float fadeProgress = Math.Max(0, (progress - 0.2) / 0.8);
			float alpha = 1.0 - fadeProgress;
			feedback.m_wWidget.SetOpacity(alpha);
		}
		
		foreach (RL_FloatingFeedback feedbackToRemove : toRemove)
		{
			if (feedbackToRemove.m_wWidget)
			{
				feedbackToRemove.m_wWidget.RemoveFromHierarchy();
			}
			m_aFloatingFeedbacks.RemoveItem(feedbackToRemove);
		}
	}
	
	protected void ClearAllFloatingFeedbacks()
	{
		foreach (RL_FloatingFeedback feedback : m_aFloatingFeedbacks)
		{
			if (feedback && feedback.m_wWidget)
			{
				feedback.m_wWidget.RemoveFromHierarchy();
			}
		}
		m_aFloatingFeedbacks.Clear();
	}
	
	protected void UpdateUI()
	{
		if (m_wScoreText)
			m_wScoreText.SetText(string.Format("Score: %1", m_iScore));
		
		if (m_wComboText)
		{
			if (m_iCombo > 1)
			{
				m_wComboText.SetText(string.Format("%1x COMBO!", m_iCombo));
				m_wComboText.SetColor(COLOR_PERFECT);
			}
			else
			{
				m_wComboText.SetText("");
			}
		}
		
		if (m_wTimerBar)
			m_wTimerBar.SetMaskProgress(1.0 - (m_fTimeRemaining / m_fMaxTime));
	}
	
	protected void OnTimerExpired()
	{
		StopGame();
		
		ShowFeedback(string.Format("Final Score: %1", m_iScore), COLOR_PERFECT);
		PlaySound("SOUND_HEIST_MINIGAME_WIN");
		
		GetGame().GetCallqueue().CallLater(DoComplete, 1500, false);
	}
	
	protected void DoComplete()
	{
		if (m_OnComplete) m_OnComplete.Invoke(this);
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
			m_wFeedbackText.SetText("");
	}
	
	protected void PlaySound(string soundName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.PlayCommonSoundLocally(soundName);
	}
	
	bool IsActive() { return m_bIsActive; }
	int GetScore() { return m_iScore; }
	int GetCombo() { return m_iCombo; }
	int GetMaxCombo() { return m_iMaxCombo; }
	float GetTimeRemaining() { return m_fTimeRemaining; }
	int GetPerfectCount() { return m_iPerfectCount; }
	int GetGoodCount() { return m_iGoodCount; }
	int GetOkCount() { return m_iOkCount; }
	int GetMissCount() { return m_iMissCount; }
}
