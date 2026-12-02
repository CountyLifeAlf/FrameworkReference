//------------------------------------------------------------------------------------------------
//! How an NARC_ClubLight fixture's colour behaves over time. Kept as a plain enum (not four
//! separate bool flags) so a designer picks exactly one behaviour from a combo box instead of
//! having to know which flag combinations are meaningful.
enum ENARC_ClubLightMode
{
	RAINBOW,	//!< Continuous hue rotation - the "rainbow variant" for every fixture.
	PALETTE,	//!< Slow crossfade between up to three designer-set colours (chase/wash look).
	STROBE,		//!< Hard on/off square wave, optionally stepping through the palette per flash.
	STATIC		//!< Sets ColourA once and stops ticking. Cheapest option for a fixed-colour fixture.
}

[ComponentEditorProps(category: "GameScripted/NARC_CLUBFX", description: "Drives a LightEntity's colour: rainbow cycle, palette crossfade, strobe, or a single static colour. Attach directly on the LightEntity child of an NARC_ClubLight_* fixture.")]
class NARC_ClubLightColorCycleComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Client-local colour driver for nightclub light fixtures (moving heads, laser fans/grids, PAR
//! washes, strobe pods). Visual only - skipped on dedicated servers, same convention as
//! ARGH_EnergyOrbAnimComponent and ARGH_PiggyRainbowSpeedComponent.
//!
//! WHY A SCRIPT COMPONENT AND NOT A BAKED PTC COLOUR CURVE. The Rainbow family (ARGH_Rainbow_Trail)
//! bakes its rainbow across *particle lifetime* - that works because every particle is young once,
//! ages, and dies, so the lifetime axis IS the colour cycle. A LightEntity is a single persistent
//! object with no lifetime axis to bake a curve onto, so its colour has to be driven every frame
//! instead. Sync/desync across many fixtures placed in one room is what m_fPhaseOffsetDeg and the
//! optional NARC_ClubLightShowDirector group are for.
class NARC_ClubLightColorCycleComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Colour behaviour.", enums: ParamEnumArray.FromEnum(ENARC_ClubLightMode), category: "Colour")]
	protected ENARC_ClubLightMode m_eMode;

	[Attribute("40", desc: "Rainbow mode: hue rotation speed in degrees per second. 360 = one full cycle per 9 seconds at this default.", category: "Rainbow", params: "1 720 1")]
	protected float m_fCycleSpeedDegPerSec;

	[Attribute("1", desc: "Rainbow mode: saturation of the cycling hue (1 = fully saturated neon, lower = pastel).", category: "Rainbow", params: "0 1 0.05")]
	protected float m_fSaturation;

	[Attribute("0", desc: "Degrees added to the rainbow hue and to the palette phase before evaluating. Set a different value per fixture (or randomize) so a bank of lights does not pulse in lockstep.", category: "Sync", params: "0 360 1")]
	protected float m_fPhaseOffsetDeg;

	[Attribute("", desc: "Optional NARC_ClubLightShowDirector group name. Fixtures sharing a group name share one clock, so Palette/Strobe changes stay in step across the room. Leave blank to run on this fixture's own local clock.", category: "Sync")]
	protected string m_sSyncGroup;

	[Attribute("1", desc: "Give this fixture a random colour phase at spawn so a rack of identical fixtures does not pulse in unison. IGNORED when a Sync Group is set (the group owns the clock) or when Phase Offset is non-zero (an explicit offset always wins). Turn off only when you want every instance of this prefab to flash as one.", category: "Sync")]
	protected bool m_bAutoDesync;

	[Attribute("1 0.1 0.85", desc: "Palette/Static/Strobe colour A (RGB, 0-1).", category: "Palette")]
	protected vector m_vColorA;

	[Attribute("0.1 0.6 1", desc: "Palette/Strobe colour B (RGB, 0-1).", category: "Palette")]
	protected vector m_vColorB;

	[Attribute("1 0.85 0.1", desc: "Palette/Strobe colour C (RGB, 0-1). Ignored unless Use Colour C is on.", category: "Palette")]
	protected vector m_vColorC;

	[Attribute("true", desc: "Include colour C in the Palette/Strobe cycle. Turn off for a clean two-colour alternation (e.g. a police red/blue strobe).", category: "Palette")]
	protected bool m_bUseColorC;

	[Attribute("4", desc: "Palette mode: seconds to hold + crossfade through all active colours once.", category: "Palette", params: "0.5 30 0.1")]
	protected float m_fPaletteCycleSeconds;

	[Attribute("8", desc: "Strobe mode: flashes per second.", category: "Strobe", params: "0.5 20 0.1")]
	protected float m_fStrobeHz;

	[Attribute("0.35", desc: "Strobe mode: fraction of each flash period the light is ON (duty cycle). Lower = sharper, more clinical strobe.", category: "Strobe", params: "0.05 0.95 0.01")]
	protected float m_fStrobeDutyCycle;

	[Attribute("true", desc: "Strobe mode: step to the next palette colour on every flash instead of holding one strobe colour.", category: "Strobe")]
	protected bool m_bStrobeStepsPalette;

	[Attribute("6", desc: "Base light intensity (LV) at full brightness.", category: "Brightness", params: "0 30 0.1")]
	protected float m_fBrightnessLV;

	[Attribute("0", desc: "LV while a strobe flash is OFF, or the floor between palette crossfades. 0 = fully dark between beats.", category: "Brightness", params: "0 20 0.1")]
	protected float m_fMinLV;

	[Attribute("0", desc: "How much the visible volumetric shaft swells and thins over the colour cycle, 0-1. LEAVE AT 0 unless you want the pulse: at 0 this component never touches the light's volumetric settings and the VolLightIntensity/Scale/Offset authored in the .et stand exactly as placed. Above 0 this component takes ownership of all three and drives them from the Volumetrics values below.", category: "Volumetrics", params: "0 1 0.01")]
	protected float m_fVolPulseAmount;

	[Attribute("0.45", desc: "Volumetric shaft intensity at full swell. Only used when Vol Pulse Amount is above 0. Roughly matches the VolLightIntensity you would author in the .et; stock interior lamps sit at 0.01-0.2, club beams want more.", category: "Volumetrics", params: "0 3 0.01")]
	protected float m_fVolIntensity;

	[Attribute("1", desc: "Volumetric shaft scale. Only used when Vol Pulse Amount is above 0.", category: "Volumetrics", params: "0.1 4 0.05")]
	protected float m_fVolScale;

	[Attribute("0.15", desc: "Volumetric shaft offset along the beam. Only used when Vol Pulse Amount is above 0.", category: "Volumetrics", params: "-2 2 0.01")]
	protected float m_fVolOffset;

	protected LightEntity m_Light;
	protected float m_fLocalElapsed;
	protected bool m_bShowEnabled = true;
	protected bool m_bShowControlled;

	void ApplyShowState(bool enabled, float elapsed, float phase)
	{
		m_bShowControlled = true;
		m_bShowEnabled = enabled;
		m_fLocalElapsed = elapsed;
		m_fPhaseOffsetDeg = phase;
		m_sSyncGroup = string.Empty;
		if (m_Light)
			m_Light.SetEnabled(enabled);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// Visual only - a dedicated server has nothing to draw and should not burn a frame event.
		if (System.IsConsoleApp())
			return;

		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		m_Light = LightEntity.Cast(owner);
		if (!m_Light)
		{
			Print("[NARC_ClubLightColorCycle] Component owner must be a LightEntity - attach it on the fixture's light node, not the housing entity.", LogLevel.WARNING);
			return;
		}

		// Same reasoning as the sweep component: every variant shipped with Phase Offset 0, so a
		// bank of strobe pods fired as one. Explicit offset or sync group still wins.
		if (!m_bShowControlled && m_bAutoDesync && m_fPhaseOffsetDeg == 0 && m_sSyncGroup == string.Empty)
			m_fPhaseOffsetDeg = Math.RandomFloat(0, 360);

		m_fLocalElapsed = 0;

		if (m_eMode == ENARC_ClubLightMode.STATIC)
			ApplyLight(VectorToColor(m_vColorA), m_fBrightnessLV);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_bShowEnabled || !m_Light || m_eMode == ENARC_ClubLightMode.STATIC)
			return;

		float groupTime;
		if (m_sSyncGroup != string.Empty)
			groupTime = NARC_ClubLightShowDirector.TickGroup(m_sSyncGroup, timeSlice);
		else
			groupTime = m_fLocalElapsed;

		m_fLocalElapsed += timeSlice;

		switch (m_eMode)
		{
			case ENARC_ClubLightMode.RAINBOW:
				UpdateRainbow(groupTime);
				break;
			case ENARC_ClubLightMode.PALETTE:
				UpdatePalette(groupTime);
				break;
			case ENARC_ClubLightMode.STROBE:
				UpdateStrobe(groupTime);
				break;
			// STATIC already set its colour once in EOnInit and unregistered from FRAME.
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateRainbow(float t)
	{
		float hue = Wrap360(t * m_fCycleSpeedDegPerSec + m_fPhaseOffsetDeg);
		ApplyLight(HsvToColor(hue, Math.Clamp(m_fSaturation, 0, 1), 1.0), m_fBrightnessLV);
	}

	//------------------------------------------------------------------------------------------------
	//! Crossfades A -> B -> C -> A (or A -> B -> A if C's alpha is 0) so the fixture reads as a slow
	//! colour-changing wash rather than a hard cut. Mirrors the smooth-lerp pattern already used by
	//! ARGH_HDRController / ARGH_CloudController for palette blending.
	protected void UpdatePalette(float t)
	{
		ref array<vector> stops = new array<vector>();
		stops.Insert(m_vColorA);
		stops.Insert(m_vColorB);
		if (m_bUseColorC)
			stops.Insert(m_vColorC);

		int count = stops.Count();
		if (count == 0)
			return;

		float period = Math.Max(0.1, m_fPaletteCycleSeconds);
		float loopPhase = Wrap01((t + m_fPhaseOffsetDeg / 360.0 * period) / period);
		float scaled = loopPhase * count;
		int indexA = ((int)Math.Floor(scaled)) % count;
		int indexB = (indexA + 1) % count;
		float blend = SmoothStep(scaled - Math.Floor(scaled));

		vector colorA = stops[indexA];
		vector colorB = stops[indexB];
		vector blended = Vector(
			Math.Lerp(colorA[0], colorB[0], blend),
			Math.Lerp(colorA[1], colorB[1], blend),
			Math.Lerp(colorA[2], colorB[2], blend));

		ApplyLight(VectorToColor(blended), m_fBrightnessLV);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateStrobe(float t)
	{
		float period = 1.0 / Math.Max(0.1, m_fStrobeHz);
		float phase = Wrap01((t + m_fPhaseOffsetDeg / 360.0 * period) / period);
		bool on = phase < Math.Clamp(m_fStrobeDutyCycle, 0.01, 0.99);

		vector color = m_vColorA;
		if (m_bStrobeStepsPalette)
		{
			ref array<vector> stops = new array<vector>();
			stops.Insert(m_vColorA);
			stops.Insert(m_vColorB);
			if (m_bUseColorC)
				stops.Insert(m_vColorC);

			int flashIndex = (int)Math.Floor((t + m_fPhaseOffsetDeg / 360.0 * period) / period);
			color = stops[flashIndex % stops.Count()];
		}

		if (on)
			ApplyLight(VectorToColor(color), m_fBrightnessLV);
		else
			ApplyLight(VectorToColor(color), m_fMinLV);
	}

	//------------------------------------------------------------------------------------------------
	//! Single write point for the light, so the volumetric shaft can never drift out of step with
	//! the colour and brightness that produced it.
	//!
	//! WHY THE SHAFT NEEDS DRIVING AT ALL. VolLightIntensity in the .et is a static property; the
	//! visible shaft it produces does scale with the light's own LV, so a strobe already flashes.
	//! What it cannot do is change shape - and a shaft that only ever blinks at a fixed thickness
	//! reads as a lamp being switched, not as a beam punching through haze. Pulse Amount above 0
	//! hands this component the volumetric so the shaft thins between beats as well as dimming.
	protected void ApplyLight(Color color, float lv)
	{
		m_Light.SetColor(color, lv);

		if (m_fVolPulseAmount <= 0.001)
			return;

		float lvRatio = 1.0;
		if (m_fBrightnessLV > 0.001)
			lvRatio = Math.Clamp(lv / m_fBrightnessLV, 0, 1);

		// amount 0 -> shaft holds full intensity regardless of LV (engine default behaviour)
		// amount 1 -> shaft collapses to nothing on a dark beat, full swell on a bright one
		float swell = Math.Lerp(1.0, lvRatio, Math.Clamp(m_fVolPulseAmount, 0, 1));
		m_Light.SetVolumeEffect(m_fVolIntensity * swell, m_fVolOffset, m_fVolScale);
	}

	//------------------------------------------------------------------------------------------------
	protected Color HsvToColor(float hueDeg, float saturation, float value)
	{
		float c = value * saturation;
		float hPrime = hueDeg / 60.0;
		float x = c * (1.0 - Math.AbsFloat(Math.Mod(hPrime, 2.0) - 1.0));
		float r, g, b;

		if (hPrime < 1)
		{
			r = c; g = x; b = 0;
		}
		else if (hPrime < 2)
		{
			r = x; g = c; b = 0;
		}
		else if (hPrime < 3)
		{
			r = 0; g = c; b = x;
		}
		else if (hPrime < 4)
		{
			r = 0; g = x; b = c;
		}
		else if (hPrime < 5)
		{
			r = x; g = 0; b = c;
		}
		else
		{
			r = c; g = 0; b = x;
		}

		float m = value - c;
		return new Color(r + m, g + m, b + m, 1.0);
	}

	//------------------------------------------------------------------------------------------------
	protected Color VectorToColor(vector rgb)
	{
		return new Color(rgb[0], rgb[1], rgb[2], 1.0);
	}

	//------------------------------------------------------------------------------------------------
	protected float Wrap360(float deg)
	{
		float wrapped = Math.Mod(deg, 360.0);
		if (wrapped < 0)
			wrapped += 360.0;
		return wrapped;
	}

	//------------------------------------------------------------------------------------------------
	protected float Wrap01(float value)
	{
		float wrapped = Math.Mod(value, 1.0);
		if (wrapped < 0)
			wrapped += 1.0;
		return wrapped;
	}

	//------------------------------------------------------------------------------------------------
	protected float SmoothStep(float value)
	{
		value = Math.Clamp(value, 0, 1);
		return value * value * (3.0 - 2.0 * value);
	}
}
