class RL_SkillCheckUI : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected FrameWidget m_wCircleFrame;
	protected ImageWidget m_wBgCircle;
	protected ImageWidget m_wKeyPromptIcon;
	protected ImageWidget m_wIndicatorDot;
	protected SizeLayoutWidget m_wCircleSizer;
	protected SCR_RadialProgressBarUIComponent m_ringTrack;
	protected SCR_RadialProgressBarUIComponent m_arcHighlight;

	protected int m_iSteps = 3;
	protected float m_fSpeed = 180;
	protected float m_fArcDegrees = 45;
	protected ref array<string> m_aKeys;

	protected float m_fIndicatorAngle = 0;
	protected float m_fArcStartAngle = 0;
	protected int m_iCurrentStep = 0;
	protected bool m_bIsActive = false;
	protected bool m_bConfigured = false;
	protected bool m_bFading = false;
	protected bool m_bFadeIsSuccess = false;
	protected float m_fFadeAlpha = 1.0;
	protected const float FADE_DURATION = 0.2;

	protected float m_fCircleDiameter = 200;
	protected float m_fRingRadius = 76;
	protected const float DOT_SIZE = 16;
	protected const float UPDATE_INTERVAL = 0.016;

	protected static const ref Color COLOR_ARC       = new Color(0.45, 0.4, 0.85, 1.0);
	protected static const ref Color COLOR_SUCCESS   = new Color(0.0, 0.8, 0.2, 1.0);
	protected static const ref Color COLOR_FAIL      = new Color(1.0, 0.18, 0.545, 1.0);
	protected static const ref Color COLOR_TRACK     = new Color(0.3, 0.3, 0.38, 0.25);
	protected static const ref Color COLOR_INDICATOR = new Color(0, 0.85, 1, 1.0);

	protected static const ref array<string> ALL_KEYS = {
		"MenuUp", "MenuLeft", "MenuDown", "MenuRight"
	};

	protected static const string ICON_UP    = "{6E9F56AB4E7738E3}UI/Layouts/SkillCheck/circle_arrow_up.edds";
	protected static const string ICON_LEFT  = "{800C9405F30F830E}UI/Layouts/SkillCheck/circle_arrow_left.edds";
	protected static const string ICON_DOWN  = "{7E50F2E13D7719D3}UI/Layouts/SkillCheck/circle_arrow_down.edds";
	protected static const string ICON_RIGHT = "{7FD09CC24B098155}UI/Layouts/SkillCheck/circle_arrow_right.edds";

	ref ScriptInvoker m_OnSuccess = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();

	void Configure(int steps, float speed, float arcDegrees, array<string> keys, float circleDiameter = 200)
	{
		m_iSteps = Math.Max(1, steps);
		m_fSpeed = speed;
		m_fArcDegrees = Math.Clamp(arcDegrees, 10, 180);
		m_fCircleDiameter = circleDiameter;
		m_fRingRadius = m_fCircleDiameter * 0.38;

		if (keys && keys.Count() >= m_iSteps)
		{
			m_aKeys = new array<string>();
			for (int i = 0; i < m_iSteps; i++)
				m_aKeys.Insert(keys[i]);
		}
		else
		{
			m_aKeys = new array<string>();
			for (int i = 0; i < m_iSteps; i++)
				m_aKeys.Insert(ALL_KEYS[Math.RandomInt(0, ALL_KEYS.Count())]);
		}

		m_bConfigured = true;
	}

	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		if (!m_wRoot) return;

		m_wCircleFrame = FrameWidget.Cast(m_wRoot.FindAnyWidget("circleFrame"));
		m_wBgCircle = ImageWidget.Cast(m_wRoot.FindAnyWidget("bgCircle"));
		m_wKeyPromptIcon = ImageWidget.Cast(m_wRoot.FindAnyWidget("keyPromptIcon"));
		m_wIndicatorDot = ImageWidget.Cast(m_wRoot.FindAnyWidget("indicatorDot"));
		m_wCircleSizer = SizeLayoutWidget.Cast(m_wRoot.FindAnyWidget("circleSizer"));

		Widget ringTrackW = m_wRoot.FindAnyWidget("ringTrack");
		if (ringTrackW)
			m_ringTrack = SCR_RadialProgressBarUIComponent.Cast(
				SCR_WidgetTools.FindHandlerInChildren(ringTrackW, SCR_RadialProgressBarUIComponent));

		Widget arcHighlightW = m_wRoot.FindAnyWidget("arcHighlight");
		if (arcHighlightW)
			m_arcHighlight = SCR_RadialProgressBarUIComponent.Cast(
				SCR_WidgetTools.FindHandlerInChildren(arcHighlightW, SCR_RadialProgressBarUIComponent));

		InputManager inputManager = GetGame().GetInputManager();
		if (inputManager)
		{
			inputManager.AddActionListener("MenuUp", EActionTrigger.DOWN, OnMenuUp);
			inputManager.AddActionListener("MenuLeft", EActionTrigger.DOWN, OnMenuLeft);
			inputManager.AddActionListener("MenuDown", EActionTrigger.DOWN, OnMenuDown);
			inputManager.AddActionListener("MenuRight", EActionTrigger.DOWN, OnMenuRight);
			inputManager.AddActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		}

		GetGame().GetCallqueue().CallLater(DeferredStart, 16, false);
	}

	protected void DeferredStart()
	{
		if (!m_bConfigured)
			Configure(3, 180, 45, null);

		ApplyCircleSize();
		StyleRings();
		StartCheck();
	}

	protected void ApplyCircleSize()
	{
		if (!m_wCircleSizer) return;

		m_wCircleSizer.EnableWidthOverride(true);
		m_wCircleSizer.SetWidthOverride(m_fCircleDiameter);
		m_wCircleSizer.EnableHeightOverride(true);
		m_wCircleSizer.SetHeightOverride(m_fCircleDiameter);
	}

	protected void StyleRings()
	{
		if (m_ringTrack)
		{
			m_ringTrack.SetProgress(1.0);
			ImageWidget trackRing = m_ringTrack.GetRadialProgressBarWidget();
			if (trackRing)
				trackRing.SetColor(COLOR_TRACK);
			ImageWidget trackBg = m_ringTrack.GetBackgroundWidget();
			if (trackBg)
				trackBg.SetVisible(false);
		}

		if (m_arcHighlight)
		{
			ImageWidget arcBg = m_arcHighlight.GetBackgroundWidget();
			if (arcBg)
				arcBg.SetVisible(false);
		}

		if (m_wIndicatorDot)
			m_wIndicatorDot.SetColor(COLOR_INDICATOR);
	}

	protected void StartCheck()
	{
		m_bIsActive = true;
		m_iCurrentStep = 0;
		m_fIndicatorAngle = Math.RandomFloat(0, 360);

		RandomizeArcPosition();
		UpdateArcHighlight();
		UpdateKeyPrompt();
		UpdateIndicatorVisual();

		GetGame().GetCallqueue().CallLater(GameLoop, UPDATE_INTERVAL * 1000, true);
	}

	protected void StopCheck()
	{
		m_bIsActive = false;
		GetGame().GetCallqueue().Remove(GameLoop);
	}

	override void OnMenuClose()
	{
		StopCheck();
		GetGame().GetCallqueue().Remove(FadeStep);
		GetGame().GetCallqueue().Remove(StartFadeOut);

		InputManager inputManager = GetGame().GetInputManager();
		if (inputManager)
		{
			inputManager.RemoveActionListener("MenuUp", EActionTrigger.DOWN, OnMenuUp);
			inputManager.RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnMenuLeft);
			inputManager.RemoveActionListener("MenuDown", EActionTrigger.DOWN, OnMenuDown);
			inputManager.RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnMenuRight);
			inputManager.RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCancelPressed);
		}
	}

	protected void GameLoop()
	{
		if (!m_bIsActive) return;

		m_fIndicatorAngle += m_fSpeed * UPDATE_INTERVAL;
		if (m_fIndicatorAngle >= 360)
			m_fIndicatorAngle -= 360;

		UpdateIndicatorVisual();
	}

	protected void UpdateIndicatorVisual()
	{
		if (!m_wIndicatorDot || !m_wCircleFrame) return;

		float angleRad = m_fIndicatorAngle * Math.DEG2RAD;
		float center = m_fCircleDiameter * 0.5;

		float x = center + m_fRingRadius * Math.Sin(angleRad) - (DOT_SIZE * 0.5);
		float y = center - m_fRingRadius * Math.Cos(angleRad) - (DOT_SIZE * 0.5);

		FrameSlot.SetPos(m_wIndicatorDot, x, y);
	}

	protected void RandomizeArcPosition()
	{
		m_fArcStartAngle = Math.RandomFloat(0, 360 - m_fArcDegrees);
	}

	protected void UpdateArcHighlight()
	{
		if (!m_arcHighlight) return;

		m_arcHighlight.SetProgress(m_fArcDegrees / 360.0);

		ImageWidget arcRing = m_arcHighlight.GetRadialProgressBarWidget();
		if (arcRing)
		{
			arcRing.SetColor(COLOR_ARC);
			arcRing.SetRotation(m_fArcStartAngle);
		}
	}

	protected void UpdateKeyPrompt()
	{
		if (!m_wKeyPromptIcon || !m_aKeys || m_iCurrentStep >= m_aKeys.Count()) return;

		m_wKeyPromptIcon.LoadImageTexture(0, GetKeyIcon(m_aKeys[m_iCurrentStep]));
	}

	static string GetKeyIcon(string actionName)
	{
		if (actionName == "MenuUp") return ICON_UP;
		if (actionName == "MenuLeft") return ICON_LEFT;
		if (actionName == "MenuDown") return ICON_DOWN;
		if (actionName == "MenuRight") return ICON_RIGHT;
		return ICON_UP;
	}

	protected void OnMenuUp() { OnKeyPressed("MenuUp"); }
	protected void OnMenuLeft() { OnKeyPressed("MenuLeft"); }
	protected void OnMenuDown() { OnKeyPressed("MenuDown"); }
	protected void OnMenuRight() { OnKeyPressed("MenuRight"); }

	protected void OnKeyPressed(string actionName)
	{
		if (!m_bIsActive) return;
		if (!m_aKeys || m_iCurrentStep >= m_aKeys.Count()) return;

		string expectedKey = m_aKeys[m_iCurrentStep];
		if (actionName != expectedKey)
		{
			OnHitFail();
			return;
		}

		if (IsIndicatorInArc())
			OnHitSuccess();
		else
			OnHitFail();
	}

	protected bool IsIndicatorInArc()
	{
		float tolerance = 3.0;
		float arcStart = m_fArcStartAngle - tolerance;
		float arcEnd = m_fArcStartAngle + m_fArcDegrees + tolerance;
		float angle = m_fIndicatorAngle;

		if (arcStart < 0)
			return (angle >= (360 + arcStart) || angle <= arcEnd);

		if (arcEnd > 360)
			return (angle >= arcStart || angle <= (arcEnd - 360));

		return (angle >= arcStart && angle <= arcEnd);
	}

	protected void OnHitSuccess()
	{
		m_iCurrentStep++;

		PlaySound("SOUND_HEIST_MINIGAME_SUCCESS");

		if (m_iCurrentStep >= m_iSteps)
		{
			OnCheckComplete();
			return;
		}

		m_fIndicatorAngle = Math.Mod(m_fIndicatorAngle + 90 + Math.RandomFloat(0, 180), 360);
		RandomizeArcPosition();
		UpdateArcHighlight();
		UpdateKeyPrompt();
		UpdateIndicatorVisual();
	}

	protected void OnHitFail()
	{
		m_bIsActive = false;

		FlashIndicator(COLOR_FAIL);
		FlashArc(COLOR_FAIL);
		PlaySound("SOUND_HEIST_MINIGAME_FAIL");

		m_bFadeIsSuccess = false;
		GetGame().GetCallqueue().CallLater(StartFadeOut, 400, false);
	}

	protected void OnCheckComplete()
	{
		StopCheck();

		FlashIndicator(COLOR_SUCCESS);
		FlashArc(COLOR_SUCCESS);
		PlaySound("SOUND_HEIST_MINIGAME_WIN");

		m_bFadeIsSuccess = true;
		GetGame().GetCallqueue().CallLater(StartFadeOut, 500, false);
	}

	protected void StartFadeOut()
	{
		m_bFading = true;
		m_fFadeAlpha = 1.0;
		GetGame().GetCallqueue().CallLater(FadeStep, UPDATE_INTERVAL * 1000, true);
	}

	protected void FadeStep()
	{
		m_fFadeAlpha -= UPDATE_INTERVAL / FADE_DURATION;

		if (m_fFadeAlpha <= 0)
		{
			m_fFadeAlpha = 0;
			GetGame().GetCallqueue().Remove(FadeStep);
			OnFadeComplete();
		}

		if (m_wRoot)
			m_wRoot.SetOpacity(Math.Max(0, m_fFadeAlpha));
	}

	protected void OnFadeComplete()
	{
		if (m_bFadeIsSuccess)
		{
			if (m_OnSuccess) m_OnSuccess.Invoke();
		}
		else
		{
			if (m_OnFail) m_OnFail.Invoke();
		}
		CloseMenu();
	}

	protected void OnCancelPressed()
	{
		StopCheck();
		if (m_OnFail) m_OnFail.Invoke();
		CloseMenu();
	}

	protected void CloseMenu()
	{
		GetGame().GetMenuManager().CloseMenu(this);
	}

	protected void FlashIndicator(Color color)
	{
		if (!m_wIndicatorDot) return;

		m_wIndicatorDot.SetColor(color);
		GetGame().GetCallqueue().CallLater(ResetIndicatorColor, 200, false);
	}

	protected void ResetIndicatorColor()
	{
		if (m_wIndicatorDot)
			m_wIndicatorDot.SetColor(COLOR_INDICATOR);
	}

	protected void FlashArc(Color color)
	{
		if (!m_arcHighlight) return;

		ImageWidget arcRing = m_arcHighlight.GetRadialProgressBarWidget();
		if (arcRing)
			arcRing.SetColor(color);

		GetGame().GetCallqueue().CallLater(ResetArcColor, 200, false);
	}

	protected void ResetArcColor()
	{
		if (!m_arcHighlight) return;

		ImageWidget arcRing = m_arcHighlight.GetRadialProgressBarWidget();
		if (arcRing)
			arcRing.SetColor(COLOR_ARC);
	}

	protected void PlaySound(string soundName)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.PlayCommonSoundLocally(soundName);
	}
}
