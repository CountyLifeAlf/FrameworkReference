class RL_SirenManagerComponentClass : ScriptComponentClass
{
}

// This component goes on the vehicle, all entities with SirenLightComp register to it
class RL_SirenManagerComponent : ScriptComponent
{
	protected Vehicle m_vehicle;
	protected SlotManagerComponent m_slotManager;
	protected RL_SpeedRadarHUD m_radarHUD;

	protected ref array<RL_SirenLightComponent> m_LightbarLights = {};
	protected ref array<RL_SirenLightComponent> m_SideLights = {};

	[Attribute(defvalue: "0", desc: "Has Speed Radar?")]
	protected bool m_bHasSpeedRadar;

	[Attribute(defvalue: "400", desc: "Side lights: left/right alternate interval (ms)", category: "Light Pattern")]
	protected float m_ToggleInterval;

	[Attribute(defvalue: "200", desc: "Side lights: middle strobe interval (ms)", category: "Light Pattern")]
	protected float m_MiddleInterval;

	[Attribute(defvalue: "600", desc: "Static mode: color change interval (ms)", category: "Light Pattern")]
	protected float m_StaticColorInterval;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, desc: "Colours used by the static, colour-cycle and side-light modes", enums: ParamEnumArray.FromEnum(RL_SIREN_PALETTE), category: "Light Pattern")]
	protected RL_SIREN_PALETTE m_ePalette;

	[Attribute(defvalue: "0", desc: "Lightbar centre: lights with an index at or below it are the left half. 0 = half the light count. When set, the centre-out sweep only runs out to the furthest registered light", category: "Light Pattern")]
	protected int m_iLightbarCenter;

	protected int m_iLightbarMaxDist;

	[RplProp(onRplName: "OnLightStateChanged")]
    protected bool m_lightsOn = false;

	[RplProp(onRplName: "OnLightModeChanged")]
	protected int m_iLightMode = RL_SIREN_LIGHT_MODE.Pattern;
	
	bool HasSpeedRadar()
	{
		return m_bHasSpeedRadar;
	}

	bool AreLightsOn()
	{
		return m_lightsOn;
	}

	int GetLightMode()
	{
		return m_iLightMode;
	}

	// The driver HUD strip shows the light state; the instance only reacts when it is showing this vehicle
	protected void NotifyHud()
	{
		RL_SpeedRadarHUD hud = RL_SpeedRadarHUD.GetInstance();
		if (hud)
			hud.OnSirenStateChanged(this);
	}

	override void OnPostInit(IEntity owner)
	{
		EventHandlerManagerComponent ev = RL_Comp<EventHandlerManagerComponent>.Find(owner);
		if (ev)
		{
			ev.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
			ev.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		IEntity eOwnerRoot = eOwner.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted()) return;

		m_vehicle = Vehicle.Cast(eOwnerRoot);
		m_slotManager = RL_Comp<SlotManagerComponent>.Find(m_vehicle);
		

		//In case lights are on when loaded
		if(m_lightsOn)
			OnLightStateChanged();
	}
	
	
	protected void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (Replication.IsServer())
			ServerCheckDriverSeat(mgr, occupant, managerId, slotID);

		if(RL_Utils.IsDedicatedServer()) return;

		if(RL_Utils.GetLocalCharacterEntity() != occupant || mgr.FindCompartment(slotID).Type() != PilotCompartmentSlot)
			return;
		
		GetGame().GetInputManager().RemoveActionListener("RL_SirenToggleAction", EActionTrigger.DOWN, OnSirenToggle);
        GetGame().GetInputManager().RemoveActionListener("RL_SirenCycleAction", EActionTrigger.DOWN, OnSirenCycle);
        GetGame().GetInputManager().RemoveActionListener("RL_HornCycleAction", EActionTrigger.DOWN, OnHornCycle);
		GetGame().GetInputManager().RemoveActionListener("RL_SirenLightAction", EActionTrigger.DOWN, OnLightToggle);
		GetGame().GetInputManager().RemoveActionListener("RL_SirenLightModeAction", EActionTrigger.DOWN, OnLightModeCycle);
		
		if (m_bHasSpeedRadar)
			GetGame().GetInputManager().RemoveActionListener("RL_SpeedRadarAction", EActionTrigger.DOWN, OnSpeedRadar);

		if (m_radarHUD && m_radarHUD.IsShowingFor(this))
		{
			m_radarHUD.Hide();
			m_radarHUD.OnDelete(vehicle);
		}
		m_radarHUD = null;
	}
	
	// No one left to switch the siren off once the driver seat empties, so the server does it.
	protected void ServerCheckDriverSeat(BaseCompartmentManagerComponent mgr, IEntity leaver, int managerId, int slotID)
	{
		if (!m_vehicle || !mgr) return;
		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		if (!slot || slot.Type() != PilotCompartmentSlot) return;
		// The leaver may still be listed as occupant while this event runs; anyone else means the seat is taken.
		IEntity occupant = slot.GetOccupant();
		if (occupant && occupant != leaver) return;
		m_vehicle.TurnOffSirenSound();
	}

	protected void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if(RL_Utils.IsDedicatedServer()) return;

		// Enable siren controls if current player entered the pilot compartment
		if(RL_Utils.GetLocalCharacterEntity() != occupant || mgr.FindCompartment(slotID).Type() != PilotCompartmentSlot)
			return;
		
		GetGame().GetInputManager().AddActionListener("RL_SirenToggleAction", EActionTrigger.DOWN, OnSirenToggle);
        GetGame().GetInputManager().AddActionListener("RL_SirenCycleAction", EActionTrigger.DOWN, OnSirenCycle);
        GetGame().GetInputManager().AddActionListener("RL_HornCycleAction", EActionTrigger.DOWN, OnHornCycle);
		GetGame().GetInputManager().AddActionListener("RL_SirenLightAction", EActionTrigger.DOWN, OnLightToggle);
		GetGame().GetInputManager().AddActionListener("RL_SirenLightModeAction", EActionTrigger.DOWN, OnLightModeCycle);
		
		if (m_bHasSpeedRadar)
			GetGame().GetInputManager().AddActionListener("RL_SpeedRadarAction", EActionTrigger.DOWN, OnSpeedRadar);

		// Lights / siren strip for every siren vehicle; the speed radar under it only when this one has a radar
		m_radarHUD = RL_SpeedRadarHUD.CreateInstance();
		if (m_radarHUD)
			m_radarHUD.ShowFor(m_vehicle, this, m_bHasSpeedRadar);
	}

	//void ~RL_SirenManagerComponent()
	override protected void OnDelete(IEntity owner) {
		Print("[RL_SirenManagerComponent] OnDelete " + owner);
		if (RL_Utils.IsDedicatedServer()) return;

		if (GetGame() && GetGame().GetCallqueue()) GetGame().GetCallqueue().Remove(AnimateLights);

		if (GetGame() && GetGame().GetInputManager()) {
			GetGame().GetInputManager().RemoveActionListener("RL_SirenToggleAction", EActionTrigger.DOWN, OnSirenToggle);
			GetGame().GetInputManager().RemoveActionListener("RL_SirenCycleAction", EActionTrigger.DOWN, OnSirenCycle);
			GetGame().GetInputManager().RemoveActionListener("RL_HornCycleAction", EActionTrigger.DOWN, OnHornCycle);
			GetGame().GetInputManager().RemoveActionListener("RL_SirenLightAction", EActionTrigger.DOWN, OnLightToggle);
			GetGame().GetInputManager().RemoveActionListener("RL_SirenLightModeAction", EActionTrigger.DOWN, OnLightModeCycle);
			if (m_bHasSpeedRadar) GetGame().GetInputManager().RemoveActionListener("RL_SpeedRadarAction", EActionTrigger.DOWN, OnSpeedRadar);
		}

		if (m_radarHUD && m_radarHUD.IsShowingFor(this))
			m_radarHUD.OnDelete(owner);
	}

	protected void OnSirenToggle(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;

        Rpc(RpcAsk_OnSirenToggle, character.GetCharacterId());
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_OnSirenToggle(string characterid)
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_OnSirenToggle", eOwner);
		if(!m_vehicle) return;
		m_vehicle.ToggleSirenSound(characterid);
	}
    protected void OnSirenCycle(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;

		Rpc(RpcAsk_OnSirenCycle);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_OnSirenCycle()
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_OnSirenCycle", eOwner);
		if(!m_vehicle) return;
		m_vehicle.CycleSirenSound();
	}
    protected void OnHornCycle(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;

        Rpc(RpcAsk_OnHornCycle);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_OnHornCycle()
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_OnHornCycle", eOwner);
		if(!m_vehicle) return;
		m_vehicle.CycleHornSound();
	}
	protected void OnLightToggle(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;

		Rpc(RpcAsk_OnLightToggle);
	}
	protected void OnLightModeCycle(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;

		Rpc(RpcAsk_OnLightModeCycle);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OnLightModeCycle()
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_OnLightModeCycle", eOwner);
		if(!Replication.IsServer()) return;
		m_iLightMode++;
		// directional is a traffic advisor for LVSO / LVFR only
		if (m_iLightMode == RL_SIREN_LIGHT_MODE.Directional && m_ePalette == RL_SIREN_PALETTE.Dpw)
			m_iLightMode++;
		if (m_iLightMode > RL_SIREN_LIGHT_MODE.Directional)
			m_iLightMode = RL_SIREN_LIGHT_MODE.Pattern;
		Replication.BumpMe();
		OnLightModeChanged();
	}
	void OnLightModeChanged()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		NotifyHud();
		if(m_lightsOn)
		{
			ResetPatternState();
			ScheduleAnimation();
			AnimateLights();
		}
	}

	// Party and directional run on a faster tick so their flashes stay crisp; every other mode keeps ANIM_TICK_MS
	protected void ScheduleAnimation()
	{
		m_iAnimTickMs = ANIM_TICK_MS;
		if (m_iLightMode == RL_SIREN_LIGHT_MODE.Party || m_iLightMode == RL_SIREN_LIGHT_MODE.Directional)
			m_iAnimTickMs = PARTY_TICK_MS;
		GetGame().GetCallqueue().Remove(AnimateLights);
		GetGame().GetCallqueue().CallLater(AnimateLights, m_iAnimTickMs, true);
	}
	
	protected void OnSpeedRadar(float value, EActionTrigger trigger)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted())
			return;

		character.OnSpeedRadar();
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_OnLightToggle()
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_OnLightToggle", eOwner);
		if(!Replication.IsServer()) return;
		m_lightsOn = !m_lightsOn;
		Replication.BumpMe();
		OnLightStateChanged();
	}
	void OnLightStateChanged()
	{
		Print("OnLightStateChanged m_lightsOn: " + m_lightsOn);
		if(RL_Utils.IsDedicatedServer()) return;
		NotifyHud();
		if(m_lightsOn)
		{
			m_iTimeOn = 0;
			ResetPatternState();
			ScheduleAnimation();
			// First frame immediately instead of waiting for the first tick
			AnimateLights();

		} else {
			TurnOffLights();
			GetGame().GetCallqueue().Remove(AnimateLights);
		}

	}
	const int ANIM_TICK_MS = 200;
	protected static const int PARTY_TICK_MS = 100;
	protected int m_iAnimTickMs = ANIM_TICK_MS;
	protected float m_iMaxTimeOn = 3600000;
	protected float m_iTimeOn = 0;
	void AnimateLights()
	{
		if (RL_Utils.IsDedicatedServer() || !m_lightsOn || m_iTimeOn > m_iMaxTimeOn)
		{
			Print("[RL_SirenManagerComponent] AnimateLights internal shut off");
			TurnOffLights();
			GetGame().GetCallqueue().Remove(AnimateLights);
			return;
		}
		m_iTimeOn += m_iAnimTickMs;

		switch (m_iLightMode)
		{
			case RL_SIREN_LIGHT_MODE.Solid:
				AnimateSolid();
				return;
			case RL_SIREN_LIGHT_MODE.StaticRWB:
				AnimateStaticRWB();
				return;
			case RL_SIREN_LIGHT_MODE.ColorCycle:
				AnimateColorCycle();
				return;
			case RL_SIREN_LIGHT_MODE.Party:
				AnimateParty();
				return;
			case RL_SIREN_LIGHT_MODE.Directional:
				AnimateDirectional();
				return;
		}

		if(!m_SideLights.IsEmpty())
			AnimateSideLights();
		if(!m_LightbarLights.IsEmpty())
			AnimateLightBar();
	}
	void RegisterLightbarLight(RL_SirenLightComponent light)
	{
		//Print("[RL_SirenManagerComponent] RegisterLightbarLight");
		m_LightbarLights.Insert(light);
		if (m_iLightbarCenter > 0)
		{
			int dist = GetLightbarDistance(light.GetIndex(), m_iLightbarCenter);
			if (dist > m_iLightbarMaxDist)
				m_iLightbarMaxDist = dist;
		}
	}

	// Steps from the centre: left half counts down from half, right half counts up from half + 1
	protected static int GetLightbarDistance(int index, int half)
	{
		if (index <= half)
			return half - index;
		return index - half - 1;
	}
	void RegisterSideLight(RL_SirenLightComponent light)
	{
		m_SideLights.Insert(light);
	}
	void TurnOffLights()
	{
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			light.TurnOff();
		}
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			light.TurnOff();
		}
	}
	void ResetLightColors()
	{
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			light.ResetColor();
		}
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			light.ResetColor();
		}
	}
	protected void ResetPatternState()
	{
		m_LeftToggle = true;
		m_LeftColorToggle = true;
		m_RightColorToggle = false;
		m_LastToggleTime = 0;
		m_MiddleToggle = true;
		m_MiddleToggleTime = 0;
		m_Step = 0;
		m_Reverse = false;
		m_Mode = 0;
		m_FlashStep = 0;
		m_iStaticColorIndex = 0;
		m_StaticColorTime = 0;
		m_iPartyStep = 0;
		m_iDirectionalStep = 0;
		ResetLightColors();
	}

	// Same vectors the LED prefabs author in m_EmissiveColor, packed the same way RL_SirenLightComponent does
	static const vector PALETTE_RED = "1 0 0";
	static const vector PALETTE_WHITE = "1 1 1";
	static const vector PALETTE_BLUE = "0 0.125 0.502";
	static const vector PALETTE_ORANGE = "1 0.271 0";

	protected static int PackPaletteColor(vector rgb)
	{
		return Color.FromVector(rgb.Normalized()).PackToInt();
	}

	protected int GetPaletteSize()
	{
		if (m_ePalette == RL_SIREN_PALETTE.Police)
			return 3;
		return 2;
	}

	// Slot 0 is the primary colour and slot 1 the secondary one in every palette (side lights use those two)
	protected int GetPaletteColor(int slot)
	{
		if (m_ePalette == RL_SIREN_PALETTE.Dpw)
		{
			if (slot % 2 == 0) return PackPaletteColor(PALETTE_ORANGE);
			return PackPaletteColor(PALETTE_WHITE);
		}
		if (m_ePalette == RL_SIREN_PALETTE.Fire)
		{
			if (slot % 2 == 0) return PackPaletteColor(PALETTE_RED);
			return PackPaletteColor(PALETTE_WHITE);
		}
		switch (slot % 3)
		{
			case 0: return PackPaletteColor(PALETTE_RED);
			case 1: return PackPaletteColor(PALETTE_WHITE);
		}
		return PackPaletteColor(PALETTE_BLUE);
	}

	bool m_LeftToggle = true;
	bool m_LeftColorToggle = true;
	bool m_RightColorToggle = false;
	float m_LastToggleTime = 0;

	float m_MiddleToggleTime = 0;
	bool m_MiddleToggle = true;

	void AnimateSideLights()
	{
		float currentTime = GetGame().GetWorld().GetWorldTime();

		// Toggle left/right pattern
		if (currentTime - m_LastToggleTime >= m_ToggleInterval)
		{
			m_LeftToggle = !m_LeftToggle;
			m_LastToggleTime = currentTime;
			if (m_LeftToggle)
				m_LeftColorToggle = !m_LeftColorToggle;
			else
				m_RightColorToggle = !m_RightColorToggle;
		}

		// Toggle middle strobe pattern
		if (currentTime - m_MiddleToggleTime >= m_MiddleInterval)
		{
			m_MiddleToggle = !m_MiddleToggle;
			m_MiddleToggleTime = currentTime;
		}

		int primary = GetPaletteColor(0);
		int secondary = GetPaletteColor(1);
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			RL_SIREN_LIGHT_SIDE_POS side = light.GetSidePos();
			switch (side)
			{
				case RL_SIREN_LIGHT_SIDE_POS.LEFT:
				{
					if (m_LeftToggle)
					{
						if (m_LeftColorToggle)
							light.SetColor(primary);
						else
							light.SetColor(secondary);
						light.TurnOn();
					}
					else
						light.TurnOff();
					break;
				}
				case RL_SIREN_LIGHT_SIDE_POS.RIGHT:
				{
					if (!m_LeftToggle)
					{
						if (m_RightColorToggle)
							light.SetColor(secondary);
						else
							light.SetColor(primary);
						light.TurnOn();
					}
					else
						light.TurnOff();
					break;
				}
				case RL_SIREN_LIGHT_SIDE_POS.MIDDLE:
				{
					if (m_MiddleToggle)
						light.TurnOn();
					else
						light.TurnOff();
					break;
				}
			}
		}
	}

	protected int m_Step = 0;
	protected bool m_Reverse = false;
	protected int m_Mode = 0; // 0 = Center wipe, 1 = Flash Left-Right
	protected int m_FlashStep = 0;
	protected int m_FlashCount = 6; // Number of flash cycles before returning to mode 0

	// Lightbar animation sets explicit on/off state every tick so it can never drift out of phase.
	// Both sub-modes keep exactly half the bar lit so the bar is never dark.
	void AnimateLightBar()
	{
		int totalLights = m_LightbarLights.Count();
		if(totalLights < 2) return;
		int half = totalLights / 2;
		int maxDist = totalLights - half - 1;
		if (m_iLightbarCenter > 0)
		{
			half = m_iLightbarCenter;
			maxDist = m_iLightbarMaxDist;
		}

		if (m_Mode == 0)
		{
			// One half fills outward from center while the other half empties outward from center
			foreach (RL_SirenLightComponent light : m_LightbarLights)
			{
				if (!light) continue;
				int index = light.GetIndex();
				bool isLeft = index <= half;
				int dist;
				if (isLeft)
					dist = half - index;
				else
					dist = index - half - 1;

				bool fillingSide = (isLeft != m_Reverse);
				bool lit;
				if (fillingSide)
					lit = dist <= m_Step;
				else
					lit = dist > m_Step;

				if (lit) light.TurnOn();
				else light.TurnOff();
			}

			m_Step++;
			if (m_Step > maxDist)
			{
				m_Step = 0;
				if (m_Reverse)
				{
					m_Reverse = false;
					m_Mode = 1;
					m_FlashStep = 0;
				}
				else
					m_Reverse = true;
			}
		}
		else if (m_Mode == 1)
		{
			bool flashLeft = (m_FlashStep % 2 == 0);

			foreach (RL_SirenLightComponent light : m_LightbarLights)
			{
				if (!light) continue;
				bool isLeft = light.GetIndex() <= half;
				if (isLeft == flashLeft) light.TurnOn();
				else light.TurnOff();
			}

			m_FlashStep++;
			if (m_FlashStep >= m_FlashCount * 2)
			{
				m_Mode = 0;
				m_Step = 0;
				m_Reverse = false;
			}
		}
	}

	// All lights held on in their prefab colors, no animation
	void AnimateSolid()
	{
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			light.TurnOn();
		}
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			light.TurnOn();
		}
	}

	// All lights held on, colored red/white/blue repeating along the bar, no animation
	void AnimateStaticRWB()
	{
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			light.SetColor(GetPaletteColor(light.GetIndex() - 1));
			light.TurnOn();
		}
		foreach (int i, RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			light.SetColor(GetPaletteColor(i));
			light.TurnOn();
		}
	}

	protected int m_iStaticColorIndex = 0;
	protected float m_StaticColorTime = 0;

	// All lights held on, cycling red -> white -> blue together
	void AnimateColorCycle()
	{
		float currentTime = GetGame().GetWorld().GetWorldTime();
		if (currentTime - m_StaticColorTime >= m_StaticColorInterval)
		{
			m_iStaticColorIndex = (m_iStaticColorIndex + 1) % GetPaletteSize();
			m_StaticColorTime = currentTime;
		}

		int color = GetPaletteColor(m_iStaticColorIndex);

		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			light.SetColor(color);
			light.TurnOn();
		}
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			light.SetColor(color);
			light.TurnOn();
		}
	}

	protected int m_iPartyStep = 0;
	protected static const int PARTY_SCAN_TRIPS = 2;		// scanner sweeps side to side and back, twice
	protected static const int PARTY_QUAD_ROUNDS = 3;		// quad flash: driver side four flashes, then passenger side
	protected static const int PARTY_RIPPLES = 3;			// a ring runs out from the centre and back
	protected static const int PARTY_ODD_EVEN_TICKS = 16;	// alternate rows swap every 2 ticks
	protected static const int PARTY_STROBE_TICKS = 8;		// whole vehicle on / off

	// Party mode: the vehicle's own colours (red/blue, red/white, orange/white), only the timing changes.
	// Scanner, quad flash, centre ripple, odd/even rows and a full strobe, looping on PARTY_TICK_MS (~12 s).
	// Animated locally like the other patterns; only the mode replicates.
	protected void AnimateParty()
	{
		int totalLights = m_LightbarLights.Count();
		int half = totalLights / 2;
		int maxDist = totalLights - half - 1;
		if (m_iLightbarCenter > 0)
		{
			half = m_iLightbarCenter;
			maxDist = m_iLightbarMaxDist;
		}
		if (maxDist < 0)
			maxDist = 0;

		// positions across the vehicle: 0 = driver side outermost .. 2 * maxDist + 1 = passenger side outermost
		int positions = 2 * maxDist + 2;
		int scanTicks = 2 * (positions - 1) * PARTY_SCAN_TRIPS;
		int quadTicks = 16 * PARTY_QUAD_ROUNDS;
		int rippleTicks = 2 * (maxDist + 1) * PARTY_RIPPLES;
		int loopTicks = scanTicks + quadTicks + rippleTicks + PARTY_ODD_EVEN_TICKS + PARTY_STROBE_TICKS;
		int step = m_iPartyStep;
		m_iPartyStep = (m_iPartyStep + 1) % loopTicks;

		bool leftAny;
		bool rightAny;
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			bool isLeft = light.GetIndex() <= half;
			int dist = GetLightbarDistance(light.GetIndex(), half);
			if (IsPartyLit(step, isLeft, dist, maxDist, positions, scanTicks, quadTicks, rippleTicks))
			{
				light.TurnOn();
				if (isLeft) leftAny = true;
				else rightAny = true;
			}
			else
				light.TurnOff();
		}

		// ambulance side lights follow their side; the middle ones light with either side
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			RL_SIREN_LIGHT_SIDE_POS pos = light.GetSidePos();
			bool lit = (pos == RL_SIREN_LIGHT_SIDE_POS.LEFT && leftAny) || (pos == RL_SIREN_LIGHT_SIDE_POS.RIGHT && rightAny);
			if (pos == RL_SIREN_LIGHT_SIDE_POS.MIDDLE)
				lit = leftAny || rightAny;
			if (lit) light.TurnOn();
			else light.TurnOff();
		}
	}

	protected bool IsPartyLit(int step, bool isLeft, int dist, int maxDist, int positions, int scanTicks, int quadTicks, int rippleTicks)
	{
		// scanner: one position lit, sweeping across the vehicle and back
		if (step < scanTicks)
		{
			int sweep = positions - 1;
			int t = step % (2 * sweep);
			int at = t;
			if (t > sweep)
				at = 2 * sweep - t;
			int pos = maxDist + 1 + dist;
			if (isLeft)
				pos = maxDist - dist;
			return pos == at;
		}
		step -= scanTicks;

		// quad flash: on/off four times on the driver side, then four on the passenger side
		if (step < quadTicks)
		{
			int t = step % 16;
			bool leftTurn = t < 8;
			return leftTurn == isLeft && (t % 8) < 7 && (t % 2) == 0;
		}
		step -= quadTicks;

		// ripple: a single ring runs out from the centre, then back in
		if (step < rippleTicks)
		{
			int span = maxDist + 1;
			int t = step % (2 * span);
			int ring = t;
			if (t >= span)
				ring = 2 * span - 1 - t;
			return dist == ring;
		}
		step -= rippleTicks;

		// odd / even rows swap
		if (step < PARTY_ODD_EVEN_TICKS)
			return (dist % 2) == ((step / 2) % 2);
		step -= PARTY_ODD_EVEN_TICKS;

		// full strobe
		return (step % 2) == 0;
	}

	protected int m_iDirectionalStep = 0;
	protected static const int DIRECTIONAL_HOLD_TICKS = 4;	// arrow fully lit
	protected static const int DIRECTIONAL_GAP_TICKS = 2;	// edges dark before the next build

	// Directional (traffic advisor, LVSO / LVFR): orange builds from the middle out to both edges ("go around"),
	// while the middle of the bar swaps blue/white (police) or red/white (fire) between its two halves.
	// Middle = the inner rings (up to (maxDist - 1) / 2 from the centre), edges = the rest.
	protected void AnimateDirectional()
	{
		int totalLights = m_LightbarLights.Count();
		int half = totalLights / 2;
		int maxDist = totalLights - half - 1;
		if (m_iLightbarCenter > 0)
		{
			half = m_iLightbarCenter;
			maxDist = m_iLightbarMaxDist;
		}
		if (maxDist < 0)
			maxDist = 0;

		int middleMax = (maxDist - 1) / 2;
		int edgeRings = maxDist - middleMax;
		int cycle = edgeRings + DIRECTIONAL_HOLD_TICKS + DIRECTIONAL_GAP_TICKS;
		int step = m_iDirectionalStep;
		m_iDirectionalStep = (m_iDirectionalStep + 1) % (cycle * 2);
		int build = step % cycle;

		int orange = PackPaletteColor(PALETTE_ORANGE);
		int white = PackPaletteColor(PALETTE_WHITE);
		int middleColor = PackPaletteColor(PALETTE_BLUE);
		if (m_ePalette == RL_SIREN_PALETTE.Fire)
			middleColor = PackPaletteColor(PALETTE_RED);
		bool swap = ((step / 3) % 2) == 1;

		// SetColor writes the material on every call, so colours are only set when they change:
		// the middle when it swaps (every 3 ticks), the orange edges on step 0 (right after ResetLightColors)
		bool recolorMiddle = (step % 3) == 0;
		bool recolorEdges = step == 0;

		bool edgesLit;
		foreach (RL_SirenLightComponent light : m_LightbarLights)
		{
			if (!light) continue;
			bool isLeft = light.GetIndex() <= half;
			int dist = GetLightbarDistance(light.GetIndex(), half);
			if (dist <= middleMax)
			{
				if (recolorMiddle)
				{
					if (isLeft != swap)
						light.SetColor(middleColor);
					else
						light.SetColor(white);
				}
				light.TurnOn();
				continue;
			}

			if (recolorEdges)
				light.SetColor(orange);
			int ring = dist - middleMax;
			if (build < edgeRings + DIRECTIONAL_HOLD_TICKS && ring <= build + 1)
			{
				light.TurnOn();
				edgesLit = true;
			}
			else
				light.TurnOff();
		}

		// ambulance side lights: the side ones join the orange arrow, the middle ones the centre swap
		foreach (RL_SirenLightComponent light : m_SideLights)
		{
			if (!light) continue;
			if (light.GetSidePos() == RL_SIREN_LIGHT_SIDE_POS.MIDDLE)
			{
				if (recolorMiddle)
				{
					if (swap)
						light.SetColor(white);
					else
						light.SetColor(middleColor);
				}
				light.TurnOn();
				continue;
			}

			if (recolorEdges)
				light.SetColor(orange);
			if (edgesLit)
				light.TurnOn();
			else
				light.TurnOff();
		}
	}
}

sealed enum RL_SIREN_LIGHT_MODE {
	Pattern,
	Solid = 1,
	StaticRWB = 2,
	ColorCycle = 3,
	Party = 4,
	Directional = 5,
}

// Police = red, white, blue; Dpw = orange, white; Fire = red, white
sealed enum RL_SIREN_PALETTE {
	Police,
	Dpw = 1,
	Fire = 2,
}
