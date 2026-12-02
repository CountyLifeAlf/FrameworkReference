[ComponentEditorProps(category: "GameScripted/NARC_CLUBFX", description: "Offsets a looping particle effect by a random local start delay so nearby placed instances do not pulse in lockstep.")]
class NARC_RandomParticlePhaseComponentClass : ScriptComponentClass
{
}

class NARC_RandomParticlePhaseComponent : ScriptComponent
{
	[Attribute("0.05", desc: "Shortest randomized start delay in seconds.", category: "Phase", params: "0 30 0.05")]
	protected float m_fMinDelay;

	[Attribute("3.95", desc: "Longest randomized start delay in seconds. Match this approximately to the PTC master cycle.", category: "Phase", params: "0 30 0.05")]
	protected float m_fMaxDelay;

	[Attribute("0", desc: "Print the selected phase delay.", category: "Debug")]
	protected bool m_bDebug;

	protected bool m_bStarted;
	protected bool m_bShowControlled;
	protected bool m_bShowEnabled;
	protected float m_fShowBeamLength;

	// Particle emitters default to local +Y, while the fixture aims along +Z.
	// Applied once at spawn. Keep the child's mounting position and existing scale.
	static void BuildShowTilt(float degrees, out vector tilt[4])
	{
		float angle = Math.Clamp(degrees, 0, 45) * Math.DEG2RAD;
		Math3D.MatrixIdentity4(tilt);
		tilt[1] = Vector(0, Math.Cos(angle), Math.Sin(angle));
		tilt[2] = Vector(0, -Math.Sin(angle), Math.Cos(angle));
	}

	void ConfigureShowDownTilt(float degrees)
	{
		if (degrees <= 0)
			return;
		vector local[4], tilt[4], result[4];
		GetOwner().GetLocalTransform(local);
		BuildShowTilt(degrees, tilt);
		Math3D.MatrixMultiply4(local, tilt, result);
		GetOwner().SetLocalTransform(result);
		GetOwner().Update();
	}

	void ConfigureShowBeam(float maxLength)
	{
		m_fShowBeamLength = Math.Max(0.05, maxLength);
		ApplyBeamLimits();
	}

	// Scale the actual emitters, not only LightEntity.Radius. Local-transform laser particles
	// do not stop at building surfaces. Bound travel, emitter volume and stretched card size.
	protected void ApplyBeamLimits()
	{
		if (m_fShowBeamLength <= 0)
			return;
		Particles particles = GetOwner().GetParticles();
		if (!particles)
			return;
		for (int i = 0; i < particles.GetNumEmitters(); i++)
		{
			float speed, speedRandom, lifetime, lifetimeRandom, size, sizeRandom, stretch;
			vector shape, offset;
			particles.GetParamOrig(i, EmitterParam.VELOCITY, speed);
			particles.GetParamOrig(i, EmitterParam.VELOCITY_RND, speedRandom);
			particles.GetParamOrig(i, EmitterParam.LIFETIME, lifetime);
			particles.GetParamOrig(i, EmitterParam.LIFETIME_RND, lifetimeRandom);
			particles.GetParamOrig(i, EmitterParam.SIZE, size);
			particles.GetParamOrig(i, EmitterParam.SIZE_RND, sizeRandom);
			particles.GetParamOrig(i, EmitterParam.STRETCH, stretch);
			particles.GetParamOrig(i, EmitterParam.SHAPE_SIZE, shape);
			particles.GetParamOrig(i, EmitterParam.EMITOFFSET, offset);
			float extent = (Math.AbsFloat(speed) + Math.AbsFloat(speedRandom)) * (lifetime + lifetimeRandom);
			extent += shape.Length() + offset.Length() + 2 * (Math.AbsFloat(size) + Math.AbsFloat(sizeRandom)) * (1 + Math.AbsFloat(stretch));
			float scale = Math.Clamp(m_fShowBeamLength / Math.Max(0.01, extent), 0.001, 1);
			particles.MultParam(i, EmitterParam.VELOCITY, scale);
			particles.MultParam(i, EmitterParam.VELOCITY_RND, scale);
			particles.MultParam(i, EmitterParam.SIZE, scale);
			particles.MultParam(i, EmitterParam.SIZE_RND, scale);
			particles.SetParam(i, EmitterParam.SHAPE_SIZE, shape * scale);
			particles.SetParam(i, EmitterParam.EMITOFFSET, offset * scale);
			particles.SetParam(i, EmitterParam.GRAVITY_SCALE, 0.0);
			particles.SetParam(i, EmitterParam.GRAVITY_SCALE_RND, 0.0);
			particles.SetParam(i, EmitterParam.WIND, false);
		}
	}

	void ApplyShowState(bool enabled, bool allowFade)
	{
		GetGame().GetCallqueue().Remove(StartDelayed);
		bool changed = !m_bShowControlled || enabled != m_bShowEnabled;
		m_bShowControlled = true;
		m_bShowEnabled = enabled;
		if (!changed)
			return;
		GetGame().GetCallqueue().Remove(PlayShowDelayed);
		ParticleEffectEntity effect = ParticleEffectEntity.Cast(GetOwner());
		if (!effect)
			return;
		if (enabled)
		{
			// Start a new emission cycle, including BRateMast, rather than resuming an old pulse.
			effect.Stop();
			// Continuous effects (fog, smoke, fire) keep their randomized start so identical
			// bursts placed together do not fire in lockstep.
			if (allowFade)
			{
				GetGame().GetCallqueue().CallLater(PlayShowDelayed, RandomDelayMs(), false);
				return;
			}
			effect.Play();
			ApplyBeamLimits();
		}
		else if (allowFade)
			effect.StopEmission();
		else
			effect.Stop();
	}

	protected void PlayShowDelayed()
	{
		ParticleEffectEntity effect = ParticleEffectEntity.Cast(GetOwner());
		if (!m_bShowEnabled || !effect || effect.IsDeleted())
			return;
		effect.Play();
		ApplyBeamLimits();
	}

	protected int RandomDelayMs()
	{
		float minDelay = Math.Max(0, m_fMinDelay);
		float maxDelay = Math.Max(minDelay, m_fMaxDelay);
		return Math.Max(1, Math.Round(SCR_Math.RandomFloat(minDelay, maxDelay) * 1000.0));
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(StartDelayed);
		GetGame().GetCallqueue().Remove(PlayShowDelayed);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (System.IsConsoleApp())
			return;

		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (m_bShowControlled)
			return;
		ParticleEffectEntity effect = ParticleEffectEntity.Cast(owner);
		if (!effect)
		{
			Print("[NARC_RandomParticlePhase] Owner is not a ParticleEffectEntity", LogLevel.WARNING);
			return;
		}

		// The prefab's EffectPath begins playing during entity initialization. Reset it before any
		// visible master pulse escapes, then start at a unique point inside the four-second cycle.
		effect.Stop();
		m_bStarted = false;

		int delayMs = RandomDelayMs();

		if (m_bDebug)
			Print("[NARC_RandomParticlePhase] Starting after " + delayMs + " ms", LogLevel.NORMAL);

		GetGame().GetCallqueue().CallLater(StartDelayed, delayMs, false, owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartDelayed(IEntity owner)
	{
		if (!owner || owner.IsDeleted() || m_bShowControlled || m_bStarted)
			return;

		ParticleEffectEntity effect = ParticleEffectEntity.Cast(owner);
		if (!effect)
			return;

		effect.Play();
		m_bStarted = true;
	}
}
