class RL_Hud : SCR_InfoDisplayExtended
{
	protected float m_fUpdateInterval = 1;
	protected float m_fLastUpdateTime = 0;
	
	protected float m_fFastUpdateInterval = 0.01;
	protected float m_fFastUpdateTime = 0;

	protected static RL_Hud s_pThisHud;
	protected SCR_ChimeraCharacter m_character;

	protected VerticalLayoutWidget m_wPlayerStatsHUD;
	protected VerticalLayoutWidget m_wProgressContainer;
	protected const string m_progressBarLayout = "{6B1D57E373E1F338}UI/Layouts/HUD/ProgressBarWidget.layout";
	protected ref array<ref Widget> m_aProgressBarWidgets = {};

	protected SCR_RadialProgressBarUIComponent m_healthRadial;
	protected SCR_RadialProgressBarUIComponent m_hungerRadial;
	protected SCR_RadialProgressBarUIComponent m_thirstRadial;

	protected VerticalLayoutWidget m_notificationContainer;
	protected const string m_notificationLayout = "{295D5AD18A6CE8E1}UI/Layouts/HUD/Notification.layout";
	protected ref map<string, ref Widget> m_activeNotifications = new map<string, ref Widget>();

	protected VerticalLayoutWidget m_adminWarningContainer;
	protected const string m_adminWarningLayout = "{61E666526514E1C1}UI/Layouts/HUD/AdminWarning.layout";
	protected ref array<ref Widget> m_activeAdminWarnings = {};

	protected TextWidget m_wMoneyIndicator;

	protected HorizontalLayoutWidget m_wJailContainer;
	protected TextWidget m_wJailTime;

	protected SCR_CharacterDamageManagerComponent m_DMC;
	protected RL_MetabolismComponent m_MC;
	
	protected TextWidget m_wPoliceOnlineIndicator;
	protected TextWidget m_wEMSOnlineIndicator;
	protected TextWidget m_wTimestampId;
	protected TextWidget m_wTimestampDateTime;
	protected VerticalLayoutWidget m_wWaypoint;
	protected TextWidget m_wWaypointText;

	protected bool m_bBodycamAutoEnabled;

	protected int m_iPreviousHealth = -1;
	protected float m_fPreviousThirst = -1.0;
	protected float m_fPreviousHunger = -1.0;
	protected int m_iPreviousCash = -1;
	protected int m_iPreviousJailTime = -1;

	protected float m_fHealthDisplay = -1.0;
	protected float m_fHealthTarget = -1.0;
	protected float m_fHungerDisplay = -1.0;
	protected float m_fHungerTarget = -1.0;
	protected float m_fThirstDisplay = -1.0;
	protected float m_fThirstTarget = -1.0;
	protected const float RADIAL_LERP_SPEED = 6.0;

	protected ImageWidget m_wRecording;
	protected bool m_bRecordingActive = false;
	static const ResourceName BODYCAM_PREFAB = "{086F30A129910D95}Prefabs/Attachables/Bodycam.et";
	static const ResourceName CIV_RADIO_PREFAB = "{73950FBA2D7DB5C5}Prefabs/Items/Equipment/Radios/RL_Radio.et";
	static const ResourceName MEDIC_RADIO_PREFAB = "{03FCA709649A04C2}Prefabs/Items/Equipment/Radios/RL_Radio_Medic.et";

	protected ImageWidget m_wEarplug;
	protected ImageWidget m_wMicIcon;
	protected bool m_EarplugsIn = false;
	protected const float EARPLUG_VOLUME = 0.25;
	protected const float NORMAL_VOLUME = 1.0;
	protected bool m_EarplugListenerAdded = false;
	protected TextWidget m_wVonRange;
	protected TextWidget m_wAlertLevel;
	protected Widget m_wAlertLevelPanel;
	protected Widget m_wTimestampPanel;
	protected Widget m_wSafeZonePanel;
	protected TextWidget m_wSafeZoneText;
	protected bool m_bInSafeZone = false;
	protected bool m_bFullscreenMenuOpen = false;

	protected TextWidget m_wMoneyPrefix;
	protected int m_iDisplayedCash = -1;
	protected int m_iTargetCash = 0;
	protected bool m_bCashRolling = false;
	protected bool m_bCashRollPositive = true;
	protected float m_fCashColorFadeTime = -1;
	protected const float m_fCashColorFadeDuration = 0.6;

	override void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
		s_pThisHud = this;

		m_wPlayerStatsHUD = VerticalLayoutWidget.Cast(m_wRoot.FindAnyWidget("playerStatsHUDv1"));
		if (!m_wPlayerStatsHUD) return;

		// Earplug setup
		AudioSystem.SetMasterVolume(AudioSystem.SFX, NORMAL_VOLUME);
		m_EarplugsIn = false;

		if (!m_wRecording)
			m_wRecording = ImageWidget.Cast(m_wRoot.FindAnyWidget("Recording"));
		if (m_wRecording)
			SetIconState(m_wRecording, false, Color.FromRGBA(168, 85, 247, 255));

		if (!m_wEarplug)
			m_wEarplug = ImageWidget.Cast(m_wRoot.FindAnyWidget("Earplug"));
		if (m_wEarplug)
			SetIconState(m_wEarplug, false, Color.FromRGBA(168, 85, 247, 255));

		if (!m_wMicIcon)
			m_wMicIcon = ImageWidget.Cast(m_wRoot.FindAnyWidget("micVocalIcon"));

		if (!m_EarplugListenerAdded)
		{
			InputManager inputManager = GetGame().GetInputManager();
			if (inputManager)
			{
				inputManager.AddActionListener("ToggleEarplugs", EActionTrigger.DOWN, OnToggleEarplugs);
				m_EarplugListenerAdded = true;
			}
		}

		m_notificationContainer = VerticalLayoutWidget.Cast(m_wRoot.FindAnyWidget("notificationContainer"));
		m_adminWarningContainer = VerticalLayoutWidget.Cast(m_wRoot.FindAnyWidget("adminWarningContainer"));
		m_wProgressContainer = VerticalLayoutWidget.Cast(m_wRoot.FindAnyWidget("progressContainer"));

		m_wJailContainer = HorizontalLayoutWidget.Cast(m_wRoot.FindAnyWidget("jailContainer"));
		if (!m_wJailContainer) return;
		m_wJailTime = TextWidget.Cast(m_wJailContainer.FindAnyWidget("jailTime"));
		m_wPoliceOnlineIndicator = TextWidget.Cast(m_wPlayerStatsHUD.FindAnyWidget("m_policeOnlineIndicator"));
		m_wEMSOnlineIndicator = TextWidget.Cast(m_wPlayerStatsHUD.FindAnyWidget("m_emsOnlineIndicator"));
		m_wTimestampId = TextWidget.Cast(m_wRoot.FindAnyWidget("timestampId"));
		m_wTimestampDateTime = TextWidget.Cast(m_wRoot.FindAnyWidget("timestampDateTime"));
		m_wWaypoint = VerticalLayoutWidget.Cast(m_wRoot.FindAnyWidget("waypoint"));
		m_wWaypointText = TextWidget.Cast(m_wRoot.FindAnyWidget("waypointText"));
		m_wVonRange = TextWidget.Cast(m_wRoot.FindAnyWidget("vonRange"));
		m_wAlertLevel = TextWidget.Cast(m_wRoot.FindAnyWidget("alertLevel"));
		m_wAlertLevelPanel = m_wRoot.FindAnyWidget("alertLevelPanel");
		m_wTimestampPanel = m_wRoot.FindAnyWidget("timestampPanel");
		m_wSafeZonePanel = m_wRoot.FindAnyWidget("safeZonePanel");
		m_wSafeZoneText = TextWidget.Cast(m_wRoot.FindAnyWidget("safeZoneText"));
		UpdateTimestamp();
		
		RL_AlertLevelManagerComponent alertManager = RL_AlertLevelManagerComponent.GetInstance();
		if (alertManager)
			UpdateAlertLevel(alertManager.GetAlertLevel());
	}
	
	void SetVonRangeText(string rangeText, int color)
	{
		if (m_wVonRange)
		{
			m_wVonRange.SetText(rangeText);
			m_wVonRange.SetColorInt(color);
		}
		if (m_wMicIcon)
			m_wMicIcon.SetColorInt(color);
	}

	void UpdateAlertLevel(int level)
	{
		if (!m_wAlertLevel || !m_wAlertLevelPanel) return;
		
		bool elevated = (level > 0);
		m_wAlertLevelPanel.SetVisible(elevated);
		
		if (!elevated) return;
		
		string levelName = RL_AlertLevelManagerComponent.GetAlertLevelName(level);
		int levelColor = RL_AlertLevelManagerComponent.GetAlertLevelColor(level);
		
		m_wAlertLevel.SetText(levelName);
		m_wAlertLevel.SetColorInt(levelColor);
	}

	void SetSafeZoneVisible(bool visible)
	{
		m_bInSafeZone = visible;
		if (!m_wSafeZonePanel) return;
		bool shouldShow = visible && !m_bFullscreenMenuOpen;
		if (m_wSafeZonePanel.IsVisible() != shouldShow)
			m_wSafeZonePanel.SetVisible(shouldShow);
	}

	bool IsInSafeZone()
	{
		return m_bInSafeZone;
	}

	protected void OnToggleEarplugs()
	{
		m_EarplugsIn = !m_EarplugsIn;

		if (m_EarplugsIn)
		{
			AudioSystem.SetMasterVolume(AudioSystem.SFX, EARPLUG_VOLUME);
			EarplugSetVisibility(true);
		}
		else
		{
			AudioSystem.SetMasterVolume(AudioSystem.SFX, NORMAL_VOLUME);
			EarplugSetVisibility(false);
		}
	}

	protected void EarplugSetVisibility(bool state)
	{
		SetIconState(m_wEarplug, state, Color.FromRGBA(168, 85, 247, 255));
	}

	protected void EarplugUpdateIcon(string iconName)
	{
		SetIconState(m_wEarplug, iconName != "", Color.FromRGBA(168, 85, 247, 255));
	}

	protected void SetIconState(ImageWidget icon, bool active, Color activeColor)
	{
		if (!icon) return;
		if (active)
		{
			icon.SetColor(activeColor);
			icon.SetOpacity(0.85);
		}
		else
		{
			icon.SetColor(Color.FromRGBA(82, 82, 91, 255));
			icon.SetOpacity(0.2);
		}
	}

	void UpdateRecordingState()
	{
		if (!m_wRecording || !m_character || Replication.IsServer()) return;

		bool isRecording = false;
		if (m_character.IsPolice())
		{
			RL_BodycamComponent bodycam = RL_BodycamComponent.FindOnCharacter(m_character);
			isRecording = (bodycam && bodycam.IsEnabled());
		}
		else
		{
			ResourceName radioPrefab;
			if (m_character.IsMedic())
				radioPrefab = MEDIC_RADIO_PREFAB;
			else
				radioPrefab = CIV_RADIO_PREFAB;

			InventoryStorageManagerComponent invManager = InventoryStorageManagerComponent.Cast(
				m_character.FindComponent(InventoryStorageManagerComponent)
			);
			if (invManager)
			{
				array<IEntity> items = RL_InventoryUtils.FindItemsByPrefab(invManager, radioPrefab);
				isRecording = (items && items.Count() > 0);
			}
		}

		if (m_bRecordingActive != isRecording)
		{
			m_bRecordingActive = isRecording;
			SetIconState(m_wRecording, isRecording, Color.FromRGBA(168, 85, 247, 255));
		}
	}

	override protected void DisplayControlledEntityChanged(IEntity from, IEntity to)
	{
		if (RL_Utils.IsDedicatedServer()) return;

		if (m_bFullscreenMenuOpen)
			SetFullscreenMenuOpen(false);

		m_character = SCR_ChimeraCharacter.Cast(to);
		if (!m_character) return;

		m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);

		m_DMC = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(m_character);
		m_MC = RL_Comp<RL_MetabolismComponent>.Find(m_character);
		m_world = GetGame().GetWorld();
	}

	void OnAccountUpdated()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (!s_pThisHud || !m_wPlayerStatsHUD || !m_character) return;

		OnCashChange(m_character.GetCash());
		OnJailTimeChange(m_character.GetJailTime());
		UpdateRecordingState();

		if (!m_bBodycamAutoEnabled)
		{
			m_bBodycamAutoEnabled = true;
			m_character.AutoEnableBodycam();
		}
	}

	override protected void DisplayUpdate(IEntity owner, float timeSlice)
	{
		UpdateCashRoll(timeSlice);
		DisplayUpdateFast(owner, timeSlice);

		if (!m_DMC || !m_MC) return;

		m_fLastUpdateTime += timeSlice;
		if (m_fLastUpdateTime < m_fUpdateInterval)
			return;
		m_fLastUpdateTime = 0;

		bool shouldDisplayHud = (!m_bFullscreenMenuOpen && m_character && !m_character.GetCharacterId().IsEmpty() && !m_DMC.IsWaitingForCpr());
		if (m_wPlayerStatsHUD.IsVisible() != shouldDisplayHud)
			m_wPlayerStatsHUD.SetVisible(shouldDisplayHud);

		if (!shouldDisplayHud) return;

		OnHealthChange(Math.Floor(m_DMC.GetHealth()));
		OnHungerChange(m_MC.GetFoodLevel());
		OnThirstChange(m_MC.GetThirstLevel());

		UpdateTimestamp();

	}
	void DisplayUpdateFast(IEntity owner, float timeSlice)
	{
		m_fFastUpdateTime += timeSlice;
		if (m_fFastUpdateTime < m_fFastUpdateInterval)
			return;
		float dt = m_fFastUpdateTime;
		m_fFastUpdateTime = 0;
		
		OnWaypoint();
		UpdateRadialAnimations(dt);
	}

	protected void UpdateRadialAnimations(float dt)
	{
		float t = Math.Clamp(dt * RADIAL_LERP_SPEED, 0, 1);

		if (m_healthRadial && m_fHealthTarget >= 0 && m_fHealthDisplay != m_fHealthTarget)
		{
			m_fHealthDisplay = m_fHealthDisplay + (m_fHealthTarget - m_fHealthDisplay) * t;
			if (Math.AbsFloat(m_fHealthDisplay - m_fHealthTarget) < 0.001)
				m_fHealthDisplay = m_fHealthTarget;
			m_healthRadial.SetProgress(m_fHealthDisplay);
		}

		if (m_hungerRadial && m_fHungerTarget >= 0 && m_fHungerDisplay != m_fHungerTarget)
		{
			m_fHungerDisplay = m_fHungerDisplay + (m_fHungerTarget - m_fHungerDisplay) * t;
			if (Math.AbsFloat(m_fHungerDisplay - m_fHungerTarget) < 0.001)
				m_fHungerDisplay = m_fHungerTarget;
			m_hungerRadial.SetProgress(m_fHungerDisplay);
		}

		if (m_thirstRadial && m_fThirstTarget >= 0 && m_fThirstDisplay != m_fThirstTarget)
		{
			m_fThirstDisplay = m_fThirstDisplay + (m_fThirstTarget - m_fThirstDisplay) * t;
			if (Math.AbsFloat(m_fThirstDisplay - m_fThirstTarget) < 0.001)
				m_fThirstDisplay = m_fThirstTarget;
			m_thirstRadial.SetProgress(m_fThirstDisplay);
		}
	}

	bool m_bIsVisible = false;
	protected int m_iWaypointPadding = 60;
	protected World m_world;
	protected vector m_vWaypointPos = vector.Zero;
	protected vector m_vPreviousWaypointPos = vector.Zero;
	void OnWaypoint()
	{
	
		if(!m_world || !m_character || !m_vWaypointPos || m_vWaypointPos == vector.Zero)
		{	if(m_bIsVisible)
			{
				m_wWaypoint.SetVisible(false);
				m_bIsVisible = false; 
			}
			return;
		}
		vector waypointHudPos = GetGame().GetWorkspace().ProjWorldToScreen(m_vWaypointPos, m_world);
		m_vPreviousWaypointPos = m_vWaypointPos;

		float x = waypointHudPos[0] - m_iWaypointPadding;
        float y = waypointHudPos[1] - m_iWaypointPadding;
        FrameSlot.SetPos(m_wWaypoint, x, y);
		float z = waypointHudPos[2];
		bool shouldBeVisble = z > 0;
		bool isMapOpen = SCR_MapEntity.GetMapInstance() && SCR_MapEntity.GetMapInstance().IsOpen();
		if(isMapOpen)
			shouldBeVisble = false;
		if(shouldBeVisble != m_bIsVisible)
		{
        	m_wWaypoint.SetVisible(shouldBeVisble);
			m_bIsVisible = shouldBeVisble;
		}
		
		if (!m_character)
			return;
		vector characterPos = m_character.GetOrigin();
		float f_distance = vector.Distance(characterPos, m_vWaypointPos);

		string distanceText = "";
		if (f_distance < 1000)
		{
			distanceText = string.Format("%1 m", Math.Round(f_distance).ToString());
		}
		else
		{
			float km = f_distance / 1000.0;
			float simpleKm = Math.Round(km * 10.0) * 0.1;
			distanceText = string.Format("%1 km", simpleKm.ToString());
		}
		m_wWaypointText.SetText(distanceText);
	}
	void SetWaypointPos(vector newPos)
	{
		m_vWaypointPos = newPos;
	}
	void UpdateTimestamp()
	{
		if (!m_wTimestampId || !m_wTimestampDateTime)
			return;
			
		int year, month, day, hour, minute, second;
		System.GetYearMonthDayUTC(year, month, day);
		System.GetHourMinuteSecondUTC(hour, minute, second);
		string monthStr = month.ToString();
		if (month < 10)
			monthStr = "0" + monthStr;
			
		string dayStr = day.ToString();
		if (day < 10)
			dayStr = "0" + dayStr;
			
		string hourStr = hour.ToString();
		if (hour < 10)
			hourStr = "0" + hourStr;
			
		string minuteStr = minute.ToString();
		if (minute < 10)
			minuteStr = "0" + minuteStr;
		
		string chracterId = "";
		if(m_character)
			chracterId = m_character.GetCharacterId();

		m_wTimestampId.SetText(chracterId);
		m_wTimestampDateTime.SetText(string.Format("%1-%2 %3:%4 UTC",
			monthStr, dayStr, hourStr, minuteStr));
	}

	protected void StyleCircle(SCR_RadialProgressBarUIComponent radial, Color ringColor)
	{
		if (!radial) return;

		ImageWidget bar = radial.GetRadialProgressBarWidget();
		if (bar)
			bar.SetColor(ringColor);

		ImageWidget bg = radial.GetBackgroundWidget();
		if (bg)
			bg.SetColor(Color.FromRGBA(0, 0, 0, 128));
	}

	void OnHealthChange(int value)
	{
		if (!m_healthRadial)
		{
			Widget w = m_wPlayerStatsHUD.FindAnyWidget("healthCircle");
			if (w)
				m_healthRadial = SCR_RadialProgressBarUIComponent.Cast(SCR_WidgetTools.FindHandlerInChildren(w, SCR_RadialProgressBarUIComponent));
			if (m_healthRadial)
				StyleCircle(m_healthRadial, Color.FromRGBA(255, 46, 139, 255));
		}

		if (m_healthRadial && m_iPreviousHealth != value)
		{
			m_iPreviousHealth = value;
			m_fHealthTarget = value * 0.01;
			if (m_fHealthDisplay < 0)
			{
				m_fHealthDisplay = m_fHealthTarget;
				m_healthRadial.SetProgress(m_fHealthDisplay);
			}
		}
	}

	void OnThirstChange(float value)
	{
		if (!m_thirstRadial)
		{
			Widget w = m_wPlayerStatsHUD.FindAnyWidget("thirstCircle");
			if (w)
				m_thirstRadial = SCR_RadialProgressBarUIComponent.Cast(SCR_WidgetTools.FindHandlerInChildren(w, SCR_RadialProgressBarUIComponent));
			if (m_thirstRadial)
				StyleCircle(m_thirstRadial, Color.FromRGBA(0, 217, 255, 255));
		}

		if (m_thirstRadial && m_fPreviousThirst != value)
		{
			m_fPreviousThirst = value;
			m_fThirstTarget = value;
			if (m_fThirstDisplay < 0)
			{
				m_fThirstDisplay = m_fThirstTarget;
				m_thirstRadial.SetProgress(m_fThirstDisplay);
			}
		}
	}

	void OnHungerChange(float value)
	{
		if (!m_hungerRadial)
		{
			Widget w = m_wPlayerStatsHUD.FindAnyWidget("hungerCircle");
			if (w)
				m_hungerRadial = SCR_RadialProgressBarUIComponent.Cast(SCR_WidgetTools.FindHandlerInChildren(w, SCR_RadialProgressBarUIComponent));
			if (m_hungerRadial)
				StyleCircle(m_hungerRadial, Color.FromRGBA(255, 115, 102, 255));
		}

		if (m_hungerRadial && m_fPreviousHunger != value)
		{
			m_fPreviousHunger = value;
			m_fHungerTarget = value;
			if (m_fHungerDisplay < 0)
			{
				m_fHungerDisplay = m_fHungerTarget;
				m_hungerRadial.SetProgress(m_fHungerDisplay);
			}
		}
	}

	void OnCashChange(int value)
	{
		if (!m_wMoneyIndicator)
			m_wMoneyIndicator = TextWidget.Cast(m_wPlayerStatsHUD.FindAnyWidget("m_moneyIndicator"));
		if (!m_wMoneyPrefix)
			m_wMoneyPrefix = TextWidget.Cast(m_wPlayerStatsHUD.FindAnyWidget("moneyIcon"));

		if (!m_wMoneyIndicator || m_iPreviousCash == value) return;

		if (m_iPreviousCash >= 0)
		{
			if (m_iDisplayedCash < 0)
				m_iDisplayedCash = m_iPreviousCash;

			m_iTargetCash = value;
			m_bCashRolling = true;
			m_bCashRollPositive = (value > m_iDisplayedCash);
			m_fCashColorFadeTime = -1;

			Color rollColor;
			if (m_bCashRollPositive)
				rollColor = Color.FromRGBA(51, 255, 153, 255);
			else
				rollColor = Color.FromRGBA(255, 46, 139, 255);

			m_wMoneyIndicator.SetColor(rollColor);
			if (m_wMoneyPrefix)
				m_wMoneyPrefix.SetColor(rollColor);
		}
		else
		{
			m_iDisplayedCash = value;
			m_iTargetCash = value;
			m_wMoneyIndicator.SetText(RL_Utils.FormatMoney(value, false));
		}

		m_iPreviousCash = value;
	}

	protected void UpdateCashRoll(float timeSlice)
	{
		if (!m_wMoneyIndicator) return;

		if (m_bCashRolling)
		{
			int remaining = m_iTargetCash - m_iDisplayedCash;
			if (remaining == 0)
			{
				m_bCashRolling = false;
				m_fCashColorFadeTime = 0;
				return;
			}

			float lerp = Math.Clamp(timeSlice * 10.0, 0, 1);
			int step = remaining * lerp;
			if (step == 0)
			{
				if (remaining > 0) step = 1;
				else step = -1;
			}

			m_iDisplayedCash += step;
			m_wMoneyIndicator.SetText(RL_Utils.FormatMoney(m_iDisplayedCash, false));
			return;
		}

		if (m_fCashColorFadeTime < 0) return;

		m_fCashColorFadeTime += timeSlice;
		float t = Math.Clamp(m_fCashColorFadeTime / m_fCashColorFadeDuration, 0, 1);

		if (t >= 1.0)
		{
			Color cashBase = Color.FromRGBA(244, 208, 111, 255);
			m_wMoneyIndicator.SetColor(cashBase);
			if (m_wMoneyPrefix)
				m_wMoneyPrefix.SetColor(cashBase);
			m_fCashColorFadeTime = -1;
			return;
		}

		float et = t * (2.0 - t);

		int fromR, fromG, fromB;
		if (m_bCashRollPositive) { fromR = 51; fromG = 255; fromB = 153; }
		else { fromR = 255; fromG = 46; fromB = 139; }

		int r = fromR + (244 - fromR) * et;
		int g = fromG + (208 - fromG) * et;
		int b = fromB + (111 - fromB) * et;

		Color blended = Color.FromRGBA(r, g, b, 255);
		m_wMoneyIndicator.SetColor(blended);
		if (m_wMoneyPrefix)
			m_wMoneyPrefix.SetColor(blended);
	}

	void OnJailTimeChange(int value)
	{
		if (!m_wJailContainer || !m_wJailTime) return;

		bool isInJail = (value > 0);
		if (m_wJailContainer.IsVisible() != isInJail)
			m_wJailContainer.SetVisible(isInJail);

		if (!isInJail) return;

		if (m_iPreviousJailTime != value)
		{
			m_iPreviousJailTime = value;
			m_wJailTime.SetText(string.Format("%1 MONTHS", value));
		}
	}

	void AddNotification(string content, string title = "", int duration = 5, int type = 0, string imageOverride = "")
	{
		Widget notiWidget = GetGame().GetWorkspace().CreateWidgets(m_notificationLayout, m_notificationContainer);
		if (!notiWidget) return;

		RL_NotificationWidget handler = RL_NotificationWidget.Cast(notiWidget.FindHandler(RL_NotificationWidget));
		if (!handler) return;

		handler.Init(title, content, type, duration, imageOverride);
	}

	void DeleteNotification(string notiId)
	{
		int count = m_activeNotifications.Count();
		if (count < 1 || !m_activeNotifications.Get(notiId))
			return;
		m_notificationContainer.RemoveChild(m_activeNotifications.Get(notiId));
		m_activeNotifications.Remove(notiId);
	}

	void AddIdentity(Widget identityWidget, int duration = 5)
	{
		string notiId = RL_Utils.GenerateRandomUid();
		m_notificationContainer.AddChild(identityWidget);
		m_activeNotifications.Insert(notiId, identityWidget);
		GetGame().GetCallqueue().CallLater(DeleteNotification, duration * 1000, false, notiId);
	}

	Widget CreateActionProgressBar(string title, int totalTime, bool allowConcurrentAction = false)
	{
		if (totalTime <= 0)
		{
			RL_Utils.Notify("Action failed", "ACTION", 5, RL_NotificationType.ERROR);
			return null;
		}
		ReconcileProgressWidgets(); // idk maybe fix bug
		if (!allowConcurrentAction && m_aProgressBarWidgets.Count() > 0)
		{
			RL_Utils.Notify("Action already in progress", "ACTION", 5, RL_NotificationType.ERROR);
			return null;
		}
		Widget progressBar = GetGame().GetWorkspace().CreateWidgets(m_progressBarLayout, m_wProgressContainer);
		RL_ProgressBarWidget progressWidget = RL_ProgressBarWidget.Cast(progressBar.FindHandler(RL_ProgressBarWidget));
		if (!progressWidget) return null;
		m_aProgressBarWidgets.Insert(progressBar);
		progressWidget.GetOnComplete().Insert(OnProgressBarComplete);
		progressWidget.InitProgressBar(title, totalTime);
		return progressBar;
	}
	void ReconcileProgressWidgets()
	{
		foreach (Widget progressBar : m_aProgressBarWidgets)
        {
			//Print("[RL_Hud] ReconcileProgressWidgets foreach loop");
			if(progressBar)
			{
				RL_ProgressBarWidget progressWidget = RL_ProgressBarWidget.Cast(progressBar.FindHandler(RL_ProgressBarWidget));
				if(progressWidget && !progressWidget.IsComplete())
					return;
			}
			OnProgressBarComplete(progressBar);

		}

	}

	void OnProgressBarComplete(Widget progressWidget)
	{
		Print("OnProgressBarComplete");
		Print(progressWidget);
		Print(m_aProgressBarWidgets);
		if (m_aProgressBarWidgets.Contains(progressWidget))
			m_aProgressBarWidgets.RemoveItem(progressWidget);
		delete progressWidget;
	}

	void AddAdminWarning(int duration = 30)
	{
		if (!m_adminWarningContainer)
			return;

		Widget adminWarningWidget = GetGame().GetWorkspace().CreateWidgets(m_adminWarningLayout, m_adminWarningContainer);
		if (!adminWarningWidget)
			return;

		m_activeAdminWarnings.Insert(adminWarningWidget);
		GetGame().GetCallqueue().CallLater(DeleteAdminWarning, duration * 1000, false);
	}

	void DeleteAdminWarning()
	{
		int count = m_activeAdminWarnings.Count();
		if (count < 1)
			return;
		
		m_adminWarningContainer.RemoveChild(m_activeAdminWarnings[0]);
		m_activeAdminWarnings.Remove(0);
	}

	void ShowAdminWarning()
	{
		AddAdminWarning();
	}

	static RL_Hud GetCurrentInstance()
	{
		return s_pThisHud;
	}

	bool GetHudVisible() {
		if (m_wRoot) return m_wRoot.IsVisible();
		return false;
	}

	void SetHudVisible(bool visible)
	{
		if (m_wRoot)
			m_wRoot.SetVisible(visible);
	}

	static void SetFullscreenMenuOpen(bool menuOpen)
	{
		if (!s_pThisHud) return;

		s_pThisHud.m_bFullscreenMenuOpen = menuOpen;

		if (s_pThisHud.m_wPlayerStatsHUD)
			s_pThisHud.m_wPlayerStatsHUD.SetVisible(!menuOpen);

		if (s_pThisHud.m_wTimestampPanel)
			s_pThisHud.m_wTimestampPanel.SetVisible(!menuOpen);

		if (s_pThisHud.m_wSafeZonePanel)
			s_pThisHud.m_wSafeZonePanel.SetVisible(!menuOpen && s_pThisHud.m_bInSafeZone);

		RL_MetabolismHUD metabHud = RL_MetabolismHUD.GetInstance();
		if (metabHud)
			metabHud.SetVisible(!menuOpen);
	}

	void ~RL_Hud()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_character)
			m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
	}
}
