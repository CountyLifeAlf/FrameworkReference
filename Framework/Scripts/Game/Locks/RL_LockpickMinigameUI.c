modded enum ChimeraMenuPreset
{
	RL_LockpickMinigameMenu
}

//! What the lockpick minigame tells the server (SCR_ChimeraCharacter.RpcAsk_LockpickFinish). Sent as an int: append only.
enum RL_ELockpickResult
{
	CANCELLED,	// quit before forcing a wrong pin: nothing happens
	FAILED,		// the pick broke: out of lives, out of time, or quit after forcing a pin
	PICKED		// every pin set
}

enum RL_ELockpickPinState
{
	REST,
	SOLID,		// lifted, and it's the next binding pin: lifting again sets it
	WOBBLE,		// lifted, but not the next binding pin: lifting again forces it and bends the pick
	SET
}

//! Lockpicking minigame for every RL_LockpickTargetAction, layout {19C8518C3E2ACF1A}UI/Layouts/Locks/RL_LockpickMinigame.layout
//! (Tools/UILayouts/gen_lockpick.py) in the NLR themesheet, with the lock drawn from UI/Textures/Lockpick (lockpick_art.py:
//! Codex renders of a pin tumbler lock). A/D, the D-pad or the left stick move the pick under a pin, W / up lifts it and
//! S / down eases it back (RL_LockpickContext in chimeraInputCommon.conf: WASD, D-pad and left stick, one step a press).
//! A lifted pin that is next in the hidden binding order feels solid and a second lift sets it at the shear line; any
//! other pin wobbles, and lifting it again forces it: the pick bends and loses a life. Setting every pin opens the lock.
//! Out of lives, out of time, or quitting after forcing a pin breaks the pick. Some attempts have a bad pin (the server
//! rolls it, RL_LockpickTargetAction.GetBadPinChance): lifting it snaps the pick off in the lock, so the attempt fails.
//! The server opened the session, set the pins and the time (the lock's difficulty against the picker's Lockpicking rank,
//! plus the Picklock perk: RL_LockpickRules) and judges the answer (RL_LockpickCharacter). The header shows the lock's
//! difficulty, colored from green (Very Easy) to violet (Master Locksmith).
class RL_LockpickMinigameUI : ChimeraMenuBase
{
	// LockFrame in reference pixels, as gen_lockpick.py and lockpick_art.py draw it
	protected static const float LOCK_W = 708;
	protected static const int MIN_PINS = 3;	// RL_LockpickRules.MIN_PINS
	protected static const int MAX_PINS = 12;	// 12 bores of BORE_W fit across LOCK_W; RL_LockpickRules.MAX_PINS asks for 10 at most
	protected static const int MAX_LIVES = 5;

	// The brass body: housing above SHEAR_Y, plug below it, keyway from 214 to 238
	protected static const float SHEAR_Y = 120;
	protected static const float BORE_TOP = 8;
	protected static const float BORE_W = 34;
	protected static const float BORE_H = 206;
	protected static const float PIN_W = 22;
	protected static const float KEY_H = 76;
	protected static const float DRIVER_H = 56;
	protected static const float SPRING_W = 18;
	protected static const float KEY_REST_Y = 150;	// key pin top at rest: its driver pin blocks the shear line
	protected static const float KEY_LIFT_Y = 133;	// lifted
	protected static const float KEY_SET_Y = 121;	// set: the gap between key and driver pin sits on the shear line
	protected static const float SHAFT_H = 6;
	protected static const float HOOK_W = 14;
	protected static const float HOOK_H = 24;
	protected static const float SHAFT_BELOW_KEY = 14;	// shaft top under the selected key pin's tip
	protected static const float WRENCH_X = 6;
	protected static const float WRENCH_Y = 156;
	protected static const float WRENCH_W = 26;
	protected static const float WRENCH_H = 86;

	protected static const float PIN_SMOOTHING = 14;	// per second, toward the target height
	protected static const float PICK_SMOOTHING = 16;	// per second, the pick sliding to the selected pin
	protected static const float TAP_TIME = 0.16;		// the tooth's push into the pin on each lift
	protected static const float TAP_PX = 7;
	protected static const float SHAFT_PULL_SPEED = 900;	// reference px a second: the broken shaft sliding out
	protected static const float SNAP_GAP = 6;				// between the broken shaft and the tooth left in the lock
	protected static const float WOBBLE_SPEED = 55;
	protected static const float WOBBLE_PX = 2.5;
	protected static const float SHAKE_TIME = 0.4;
	protected static const float SHAKE_PX = 5;
	protected static const float INPUT_GRACE = 0.25;	// keys are ignored this long after the lock appears
	protected static const float CLOSE_DELAY = 1.1;

	protected static const ResourceName TEX_BORE = "{8AEC6B0464E5162C}UI/Textures/Lockpick/lockpick_bore.edds";
	protected static const ResourceName TEX_SPRING = "{18961555F861F401}UI/Textures/Lockpick/lockpick_spring.edds";
	protected static const ResourceName TEX_DRIVER = "{0B4E6E9305BC5B2D}UI/Textures/Lockpick/lockpick_driver_pin.edds";
	protected static const ResourceName TEX_KEY = "{D49B37AFE94FD399}UI/Textures/Lockpick/lockpick_key_pin.edds";
	protected static const ResourceName TEX_SHAFT = "{DBEF02FF0692FC3C}UI/Textures/Lockpick/lockpick_shaft.edds";
	protected static const ResourceName TEX_HOOK = "{77DCAA3167ED5695}UI/Textures/Lockpick/lockpick_hook.edds";
	protected static const ResourceName TEX_WRENCH = "{8521CFA956068316}UI/Textures/Lockpick/lockpick_wrench.edds";
	protected static const ResourceName TEX_PIP_ON = "{57C2B446B1729378}UI/Textures/Lockpick/lockpick_pip_on.edds";
	protected static const ResourceName TEX_PIP_OFF = "{A93BFFE867D56789}UI/Textures/Lockpick/lockpick_pip_off.edds";

	protected static const string HINTS_KEYBOARD = "A / D  MOVE        W  LIFT        S  EASE OFF        ESC  QUIT";
	protected static const string HINTS_GAMEPAD = "STICK OR D-PAD  LEFT / RIGHT  MOVE        UP  LIFT        DOWN  EASE OFF        B  QUIT";

	protected static RL_LockpickMinigameUI s_Open;

	protected Widget m_wRoot;
	protected Widget m_wLockFrame;
	protected Widget m_wTimerFill;
	protected TextWidget m_wTitle;
	protected TextWidget m_wBonus;
	protected TextWidget m_wDifficulty;
	protected TextWidget m_wMessage;
	protected TextWidget m_wHints;
	protected ref array<ImageWidget> m_aPips = {};

	protected ref array<ImageWidget> m_aSprings = {};
	protected ref array<ImageWidget> m_aDrivers = {};
	protected ref array<ImageWidget> m_aKeys = {};
	protected ref array<Widget> m_aBuilt = {};
	protected ImageWidget m_wShaft;
	protected ImageWidget m_wHook;
	protected ImageWidget m_wWrench;

	protected ref array<int> m_aOrder = {};
	protected ref array<int> m_aState = {};
	protected ref array<float> m_aKeyY = {};
	protected ref array<float> m_aPinX = {};

	protected int m_iPins;
	protected int m_iLives;
	protected int m_iMaxLives;
	protected int m_iNext;		// how many pins are set: m_aOrder[m_iNext] binds next
	protected int m_iSelected;
	protected int m_iBadPin = -1;	// the server's bad pin for this attempt, -1: none
	protected bool m_bSnapped;		// the pick broke off: its tooth stays in the lock and the shaft slides out
	protected float m_fSnapX;
	protected float m_fSnapShaftY;
	protected float m_fShaftLen;
	protected float m_fTimeLimit;
	protected float m_fRemaining;
	protected float m_fGrace;
	protected float m_fClock;
	protected float m_fShake;
	protected float m_fTap;
	protected float m_fPickX;
	protected float m_fCloseIn;
	protected bool m_bConfigured;
	protected bool m_bForced;	// a wrong pin was forced: quitting now breaks the pick
	protected bool m_bReported;
	protected bool m_bClosing;
	protected bool m_bPadHints;

	protected ref Color m_PlainTint;
	protected ref Color m_SetTint;
	protected ref Color m_WobbleTint;
	protected ref Color m_TextColor;
	protected ref Color m_WarnColor;
	protected ref Color m_GoodColor;
	protected ref Color m_BadColor;
	protected ref array<ref Color> m_aDifficultyColors = {};	// by RL_ELockDifficulty

	//------------------------------------------------------------------------------------------------
	//! Owner client (SCR_ChimeraCharacter.RpcDo_LockpickOpen): kind is RL_ELockpickKind, seconds the limit, badPin the
	//! pin that snaps the pick (-1: none), difficulty the lock's RL_ELockDifficulty, odds the server's line about what
	//! the picker's rank did to the pins and the time, and the bad pin risk
	static void Open(int kind, int pins, int lives, int seconds, int badPin, int difficulty, string odds)
	{
		RL_LockpickMinigameUI menu = s_Open;
		if (!menu)
			menu = RL_LockpickMinigameUI.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_LockpickMinigameMenu));
		if (menu)
		{
			menu.Setup(kind, pins, lives, seconds, badPin, difficulty, odds);
			return;
		}

		// No menu: still answer, so the server closes the session and frees the lock
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.LockpickAskFinish(RL_ELockpickResult.CANCELLED);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		s_Open = this;
		m_wRoot = GetRootWidget();
		m_wLockFrame = m_wRoot.FindAnyWidget("LockFrame");
		m_wTimerFill = m_wRoot.FindAnyWidget("TimerFill");
		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("Title"));
		m_wBonus = TextWidget.Cast(m_wRoot.FindAnyWidget("Bonus"));
		m_wDifficulty = TextWidget.Cast(m_wRoot.FindAnyWidget("Difficulty"));
		m_wMessage = TextWidget.Cast(m_wRoot.FindAnyWidget("Message"));
		m_wHints = TextWidget.Cast(m_wRoot.FindAnyWidget("Hints"));
		for (int pip = 0; pip < MAX_LIVES; pip++)
		{
			ImageWidget image = ImageWidget.Cast(m_wRoot.FindAnyWidget("Pip" + pip));
			if (image)
			{
				image.LoadImageTexture(0, TEX_PIP_ON);
				image.LoadImageTexture(1, TEX_PIP_OFF);
			}
			m_aPips.Insert(image);
		}

		m_PlainTint = Color.FromSRGBA(255, 255, 255, 255);
		m_SetTint = Color.FromSRGBA(178, 255, 160, 255);
		m_WobbleTint = Color.FromSRGBA(255, 176, 96, 255);
		m_TextColor = Color.FromSRGBA(235, 235, 240, 255);
		m_WarnColor = Color.FromSRGBA(255, 176, 0, 255);
		m_GoodColor = Color.FromSRGBA(151, 214, 120, 255);
		m_BadColor = Color.FromSRGBA(255, 120, 120, 255);
		m_aDifficultyColors.Insert(Color.FromSRGBA(151, 214, 120, 255));	// Very Easy
		m_aDifficultyColors.Insert(Color.FromSRGBA(198, 222, 110, 255));	// Easy
		m_aDifficultyColors.Insert(Color.FromSRGBA(255, 214, 96, 255));		// Medium
		m_aDifficultyColors.Insert(Color.FromSRGBA(255, 160, 64, 255));		// Hard
		m_aDifficultyColors.Insert(Color.FromSRGBA(255, 104, 104, 255));	// Very Hard
		m_aDifficultyColors.Insert(Color.FromSRGBA(206, 132, 255, 255));	// Master Locksmith

		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("RL_LockpickLeft", EActionTrigger.DOWN, OnLeft);
		input.AddActionListener("RL_LockpickRight", EActionTrigger.DOWN, OnRight);
		input.AddActionListener("RL_LockpickLift", EActionTrigger.DOWN, OnLift);
		input.AddActionListener("RL_LockpickEase", EActionTrigger.DOWN, OnEase);
		input.AddActionListener("RL_LockpickQuit", EActionTrigger.DOWN, OnQuit);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		InputManager input = GetGame().GetInputManager();
		if (input)
		{
			input.RemoveActionListener("RL_LockpickLeft", EActionTrigger.DOWN, OnLeft);
			input.RemoveActionListener("RL_LockpickRight", EActionTrigger.DOWN, OnRight);
			input.RemoveActionListener("RL_LockpickLift", EActionTrigger.DOWN, OnLift);
			input.RemoveActionListener("RL_LockpickEase", EActionTrigger.DOWN, OnEase);
			input.RemoveActionListener("RL_LockpickQuit", EActionTrigger.DOWN, OnQuit);
		}

		// Closed any other way (death, another menu): the server still needs an answer
		if (!m_bReported)
		{
			if (m_bForced)
				Report(RL_ELockpickResult.FAILED);
			else
				Report(RL_ELockpickResult.CANCELLED);
		}

		if (s_Open == this)
			s_Open = null;
		super.OnMenuClose();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		// Outranks MenuContext, so WASD, the D-pad and the stick drive the pick, not menu navigation
		GetGame().GetInputManager().ActivateContext("RL_LockpickContext");
		if (!m_bConfigured)
			return;

		m_fClock += tDelta;
		if (m_fGrace > 0)
			m_fGrace -= tDelta;
		if (m_fShake > 0)
			m_fShake -= tDelta;
		if (m_fTap > 0)
			m_fTap -= tDelta;

		if (m_bReported)
		{
			m_fCloseIn -= tDelta;
			if (m_fCloseIn <= 0 && !m_bClosing)
			{
				m_bClosing = true;
				Close();
			}
		}
		else
		{
			m_fRemaining -= tDelta;
			if (m_fRemaining <= 0)
			{
				m_fRemaining = 0;
				Finish(RL_ELockpickResult.FAILED, "Out of time. The pick broke");
			}
		}

		UpdateTimer();
		AnimatePins(tDelta);
		UpdateHints(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Setup(int kind, int pins, int lives, int seconds, int badPin, int difficulty, string odds)
	{
		m_iPins = Math.ClampInt(pins, MIN_PINS, MAX_PINS);
		m_iBadPin = -1;
		if (badPin >= 0 && badPin < m_iPins)
			m_iBadPin = badPin;
		m_bSnapped = false;
		m_iMaxLives = Math.ClampInt(lives, 1, MAX_LIVES);
		m_iLives = m_iMaxLives;
		m_fTimeLimit = Math.Max(5, seconds);
		m_fRemaining = m_fTimeLimit;
		m_fGrace = INPUT_GRACE;
		m_iNext = 0;
		m_iSelected = 0;
		m_fShake = 0;
		m_fTap = 0;
		m_fCloseIn = 0;
		m_bForced = false;
		m_bReported = false;
		m_bClosing = false;

		m_aOrder.Clear();
		for (int pin = 0; pin < m_iPins; pin++)
		{
			m_aOrder.Insert(pin);
		}
		for (int last = m_iPins - 1; last > 0; last--)
		{
			int swap = Math.RandomInt(0, last + 1);
			int kept = m_aOrder[last];
			m_aOrder[last] = m_aOrder[swap];
			m_aOrder[swap] = kept;
		}

		SetWidgetText(m_wTitle, GetTitle(kind));
		SetWidgetText(m_wBonus, odds);
		ShowDifficulty(difficulty);
		BuildLock();
		m_bConfigured = true;
		UpdatePips();
		UpdateTimer();
		UpdateHints(true);
		SetMessage("Find the pin that feels solid", m_TextColor);
	}

	//------------------------------------------------------------------------------------------------
	protected string GetTitle(int kind)
	{
		if (kind == RL_ELockpickKind.VEHICLE)
			return "VEHICLE LOCK";
		if (kind == RL_ELockpickKind.STORAGE)
			return "STORAGE LOCK";
		if (kind == RL_ELockpickKind.HANDCUFFS)
			return "HANDCUFFS";
		return "DOOR LOCK";
	}

	//------------------------------------------------------------------------------------------------
	//! The lock's difficulty in the header, in its color
	protected void ShowDifficulty(int difficulty)
	{
		if (!m_wDifficulty)
			return;

		difficulty = RL_LockpickRules.ClampTier(difficulty);
		string label = RL_LockpickRules.GetDifficultyName(difficulty);
		label.ToUpper();
		m_wDifficulty.SetText(label);
		if (difficulty < m_aDifficultyColors.Count())
			m_wDifficulty.SetColor(m_aDifficultyColors[difficulty]);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLock()
	{
		foreach (Widget built : m_aBuilt)
		{
			if (built)
				built.RemoveFromHierarchy();
		}
		m_aBuilt.Clear();
		m_aSprings.Clear();
		m_aDrivers.Clear();
		m_aKeys.Clear();
		m_aState.Clear();
		m_aKeyY.Clear();
		m_aPinX.Clear();
		if (!m_wLockFrame)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float gap = LOCK_W / (m_iPins + 1);
		for (int pin = 0; pin < m_iPins; pin++)
		{
			float x = gap * (pin + 1);
			m_aPinX.Insert(x);
			ImageWidget bore = CreatePart(workspace, TEX_BORE, 1);
			if (bore)
			{
				FrameSlot.SetPos(bore, x - BORE_W * 0.5, BORE_TOP);
				FrameSlot.SetSize(bore, BORE_W, BORE_H);
			}
			m_aSprings.Insert(CreatePart(workspace, TEX_SPRING, 2));
			m_aDrivers.Insert(CreatePart(workspace, TEX_DRIVER, 3));
			m_aKeys.Insert(CreatePart(workspace, TEX_KEY, 3));
			m_aState.Insert(RL_ELockpickPinState.REST);
			m_aKeyY.Insert(KEY_REST_Y);
		}
		m_fPickX = m_aPinX[0];

		m_wShaft = CreatePart(workspace, TEX_SHAFT, 5);
		m_wHook = CreatePart(workspace, TEX_HOOK, 5);
		m_wWrench = CreatePart(workspace, TEX_WRENCH, 5);
		LayoutLock();
	}

	//------------------------------------------------------------------------------------------------
	protected ImageWidget CreatePart(WorkspaceWidget workspace, ResourceName texture, int sort)
	{
		// BLEND: without it the textures' transparent pixels draw black (the hook and wrench showed as black blocks)
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.STRETCH;
		ImageWidget part = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, flags, m_PlainTint, sort, m_wLockFrame));
		if (!part)
			return null;

		if (!part.LoadImageTexture(0, texture))
			Print("[RL_LockpickMinigameUI] texture failed to load: " + texture, LogLevel.WARNING);
		part.SetImage(0);
		m_aBuilt.Insert(part);
		return part;
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimatePins(float tDelta)
	{
		float blend = Math.Min(1, PIN_SMOOTHING * tDelta);
		for (int pin = 0; pin < m_iPins; pin++)
		{
			float target = KEY_REST_Y;
			int state = m_aState[pin];
			if (state == RL_ELockpickPinState.SET)
				target = KEY_SET_Y;
			else if (state != RL_ELockpickPinState.REST)
				target = KEY_LIFT_Y;
			m_aKeyY[pin] = m_aKeyY[pin] + (target - m_aKeyY[pin]) * blend;
		}
		float pickTarget = m_aPinX[m_iSelected];
		m_fPickX = m_fPickX + (pickTarget - m_fPickX) * Math.Min(1, PICK_SMOOTHING * tDelta);
		if (m_bSnapped && m_fShaftLen > 0)
			m_fShaftLen = Math.Max(0, m_fShaftLen - SHAFT_PULL_SPEED * tDelta);
		LayoutLock();
	}

	//------------------------------------------------------------------------------------------------
	protected void LayoutLock()
	{
		if (m_iPins <= 0 || m_aKeys.Count() < m_iPins || !m_wShaft || !m_wHook)
			return;

		float shake;
		if (m_fShake > 0)
			shake = Math.Sin(m_fClock * 70) * SHAKE_PX * (m_fShake / SHAKE_TIME);

		for (int pin = 0; pin < m_iPins; pin++)
		{
			ImageWidget key = m_aKeys[pin];
			ImageWidget driver = m_aDrivers[pin];
			ImageWidget spring = m_aSprings[pin];
			if (!key || !driver || !spring)
				continue;

			float x = m_aPinX[pin] + shake;
			if (m_aState[pin] == RL_ELockpickPinState.WOBBLE)
				x += Math.Sin(m_fClock * WOBBLE_SPEED + pin) * WOBBLE_PX;

			// The driver pin rides on the key pin: it blocks the shear line until the key pin's top reaches it
			float keyY = m_aKeyY[pin];
			float driverY = Math.Max(BORE_TOP + 6, keyY - 1 - DRIVER_H);
			FrameSlot.SetPos(key, x - PIN_W * 0.5, keyY);
			FrameSlot.SetSize(key, PIN_W, KEY_H);
			FrameSlot.SetPos(driver, x - PIN_W * 0.5, driverY);
			FrameSlot.SetSize(driver, PIN_W, DRIVER_H);
			FrameSlot.SetPos(spring, x - SPRING_W * 0.5, BORE_TOP);
			FrameSlot.SetSize(spring, SPRING_W, driverY - BORE_TOP);
		}

		// The pick slides along the keyway to the selected pin; its tooth lifts that pin, so the pick rises with it,
		// taps up on each lift and shakes with a wobbling pin
		float pickX = m_fPickX + shake;
		if (m_aState[m_iSelected] == RL_ELockpickPinState.WOBBLE)
			pickX += Math.Sin(m_fClock * WOBBLE_SPEED + m_iSelected) * WOBBLE_PX;
		float keyTip = KEY_REST_Y + KEY_H;
		if (m_aState[m_iSelected] != RL_ELockpickPinState.SET)
			keyTip = m_aKeyY[m_iSelected] + KEY_H;
		float tap;
		if (m_fTap > 0)
			tap = Math.Sin(Math.PI * (1 - m_fTap / TAP_TIME)) * TAP_PX;
		float shaftY = keyTip + SHAFT_BELOW_KEY - tap;
		if (m_bSnapped)
		{
			// The tooth stays wedged under the pin it broke on; the shaft slides out of the keyway
			FrameSlot.SetPos(m_wHook, m_fSnapX - HOOK_W * 0.5 + shake, m_fSnapShaftY + SHAFT_H - HOOK_H);
			FrameSlot.SetSize(m_wHook, HOOK_W, HOOK_H);
			FrameSlot.SetPos(m_wShaft, 0, m_fSnapShaftY);
			FrameSlot.SetSize(m_wShaft, m_fShaftLen, SHAFT_H);
			if (m_wWrench)
			{
				FrameSlot.SetPos(m_wWrench, WRENCH_X + shake, WRENCH_Y);
				FrameSlot.SetSize(m_wWrench, WRENCH_W, WRENCH_H);
			}
			return;
		}
		FrameSlot.SetPos(m_wShaft, 0, shaftY);
		FrameSlot.SetSize(m_wShaft, pickX + HOOK_W * 0.5, SHAFT_H);
		FrameSlot.SetPos(m_wHook, pickX - HOOK_W * 0.5, shaftY + SHAFT_H - HOOK_H);
		FrameSlot.SetSize(m_wHook, HOOK_W, HOOK_H);

		if (m_wWrench)
		{
			FrameSlot.SetPos(m_wWrench, WRENCH_X + shake, WRENCH_Y);
			FrameSlot.SetSize(m_wWrench, WRENCH_W, WRENCH_H);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPinState(int pin, RL_ELockpickPinState state)
	{
		m_aState[pin] = state;
		ImageWidget key = m_aKeys[pin];
		if (!key)
			return;

		if (state == RL_ELockpickPinState.SET)
			key.SetColor(m_SetTint);
		else if (state == RL_ELockpickPinState.WOBBLE)
			key.SetColor(m_WobbleTint);
		else
			key.SetColor(m_PlainTint);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanTakeInput()
	{
		return m_bConfigured && !m_bReported && m_fGrace <= 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnLeft(float value = 0, EActionTrigger reason = 0)
	{
		MovePick(-1);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnRight(float value = 0, EActionTrigger reason = 0)
	{
		MovePick(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void MovePick(int step)
	{
		if (!CanTakeInput())
			return;

		int target = Math.ClampInt(m_iSelected + step, 0, m_iPins - 1);
		if (target == m_iSelected)
			return;

		// A lifted pin drops back when the pick leaves it
		int state = m_aState[m_iSelected];
		if (state == RL_ELockpickPinState.SOLID || state == RL_ELockpickPinState.WOBBLE)
			SetPinState(m_iSelected, RL_ELockpickPinState.REST);
		m_iSelected = target;
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_FE_ITEM_CHANGE);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnLift(float value = 0, EActionTrigger reason = 0)
	{
		if (!CanTakeInput())
			return;

		int pin = m_iSelected;
		int state = m_aState[pin];
		m_fTap = TAP_TIME;
		if (state == RL_ELockpickPinState.SET)
		{
			SetMessage("That pin is already set", m_TextColor);
			return;
		}

		if (state == RL_ELockpickPinState.REST)
		{
			if (pin == m_iBadPin)
			{
				SetPinState(pin, RL_ELockpickPinState.WOBBLE);
				SnapPick();
				Finish(RL_ELockpickResult.FAILED, "A bad pin caught the pick and snapped it off in the lock");
				return;
			}

			if (m_aOrder[m_iNext] == pin)
			{
				SetPinState(pin, RL_ELockpickPinState.SOLID);
				SetMessage("It feels solid. Lift again to set it", m_TextColor);
			}
			else
			{
				SetPinState(pin, RL_ELockpickPinState.WOBBLE);
				SetMessage("It wobbles. Ease off and try another pin", m_WarnColor);
			}
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_FE_ITEM_CHANGE);
			return;
		}

		if (state == RL_ELockpickPinState.SOLID)
			SetPin(pin);
		else
			ForcePin(pin);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEase(float value = 0, EActionTrigger reason = 0)
	{
		if (!CanTakeInput())
			return;

		int state = m_aState[m_iSelected];
		if (state != RL_ELockpickPinState.SOLID && state != RL_ELockpickPinState.WOBBLE)
			return;

		SetPinState(m_iSelected, RL_ELockpickPinState.REST);
		SetMessage("Eased off", m_TextColor);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnQuit(float value = 0, EActionTrigger reason = 0)
	{
		if (m_bReported)
			return;

		if (m_bForced)
		{
			Finish(RL_ELockpickResult.FAILED, "You pulled out a bent pick. It broke");
			return;
		}

		Report(RL_ELockpickResult.CANCELLED);
		m_bClosing = true;
		Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPin(int pin)
	{
		SetPinState(pin, RL_ELockpickPinState.SET);
		m_iNext++;
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_INV_HOTKEY_CONFIRM);
		if (m_iNext >= m_iPins)
		{
			Finish(RL_ELockpickResult.PICKED, "Unlocked");
			return;
		}

		int left = m_iPins - m_iNext;
		SetMessage("Click. " + left + " to go", m_GoodColor);
	}

	//------------------------------------------------------------------------------------------------
	protected void ForcePin(int pin)
	{
		m_bForced = true;
		m_iLives--;
		SetPinState(pin, RL_ELockpickPinState.REST);
		m_fShake = SHAKE_TIME;
		UpdatePips();
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.ERROR);
		if (m_iLives <= 0)
		{
			SnapPick();
			Finish(RL_ELockpickResult.FAILED, "The pick snapped");
			return;
		}

		if (m_iLives == 1)
			SetMessage("Wrong pin. The pick bent: one more and it snaps", m_WarnColor);
		else
			SetMessage("Wrong pin. The pick bent", m_WarnColor);
	}

	//------------------------------------------------------------------------------------------------
	//! The pick breaks under the selected pin: the tooth stays there, the shaft slides out (LayoutLock)
	protected void SnapPick()
	{
		if (m_bSnapped)
			return;

		m_bSnapped = true;
		m_fSnapX = m_fPickX;
		float keyTip = m_aKeyY[m_iSelected] + KEY_H;
		m_fSnapShaftY = keyTip + SHAFT_BELOW_KEY;
		m_fShaftLen = Math.Max(0, m_fSnapX - HOOK_W * 0.5 - SNAP_GAP);
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(RL_ELockpickResult result, string message)
	{
		if (m_bReported)
			return;

		Report(result);
		m_fCloseIn = CLOSE_DELAY;
		if (result == RL_ELockpickResult.PICKED)
		{
			SetMessage(message, m_GoodColor);
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK);
			return;
		}

		m_fShake = SHAKE_TIME;
		SetMessage(message, m_BadColor);
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.ERROR);
	}

	//------------------------------------------------------------------------------------------------
	//! Once per session; the server ignores anything after the first answer
	protected void Report(RL_ELockpickResult result)
	{
		if (m_bReported)
			return;

		m_bReported = true;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character)
			character.LockpickAskFinish(result);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateTimer()
	{
		if (!m_wTimerFill || m_fTimeLimit <= 0)
			return;

		FrameSlot.SetAnchorMax(m_wTimerFill, Math.Clamp(m_fRemaining / m_fTimeLimit, 0, 1), 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdatePips()
	{
		for (int pip = 0; pip < m_aPips.Count(); pip++)
		{
			ImageWidget image = m_aPips[pip];
			if (!image)
				continue;

			Widget sizer = image.GetParent();
			if (sizer)
				sizer.SetVisible(pip < m_iMaxLives);
			if (pip < m_iLives)
				image.SetImage(0);
			else
				image.SetImage(1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateHints(bool force)
	{
		if (!m_wHints)
			return;

		bool pad = GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
		if (!force && pad == m_bPadHints)
			return;

		m_bPadHints = pad;
		if (pad)
			m_wHints.SetText(HINTS_GAMEPAD);
		else
			m_wHints.SetText(HINTS_KEYBOARD);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetMessage(string message, Color color)
	{
		if (!m_wMessage)
			return;

		m_wMessage.SetText(message);
		m_wMessage.SetColor(color);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetWidgetText(TextWidget widget, string value)
	{
		if (widget)
			widget.SetText(value);
	}
}
