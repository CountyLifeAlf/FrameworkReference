//------------------------------------------------------------------------------------------------
//! How an NARC_ClubLight fixture's housing moves. The housing carries both the LightEntity and its
//! beam ParticleEffectEntity children, so rotating/translating the housing moves light direction
//! and beam visual together - exactly one transform to move, no separate light/beam sync to
//! maintain. Rotation (this enum) and bob (the Bob category below) are independent and combine
//! freely - a fixture can pan+tilt AND rise and fall at the same time.
//!
//! REQUIREMENT: the children MUST carry a Hierarchy component with AutoTransform 1, or they will
//! not follow the housing at all and the fixture will appear frozen. The children must also be
//! Type Spot, not Type Point - a point light is omnidirectional and rotating it changes nothing
//! on screen.
enum ENARC_ClubLightSweepMode
{
	STATIC,				//!< Fixed aim. Cheapest option (PAR wash, strobe pods).
	PENDULUM,			//!< Pan/tilt oscillates back and forth like a real moving-head fixture.
	CONTINUOUS_SPIN		//!< Yaw spins one direction continuously. Tilt pendulum still applies on top.
}

[ComponentEditorProps(category: "GameScripted/NARC_CLUBFX", description: "Pans/tilts/spins and/or bobs an NARC_ClubLight fixture housing. Attach on the GenericEntity that parents the fixture's LightEntity and beam ParticleEffectEntity children.")]
class NARC_ClubLightSweepComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Client-local housing rotator/mover for nightclub light fixtures. Visual only - skipped on
//! dedicated servers.
//!
//! WHY SetYawPitchRoll AND NOT SetAngles. The engine ships both, and they do NOT use the same
//! component order. From IEntity's generated header:
//!   GetYawPitchRoll() -> (Yaw, Pitch, Roll)
//!   GetAngles()       -> "Same as GetYawPitchRoll(), but ... around X, Y and Z axis" = (Pitch, Yaw, Roll)
//! An earlier revision of this component used Get/SetAngles while indexing [0] as yaw and [1] as
//! tilt, which silently swapped pan and tilt on every fixture - a moving head asked to pan 50
//! degrees across the room instead nodded 50 degrees up and down. Yaw/pitch/roll is the ordering
//! the attribute names below describe, so read and write it explicitly and the ambiguity is gone.
class NARC_ClubLightSweepComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.ComboBox, "How the housing rotates. Independent of the Bob settings below - Static rotation with Bob enabled is a fixture that only rises/falls or sways, never turns.", enums: ParamEnumArray.FromEnum(ENARC_ClubLightSweepMode), category: "Sweep")]
	protected ENARC_ClubLightSweepMode m_eMode;

	[Attribute("45", desc: "Pendulum mode: yaw swing either side of the placed heading, in degrees.", category: "Pan", params: "0 180 1")]
	protected float m_fPanRangeDeg;

	[Attribute("4", desc: "Pendulum mode: seconds for one full left-right-left pan cycle.", category: "Pan", params: "0.2 30 0.1")]
	protected float m_fPanPeriodSeconds;

	[Attribute("30", desc: "Continuous Spin mode: yaw speed in degrees per second. Positive = clockwise looking down. Crank this up for a faster-spinning variant (e.g. 70-90) instead of the default slow sweep.", category: "Pan", params: "-720 720 1")]
	protected float m_fSpinDegPerSec;

	[Attribute("0", desc: "Where the fixture aims, in DEGREES BELOW HORIZONTAL. 0 = level, 40 = angled down at the floor, 88 = almost straight down. This is the aim; the placed heading in the world only supplies which way it faces (yaw). Authored here rather than as a placement pitch because a layer's angle component order is easy to get backwards and a fixture aiming at the ceiling is the result.", category: "Aim", params: "0 89 1")]
	protected float m_fAimBelowHorizonDeg;

	[Attribute("15", desc: "Pitch swing either side of the aim, in degrees. 0 disables tilt movement. Applies in BOTH Pendulum and Continuous Spin - a spinning head with tilt sweeps a cone across the room instead of tracing a flat horizontal circle.", category: "Tilt", params: "0 90 1")]
	protected float m_fTiltRangeDeg;

	[Attribute("2.6", desc: "Seconds for one full tilt up-down-up cycle. Deliberately different from the pan period by default so the two axes do not fall back into lockstep.", category: "Tilt", params: "0.2 30 0.1")]
	protected float m_fTiltPeriodSeconds;

	[Attribute("0", desc: "Vertical bob: metres the housing rises above / sinks below its placed height. 0 disables vertical bob. Works in any rotation Mode, including Static.", category: "Bob", params: "0 10 0.05")]
	protected float m_fBobVerticalRangeM;

	[Attribute("3", desc: "Vertical bob: seconds for one full up-down-up cycle.", category: "Bob", params: "0.2 30 0.1")]
	protected float m_fBobVerticalPeriodSeconds;

	[Attribute("0", desc: "Horizontal bob: metres the housing sways either side of its placed position, along the fixture's own right axis (so a fixture aimed down the room sways across the room, not along its own beam). 0 disables horizontal bob. Combine with vertical bob for a lazy figure-eight drift.", category: "Bob", params: "0 10 0.05")]
	protected float m_fBobHorizontalRangeM;

	[Attribute("4", desc: "Horizontal bob: seconds for one full side-to-side-side cycle.", category: "Bob", params: "0.2 30 0.1")]
	protected float m_fBobHorizontalPeriodSeconds;

	[Attribute("0", desc: "Degrees of phase added before evaluating pan/tilt/bob. Vary per fixture (or randomize) so a bank of moving heads does not swing/bob in unison.", category: "Sync", params: "0 360 1")]
	protected float m_fPhaseOffsetDeg;

	[Attribute("", desc: "Optional NARC_ClubLightShowDirector group name shared with this fixture's colour component, so pan/tilt/bob and colour changes stay choreographed together. Leave blank to run on this fixture's own local clock.", category: "Sync")]
	protected string m_sSyncGroup;

	[Attribute("1", desc: "Give this fixture a random phase at spawn so a rack of identical fixtures does not sweep in unison. IGNORED when a Sync Group is set (the group owns the clock) or when Phase Offset is non-zero (an explicit offset always wins). Turn off only when you want every instance of this prefab to move as one.", category: "Sync")]
	protected bool m_bAutoDesync;

	[Attribute("1", desc: "Randomly reverse this fixture's direction at spawn, so a rack of them is a mix of clockwise and counter-clockwise instead of every head turning the same way. Applies to Continuous Spin (flips the spin) and to Pendulum (starts the swing on the opposite side). IGNORED when a Sync Group is set, so a choreographed group stays choreographed.", category: "Sync")]
	protected bool m_bRandomizeDirection;

	protected vector m_vBaseYawPitchRoll;
	protected vector m_vBasePos;
	protected vector m_vBaseRight;
	protected float m_fLocalElapsed;
	protected float m_fDirection;
	protected LightEntity m_Light;
	protected bool m_bShowEnabled = true;
	protected bool m_bShowControlled;

	// Only controller-spawned fixtures opt in. Placed standalone fixtures keep their authored sweep.
	void ConfigureCeilingShow(bool aimDown = true, vector placedAngles = "0 0 0")
	{
		m_fAimBelowHorizonDeg = 90;
		if (!aimDown)
		{
			m_fAimBelowHorizonDeg = 0;
			m_eMode = ENARC_ClubLightSweepMode.STATIC;
		}
		m_fTiltRangeDeg = 0;
		m_fBobVerticalRangeM = 0;
		m_fBobHorizontalRangeM = 0;
		m_bAutoDesync = false;
		IEntity owner = GetOwner();
		// Prefab initialization may already have applied its authored aim.
		if (!aimDown)
			owner.SetYawPitchRoll(placedAngles);
		m_Light = FindLightChild(owner);
		ApplyAim(owner);
		m_vBaseYawPitchRoll = owner.GetYawPitchRoll();
		m_vBasePos = owner.GetOrigin();
	}

	void ApplyShowState(bool enabled, float elapsed, float phase)
	{
		m_bShowControlled = true;
		m_bShowEnabled = enabled;
		m_fLocalElapsed = elapsed;
		m_fPhaseOffsetDeg = phase;
		m_sSyncGroup = string.Empty;
		m_fDirection = 1;
		// Ceiling-mounted automatic fixtures must not bob through the mounting surface.
		m_fBobVerticalRangeM = 0;
		m_fBobHorizontalRangeM = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (System.IsConsoleApp())
			return;

		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Every fixture shipped with Phase Offset 0, so a rack of eight identical moving heads swung
		// as one solid block - the single most un-clublike thing a light rig can do. An explicit
		// offset or a sync group still wins; this only fills in the "designer left it alone" case.
		if (!m_bShowControlled && m_bAutoDesync && m_fPhaseOffsetDeg == 0 && m_sSyncGroup == string.Empty)
			m_fPhaseOffsetDeg = Math.RandomFloat(0, 360);

		// Half the rack turns the other way. A bank of heads all sweeping clockwise reads as one
		// machine; mixed directions read as a light show. Sync groups opt out - if a designer went
		// to the trouble of choreographing a group, do not scramble half of it.
		m_fDirection = 1;
		if (!m_bShowControlled && m_bRandomizeDirection && m_sSyncGroup == string.Empty && Math.RandomFloat(0, 1) < 0.5)
			m_fDirection = -1;

		m_Light = FindLightChild(owner);

		ApplyAim(owner);

		m_vBaseYawPitchRoll = owner.GetYawPitchRoll();
		m_vBasePos = owner.GetOrigin();

		// Axis 0 is the entity's local right. Cached at init from the placed heading so horizontal
		// bob keeps swaying across the fixture's aim even while pan is rotating the entity.
		m_vBaseRight = owner.GetTransformAxis(0);
		m_vBaseRight[1] = 0;
		if (m_vBaseRight.LengthSq() < 0.0001)
			m_vBaseRight = "1 0 0";
		else
			m_vBaseRight.Normalize();

		m_fLocalElapsed = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_bShowEnabled)
			return;
		bool bobbing = m_fBobVerticalRangeM > 0.001 || m_fBobHorizontalRangeM > 0.001;
		bool tilting = m_fTiltRangeDeg > 0.001;
		bool rotating = m_eMode != ENARC_ClubLightSweepMode.STATIC;

		if (!rotating && !bobbing)
			return;

		float t;
		if (m_sSyncGroup != string.Empty)
			t = NARC_ClubLightShowDirector.TickGroup(m_sSyncGroup, timeSlice);
		else
			t = m_fLocalElapsed;

		m_fLocalElapsed += timeSlice;

		if (rotating)
		{
			vector ypr = m_vBaseYawPitchRoll;

			if (m_eMode == ENARC_ClubLightSweepMode.PENDULUM)
			{
				float panPeriod = Math.Max(0.2, m_fPanPeriodSeconds);
				ypr[0] = m_vBaseYawPitchRoll[0] + m_fDirection * m_fPanRangeDeg * Math.Sin(PhaseFor(t, panPeriod));
			}
			else if (m_eMode == ENARC_ClubLightSweepMode.CONTINUOUS_SPIN)
			{
				ypr[0] = Wrap360(m_vBaseYawPitchRoll[0] + m_fPhaseOffsetDeg + m_fDirection * m_fSpinDegPerSec * t);
			}

			// Tilt is deliberately applied in BOTH rotation modes. A continuously spinning head with
			// no tilt traces a flat horizontal circle and reads as a broken turntable; with tilt it
			// sweeps a cone across floor, crowd and far wall, which is the actual moving-head look.
			if (tilting)
			{
				float tiltPeriod = Math.Max(0.2, m_fTiltPeriodSeconds);
				ypr[1] = m_vBaseYawPitchRoll[1] + m_fTiltRangeDeg * Math.Sin(PhaseFor(t, tiltPeriod));
			}

			owner.SetYawPitchRoll(ypr);
			AimLightAlongHousing(owner);
		}

		if (bobbing)
		{
			vector pos = m_vBasePos;

			if (m_fBobVerticalRangeM > 0.001)
			{
				float vPeriod = Math.Max(0.2, m_fBobVerticalPeriodSeconds);
				pos[1] = pos[1] + m_fBobVerticalRangeM * Math.Sin(PhaseFor(t, vPeriod));
			}

			if (m_fBobHorizontalRangeM > 0.001)
			{
				float hPeriod = Math.Max(0.2, m_fBobHorizontalPeriodSeconds);
				// Cos against the vertical Sin puts the two bobs a quarter-cycle apart, so combining
				// both traces a lazy loop instead of a straight diagonal line.
				float sway = m_fBobHorizontalRangeM * Math.Cos(PhaseFor(t, hPeriod));
				pos = pos + m_vBaseRight * sway;
			}

			owner.SetOrigin(pos);
		}

		owner.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Points the fixture the authored number of degrees below horizontal, keeping the placed yaw.
	//!
	//! WHY THIS RESOLVES THE SIGN AT RUNTIME INSTEAD OF ASSERTING ONE. Which sign of pitch tips a
	//! fixture downward depends on the engine's handedness, and the serialized `angles` order in
	//! .et/.layer is easy to read backwards - stock data can be argued either way, and the cost of
	//! getting it wrong is a whole rig firing at the ceiling. So: apply the pitch, read the forward
	//! axis back, and if it came out pointing up, negate and reapply. One extra transform write,
	//! once, at init - after which the aim is correct by construction rather than by convention.
	protected void ApplyAim(IEntity owner)
	{
		if (m_fAimBelowHorizonDeg > 0.001)
		{
			vector ypr = owner.GetYawPitchRoll();

			ypr[1] = m_fAimBelowHorizonDeg;
			owner.SetYawPitchRoll(ypr);
			owner.Update();

			vector forward = owner.GetTransformAxis(2);
			if (forward[1] > 0)
			{
				ypr[1] = -m_fAimBelowHorizonDeg;
				owner.SetYawPitchRoll(ypr);
				owner.Update();
			}
		}

		// STATIC fixtures never reach EOnFrame, so this is their only chance to aim the light.
		AimLightAlongHousing(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Forces the spot to shine along the housing's forward axis.
	//!
	//! WHY THIS IS NOT LEFT TO THE ENGINE. A LightEntity parented under a housing inherits the
	//! housing's transform, but which local axis its cone actually emits along is not something the
	//! stock data settles: VehicleLight_Head_Base.et carries `angles 0 180 0`, i.e. a headlight
	//! yawed a half-turn away from its own vehicle's forward, which is what you would author if the
	//! beam ran along local -Z rather than +Z. Guess wrong and every fixture aims exactly backwards
	//! - the failure that had fixtures pointing at the ceiling and needed hand-flipping in the
	//! editor. SetLightDirection takes a world-space vector, which has no axis convention to get
	//! wrong, so we hand it the housing forward we just computed and the two agree by construction.
	protected void AimLightAlongHousing(IEntity owner)
	{
		if (m_Light)
			m_Light.SetLightDirection(owner.GetTransformAxis(2));
	}

	//------------------------------------------------------------------------------------------------
	//! Resolves the fixture's LightEntity child by TYPE, never by authored name - a prefab child's
	//! GetName() is not reliable at runtime (see arma-enfusion-csharp SKILL.md).
	protected LightEntity FindLightChild(IEntity owner)
	{
		IEntity child = owner.GetChildren();
		while (child)
		{
			LightEntity light = LightEntity.Cast(child);
			if (light)
				return light;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Phase offset is expressed in degrees of the fixture's own cycle, so the same setting shifts
	//! pan, tilt and bob by the same visual fraction even though all three run different periods.
	protected float PhaseFor(float t, float period)
	{
		return (t + m_fPhaseOffsetDeg / 360.0 * period) / period * Math.PI2;
	}

	//------------------------------------------------------------------------------------------------
	protected float Wrap360(float deg)
	{
		float wrapped = Math.Mod(deg, 360.0);
		if (wrapped < 0)
			wrapped += 360.0;
		return wrapped;
	}
}
