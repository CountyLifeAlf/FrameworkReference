class RL_SpeedRadarHUD
{
	protected static ref RL_SpeedRadarHUD s_Instance;
	protected Widget m_wRoot;
	protected Widget m_wContainer;
	protected TextWidget m_wLockSpeed;
	protected TextWidget m_wLockSpeed2;
	protected TextWidget m_wCurrentSpeed;
	protected TextWidget m_wLockSpeedFake1;
	protected TextWidget m_wLockSpeedFake2;
	protected Widget m_wStripContainer;
	protected TextWidget m_wStripLights;
	protected TextWidget m_wStripSiren;
	protected RL_SirenManagerComponent m_SirenManager;
	protected Vehicle m_SirenVehicle;
	protected bool m_bRadar = true;
	protected float m_fStripY;
	protected static const float STRIP_DROP_NO_RADAR = 194;	// layout units: strip moves down into the radar's place
	protected static const int STRIP_SIGNAL_SETTLE_MS = 150;	// a tone change sets the signal to 0 first, then the tone 100 ms later
	protected static const string SIREN_SIGNAL = "POLICE_SIREN_SIGNAL";
	protected const ResourceName LAYOUT_PATH = "{8E2C578E119C5314}UI/Layouts/SpeedRadar/SpeedRadar.layout";
	protected string m_sLockedSpeed1 = "---";
	protected string m_sLockedSpeed2 = "000";
	protected int m_iLastCurrentSpeed = -1;
	protected int m_iLastLockedSpeed = -1;
	protected Vehicle m_LockedVehicle;
	protected const int SPEED_UPDATE_INTERVAL_MS = 100;
	protected const float MAX_LOCK_DISTANCE = 200;
	
	protected int m_iLastAutoFrontSpeed = -1;
	protected int m_iLastAutoRearSpeed = -1;
	protected bool m_bHasAutoFront;
	protected bool m_bHasAutoRear;
	
	protected const int AUTO_SCAN_INTERVAL_MS = 500;
	protected const float AUTO_RADAR_CONE = 0.866;  // cos(30 deg) 60 degree total cone
	protected const int MIN_AUTO_RADAR_SPEED_KMH = 5;
	protected const float MAX_AUTO_RADAR_DISTANCE = 200;
	
	protected static const ref Color COLOR_RADAR_INACTIVE = new Color(0.0603, 0.0027, 0.0069, 1.0);
	protected static const ref Color COLOR_RADAR_ACTIVE = new Color(0.6622, 0.0196, 0.0411, 1.0);
	// strip windows use the radar's green speed display: active = the speed digits' green, off = just above the window
	protected static const ref Color COLOR_STRIP_ACTIVE = new Color(0.0029, 0.5647, 0.0119, 1.0);
	protected static const ref Color COLOR_STRIP_INACTIVE = new Color(0.0, 0.1144, 0.003, 1.0);
	
	static RL_SpeedRadarHUD GetInstance()
	{
		return s_Instance;
	}

	static RL_SpeedRadarHUD CreateInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_SpeedRadarHUD();
		
		return s_Instance;
	}
	
	void Show()
	{
		ShowFor(null, null, true);
	}

	//! Driver HUD: the lights / siren strip for every siren vehicle, the speed radar under it only when the vehicle has one
	void ShowFor(Vehicle vehicle, RL_SirenManagerComponent manager, bool radar)
	{
		if (RL_Utils.IsDedicatedServer()) return;

		m_SirenVehicle = vehicle;
		m_SirenManager = manager;
		m_bRadar = radar;
		if (!m_wRoot && !CreateWidgets())
			return;

		m_wRoot.SetVisible(true);
		ApplyRadarVisibility();
		RefreshEmergencyStrip();
	}

	protected bool CreateWidgets()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace) return false;
		m_wRoot = workspace.CreateWidgets(LAYOUT_PATH);
		if (!m_wRoot) return false;

		m_wContainer = m_wRoot.FindAnyWidget("SpeedRadarContainer");
		m_wLockSpeed = TextWidget.Cast(m_wRoot.FindAnyWidget("LockSpeed"));
		m_wLockSpeed2 = TextWidget.Cast(m_wRoot.FindAnyWidget("LockSpeed2"));
		m_wCurrentSpeed = TextWidget.Cast(m_wRoot.FindAnyWidget("Speed"));
		m_wLockSpeedFake1 = TextWidget.Cast(m_wRoot.FindAnyWidget("LockSpeedFake1"));
		m_wLockSpeedFake2 = TextWidget.Cast(m_wRoot.FindAnyWidget("LockSpeedFake2"));
		m_wStripContainer = m_wRoot.FindAnyWidget("EmergencyStripContainer");
		m_wStripLights = TextWidget.Cast(m_wRoot.FindAnyWidget("StripLights"));
		m_wStripSiren = TextWidget.Cast(m_wRoot.FindAnyWidget("StripSiren"));
		if (m_wStripContainer)
			m_fStripY = FrameSlot.GetPosY(m_wStripContainer);

		ResetDisplay();
		return true;
	}

	protected void ApplyRadarVisibility()
	{
		if (m_wContainer)
			m_wContainer.SetVisible(m_bRadar);

		if (m_wStripContainer)
		{
			if (m_bRadar)
				FrameSlot.SetPosY(m_wStripContainer, m_fStripY);
			else
				FrameSlot.SetPosY(m_wStripContainer, m_fStripY + STRIP_DROP_NO_RADAR);
		}

		if (m_bRadar)
		{
			StartSpeedUpdate();
			StartAutoScan();
			return;
		}

		StopSpeedUpdate();
		StopAutoScan();
	}

	void Hide()
	{
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (callQueue)
			callQueue.Remove(RefreshEmergencyStrip);

		m_SirenManager = null;
		m_SirenVehicle = null;
		if (m_wRoot)
		{
			m_wRoot.SetVisible(false);
			StopSpeedUpdate();
			StopAutoScan();
		}
	}

	void Destroy()
	{
		StopSpeedUpdate();
		StopAutoScan();
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (callQueue)
			callQueue.Remove(RefreshEmergencyStrip);

		m_LockedVehicle = null;
		m_SirenManager = null;
		m_SirenVehicle = null;
		if (m_wRoot)
		{
			m_wRoot.RemoveFromHierarchy();
			m_wRoot = null;
			m_wContainer = null;
			m_wLockSpeed = null;
			m_wLockSpeed2 = null;
			m_wCurrentSpeed = null;
			m_wLockSpeedFake1 = null;
			m_wLockSpeedFake2 = null;
			m_wStripContainer = null;
			m_wStripLights = null;
			m_wStripSiren = null;
		}
	}

	bool IsShowingFor(RL_SirenManagerComponent manager)
	{
		return manager && manager == m_SirenManager;
	}

	//! Lights on/off and the light mode replicate on the siren manager; its RplProp handlers call this
	void OnSirenStateChanged(RL_SirenManagerComponent manager)
	{
		if (IsShowingFor(manager))
			RefreshEmergencyStrip();
	}

	//! The siren tone arrives as a broadcast POLICE_SIREN_SIGNAL value; let a tone change settle before reading it
	void OnSirenSignalChanged(Vehicle vehicle)
	{
		if (!vehicle || vehicle != m_SirenVehicle)
			return;

		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (!callQueue) return;
		callQueue.Remove(RefreshEmergencyStrip);
		callQueue.CallLater(RefreshEmergencyStrip, STRIP_SIGNAL_SETTLE_MS, false);
	}

	protected void RefreshEmergencyStrip()
	{
		if (!m_wRoot || !m_wStripLights || !m_wStripSiren)
			return;

		if (m_SirenManager && m_SirenManager.AreLightsOn())
			SetStripText(m_wStripLights, GetLightModeLabel(m_SirenManager.GetLightMode()), true);
		else
			SetStripText(m_wStripLights, "OFF", false);

		int tone = GetSirenTone();
		if (tone < 0)
			SetStripText(m_wStripSiren, "---", false);
		else if (tone == 0)
			SetStripText(m_wStripSiren, "OFF", false);
		else
			SetStripText(m_wStripSiren, GetSirenToneLabel(tone), true);
	}

	string GetStripLightsText()
	{
		if (!m_wStripLights) return "";
		return m_wStripLights.GetText();
	}

	string GetStripSirenText()
	{
		if (!m_wStripSiren) return "";
		return m_wStripSiren.GetText();
	}

	protected void SetStripText(TextWidget widget, string text, bool active)
	{
		widget.SetText(text);
		if (active)
			widget.SetColor(COLOR_STRIP_ACTIVE);
		else
			widget.SetColor(COLOR_STRIP_INACTIVE);
	}

	//! -1 = the vehicle has no siren sound (DPW), 0 = off, 1-6 = the POLICE_SIREN_SIGNAL tone
	protected int GetSirenTone()
	{
		if (!m_SirenVehicle || m_SirenVehicle.IsDeleted())
			return -1;

		SignalsManagerComponent signals = SignalsManagerComponent.Cast(m_SirenVehicle.FindComponent(SignalsManagerComponent));
		if (!signals)
			return -1;

		int index = signals.FindSignal(SIREN_SIGNAL);
		if (index < 0)
			return -1;

		return Math.Round(signals.GetSignalValue(index));
	}

	protected static string GetLightModeLabel(int mode)
	{
		switch (mode)
		{
			case RL_SIREN_LIGHT_MODE.Solid: return "STEADY";
			case RL_SIREN_LIGHT_MODE.StaticRWB: return "STATIC";
			case RL_SIREN_LIGHT_MODE.ColorCycle: return "CYCLE";
			case RL_SIREN_LIGHT_MODE.Party: return "PARTY";
			case RL_SIREN_LIGHT_MODE.Directional: return "DIRECT";
		}
		return "SWEEP";
	}

	//! Vehicles_Police_Sirens.acp: tones 1-3 are the fast PoliceAttention sweeps, 4-6 the PoliceWail samples
	protected static string GetSirenToneLabel(int tone)
	{
		if (tone <= 3)
			return "YELP " + tone;
		return "WAIL " + (tone - 3);
	}
	
	protected void StartSpeedUpdate()
	{
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (!callQueue) return;
		callQueue.Remove(UpdateCurrentSpeed);
		callQueue.CallLater(UpdateCurrentSpeed, SPEED_UPDATE_INTERVAL_MS, true);
	}
	
	protected void StopSpeedUpdate()
	{
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (!callQueue) return;
		callQueue.Remove(UpdateCurrentSpeed);
	}
	
	protected void StartAutoScan()
	{
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (!callQueue) return;
		callQueue.Remove(AutoScanNearbyVehicles);
		callQueue.CallLater(AutoScanNearbyVehicles, AUTO_SCAN_INTERVAL_MS, true);
	}
	
	protected void StopAutoScan()
	{
		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		if (!callQueue) return;
		callQueue.Remove(AutoScanNearbyVehicles);
	}
	
	protected void UpdateCurrentSpeed()
	{
		if (!m_wRoot || !m_wRoot.IsVisible())
			return;
		
		if (m_wCurrentSpeed)
		{
			int currentSpeed = GetPlayerVehicleSpeed();
			if (currentSpeed != m_iLastCurrentSpeed)
			{
				m_iLastCurrentSpeed = currentSpeed;
				m_wCurrentSpeed.SetText(FormatSpeed(currentSpeed));
			}
		}
		
		UpdateLockedVehicleSpeed();
	}
	
	protected void UpdateLockedVehicleSpeed()
	{
		if (!m_LockedVehicle) return;
		if (!IsLockedVehicleValid())
		{
			ClearLockedVehicle();
			return;
		}
		
		int lockedSpeed = GetVehicleSpeed(m_LockedVehicle);
		if (lockedSpeed == m_iLastLockedSpeed)
			return;
		
		m_iLastLockedSpeed = lockedSpeed;
		m_sLockedSpeed1 = FormatSpeed(lockedSpeed);
		UpdateDisplay();
	}
	
	protected void AutoScanNearbyVehicles()
	{
		if (!m_wRoot || !m_wRoot.IsVisible())
			return;
		
		IEntity player = GetPlayerEntity();
		if (!player || player.IsDeleted())
		{
			ClearAutoRadar();
			return;
		}
		
		IEntity vehicleEnt = player.GetParent();
		if (!vehicleEnt || vehicleEnt.IsDeleted())
		{
			ClearAutoRadar();
			return;
		}
		vehicleEnt = vehicleEnt.GetRootParent();
		
		Vehicle playerVehicle = Vehicle.Cast(vehicleEnt);
		if (!playerVehicle)
		{
			ClearAutoRadar();
			return;
		}
		
		vector playerPos = playerVehicle.GetOrigin();
		vector vehMat[4];
		playerVehicle.GetWorldTransform(vehMat);
		vector forward = vehMat[2];
		forward[1] = 0;
		float fwdLen = forward.Length();
		if (fwdLen < 0.001)
		{
			ClearAutoRadar();
			return;
		}
		forward = forward * (1.0 / fwdLen);
		
		array<IEntity> nearbyVehicles = RL_Utils.GetNearbyVehicles(playerPos, MAX_AUTO_RADAR_DISTANCE);
		
		Vehicle bestFront = null;
		Vehicle bestRear = null;
		float bestFrontDist = MAX_AUTO_RADAR_DISTANCE + 1;
		float bestRearDist = MAX_AUTO_RADAR_DISTANCE + 1;
		
		if (nearbyVehicles)
		{
			foreach (IEntity ent : nearbyVehicles)
			{
				Vehicle vehicle = Vehicle.Cast(ent);
				if (!vehicle || vehicle.IsDeleted() || vehicle == playerVehicle)
					continue;
				
				int speed = GetVehicleSpeed(vehicle);
				if (speed < MIN_AUTO_RADAR_SPEED_KMH)
					continue;
				
				vector toTarget = vehicle.GetOrigin() - playerPos;
				toTarget[1] = 0;
				float dist = toTarget.Length();
				if (dist < 3)
					continue;
				
				vector dir = toTarget * (1.0 / dist);
				float dot = vector.Dot(forward, dir);
				
				if (dot >= AUTO_RADAR_CONE && dist < bestFrontDist)
				{
					bestFront = vehicle;
					bestFrontDist = dist;
				}

				else if (dot <= -AUTO_RADAR_CONE && dist < bestRearDist)
				{
					bestRear = vehicle;
					bestRearDist = dist;
				}
			}
		}
		
		UpdateAutoFront(bestFront);
		UpdateAutoRear(bestRear);
	}
	
	protected void UpdateAutoFront(Vehicle vehicle)
	{
		if (!vehicle || vehicle.IsDeleted())
		{
			if (m_bHasAutoFront)
			{
				m_bHasAutoFront = false;
				m_iLastAutoFrontSpeed = -1;
				if (m_wLockSpeedFake1)
				{
					m_wLockSpeedFake1.SetText("---");
					m_wLockSpeedFake1.SetColor(COLOR_RADAR_INACTIVE);
				}
			}
			return;
		}
		
		int speed = GetVehicleSpeed(vehicle);
		if (speed == m_iLastAutoFrontSpeed && m_bHasAutoFront)
			return;
		
		m_bHasAutoFront = true;
		m_iLastAutoFrontSpeed = speed;
		if (m_wLockSpeedFake1)
		{
			m_wLockSpeedFake1.SetText(FormatSpeed(speed));
			m_wLockSpeedFake1.SetColor(COLOR_RADAR_ACTIVE);
		}
	}
	
	protected void UpdateAutoRear(Vehicle vehicle)
	{
		if (!vehicle || vehicle.IsDeleted())
		{
			if (m_bHasAutoRear)
			{
				m_bHasAutoRear = false;
				m_iLastAutoRearSpeed = -1;
				if (m_wLockSpeedFake2)
				{
					m_wLockSpeedFake2.SetText("---");
					m_wLockSpeedFake2.SetColor(COLOR_RADAR_INACTIVE);
				}
			}
			return;
		}
		
		int speed = GetVehicleSpeed(vehicle);
		if (speed == m_iLastAutoRearSpeed && m_bHasAutoRear)
			return;
		
		m_bHasAutoRear = true;
		m_iLastAutoRearSpeed = speed;
		if (m_wLockSpeedFake2)
		{
			m_wLockSpeedFake2.SetText(FormatSpeed(speed));
			m_wLockSpeedFake2.SetColor(COLOR_RADAR_ACTIVE);
		}
	}
	
	protected void ClearAutoRadar()
	{
		if (m_bHasAutoFront)
		{
			m_bHasAutoFront = false;
			m_iLastAutoFrontSpeed = -1;
			if (m_wLockSpeedFake1)
			{
				m_wLockSpeedFake1.SetText("---");
				m_wLockSpeedFake1.SetColor(COLOR_RADAR_INACTIVE);
			}
		}
		if (m_bHasAutoRear)
		{
			m_bHasAutoRear = false;
			m_iLastAutoRearSpeed = -1;
			if (m_wLockSpeedFake2)
			{
				m_wLockSpeedFake2.SetText("---");
				m_wLockSpeedFake2.SetColor(COLOR_RADAR_INACTIVE);
			}
		}
	}
	
	protected bool IsLockedVehicleValid()
	{
		if (!m_LockedVehicle) return false;
		Physics physics = m_LockedVehicle.GetPhysics();
		if (!physics) return false;
		
		IEntity player = GetPlayerEntity();
		if (!player) return false;
		
		float distance = vector.Distance(player.GetOrigin(), m_LockedVehicle.GetOrigin());
		if (distance > MAX_LOCK_DISTANCE)
			return false;
		
		return true;
	}
	
	protected IEntity GetPlayerEntity()
	{
		PlayerController playerController = GetGame().GetPlayerController();
		if (!playerController) return null;
		
		return playerController.GetControlledEntity();
	}
	
	protected int GetVehicleSpeed(Vehicle vehicle)
	{
		if (!vehicle || vehicle.IsDeleted())
			return 0;
		
		VehicleWheeledSimulation simulation = VehicleWheeledSimulation.Cast(vehicle.FindComponent(VehicleWheeledSimulation));
		if (simulation)
			return Math.AbsInt(Math.Round(simulation.GetSpeedKmh()));
		
		Physics physics = vehicle.GetPhysics();
		if (physics)
		{
			float speedMs = physics.GetVelocity().Length();
			return Math.Round(speedMs * 3.6);
		}
		
		return 0;
	}
	
	protected int GetPlayerVehicleSpeed()
	{
		IEntity player = GetPlayerEntity();
		if (!player || player.IsDeleted())
			return 0;
		
		IEntity vehicle = player.GetParent();
		if (!vehicle || vehicle.IsDeleted())
			return 0;
		
		vehicle = vehicle.GetRootParent();
		if (!vehicle || vehicle.IsDeleted())
			return 0;
		
		Vehicle playerVehicle = Vehicle.Cast(vehicle);
		if (!playerVehicle)
			return 0;
		
		return GetVehicleSpeed(playerVehicle);
	}
	
	void ResetDisplay()
	{
		m_LockedVehicle = null;
		m_sLockedSpeed1 = "---";
		m_sLockedSpeed2 = "000";
		m_iLastCurrentSpeed = -1;
		m_iLastLockedSpeed = -1;
		UpdateDisplay();
		
		if (m_wCurrentSpeed)
			m_wCurrentSpeed.SetText("000");
		
		m_bHasAutoFront = false;
		m_bHasAutoRear = false;
		m_iLastAutoFrontSpeed = -1;
		m_iLastAutoRearSpeed = -1;
		
		if (m_wLockSpeedFake1)
		{
			m_wLockSpeedFake1.SetText("---");
			m_wLockSpeedFake1.SetColor(COLOR_RADAR_INACTIVE);
		}
		if (m_wLockSpeedFake2)
		{
			m_wLockSpeedFake2.SetText("---");
			m_wLockSpeedFake2.SetColor(COLOR_RADAR_INACTIVE);
		}
	}
	
	void UpdateDisplay()
	{
		if (m_wLockSpeed)
		{
			m_wLockSpeed.SetText(m_sLockedSpeed1);
			if (m_LockedVehicle)
				m_wLockSpeed.SetColor(COLOR_RADAR_ACTIVE);
			else
				m_wLockSpeed.SetColor(COLOR_RADAR_INACTIVE);
		}
		
		if (m_wLockSpeed2)
		{
			m_wLockSpeed2.SetText(m_sLockedSpeed2);
			if (m_sLockedSpeed2 != "000")
				m_wLockSpeed2.SetColor(COLOR_RADAR_ACTIVE);
			else
				m_wLockSpeed2.SetColor(COLOR_RADAR_INACTIVE);
		}
	}
	
	void SetLockedVehicle(Vehicle vehicle)
	{
		m_LockedVehicle = vehicle;
		m_iLastLockedSpeed = -1;
		
		if (vehicle)
		{
			int speed = GetVehicleSpeed(vehicle);
			m_iLastLockedSpeed = speed;
			m_sLockedSpeed1 = FormatSpeed(speed);
			UpdateDisplay();
		}
	}
	
	void ClearLockedVehicle()
	{
		m_LockedVehicle = null;
		m_sLockedSpeed2 = m_sLockedSpeed1;
		m_sLockedSpeed1 = "---";
		m_iLastLockedSpeed = -1;
		UpdateDisplay();
	}
	
	Vehicle GetLockedVehicle()
	{
		return m_LockedVehicle;
	}
	
	bool HasLockedVehicle()
	{
		return m_LockedVehicle != null;
	}
	
	protected string FormatSpeed(int speed)
	{
		if (speed < 10)
			return string.Format("00%1", speed);
		else if (speed < 100)
			return string.Format("0%1", speed);
		else
			return speed.ToString();
	}
/*
	void ~RL_SpeedRadarHUD()
	{
		StopSpeedUpdate();
		StopAutoScan();
		Destroy();
		s_Instance = null;
	}
*/
	void OnDelete(IEntity owner) {
		Print("[RL_SpeedRadarHUD] OnDelete " + owner);
		Destroy();
		s_Instance = null;
	}
}
