// One entry is one independently positioned effect. PointInfo supports model memory
// points and editor offsets; no automatic floor/ceiling placement changes the position.
[BaseContainerProps()]
class RL_ClubFXFixture
{
	[Attribute("Fixture", desc: "Editor label for this fixture")]
	string m_sLabel;
	[Attribute("1", desc: "Include this fixture in the show")]
	bool m_bEnabled;
	[Attribute("", UIWidgets.ResourceNamePicker, "Local NARC light or fog prefab; no replicated gameplay entities", "et")]
	ResourceName m_Prefab;
	[Attribute("", desc: "Independent memory point / offset and rotation relative to the controller")]
	ref PointInfo m_Point;
	[Attribute("0", desc: "Fog/smoke: stay on continuously instead of following the light sequence")]
	bool m_bFog;
	[Attribute("0", desc: "Keep this light on for the whole powered show, for example the DJ booth")]
	bool m_bContinuous;
	[Attribute("0", desc: "Lights with the same number switch together; groups run in numeric order", params: "0 31 1")]
	int m_iSequenceGroup;
	[Attribute("1", desc: "Manual effect scale; fog is not automatically shrunk to the room", params: "0.05 2 0.05")]
	float m_fScale;
	[Attribute("1", desc: "Aim lights straight down. Disable to use the point rotation with a fixed aim. Ignored for fog.")]
	bool m_bAimDown;
	[Attribute("0", desc: "Keep the light prefab's authored rotating sweep/aim instead of forcing a fixed ceiling aim; use for Master Lights")]
	bool m_bUsePrefabMotion;
	[Attribute("0", desc: "Extra local tilt of the visible fan particles toward the fixture forward axis; ceiling fans use this to dip toward the floor", params: "0 45 1")]
	float m_fParticleDownTiltDegrees;
	[Attribute("4", desc: "Maximum visible beam length in metres; capped further by floor collision for downward lights", params: "0.1 30 0.1")]
	float m_fBeamLength;
	[Attribute("6", desc: "Projected light radius in metres", params: "0.1 30 0.1")]
	float m_fLightRadius;
}

// One music speaker. All speakers play the club station in sync.
[BaseContainerProps()]
class RL_ClubSpeaker
{
	[Attribute("Speaker", desc: "Editor label for this speaker")]
	string m_sLabel;
	[Attribute("", desc: "Speaker position relative to the controller")]
	ref PointInfo m_Point;
}

// A complete cycle starts with all lights, then chases every configured group.
class RL_ClubShowSequence
{
	static bool IsEnabled(bool fog, int groupIndex, int groupCount, int cue)
	{
		if (fog)
			return true;
		if (groupIndex < 0 || groupCount < 1)
			return false;
		int step = Math.Max(0, cue);
		// A single remaining group must still switch off between cues.
		if (groupCount == 1)
			return step % 2 == 0;
		int cycle = groupCount + 1;
		step = step % cycle;
		return step == 0 || step == groupIndex + 1;
	}
}

// Inputs are resolved from the live actor by the controller, never supplied by an RPC.
class RL_ClubShowAccessPolicy
{
	static bool Allows(bool restricted, bool allowAdmins, string requiredFaction, bool isAdmin, string currentFaction)
	{
		if (!restricted)
			return true;
		if (allowAdmins && isAdmin)
			return true;
		return !requiredFaction.IsEmpty() && currentFaction == requiredFaction;
	}
}

class RL_ClubFXInstance
{
	IEntity m_Entity;
	ref array<LightEntity> m_Lights = {};
	ref array<NARC_ClubLightSweepComponent> m_Sweeps = {};
	ref array<NARC_ClubLightColorCycleComponent> m_Colors = {};
	ref array<NARC_RandomParticlePhaseComponent> m_Particles = {};
	bool m_bFog;
	bool m_bContinuous;
	bool m_bAimDown;
	int m_iGroup;
	int m_iKey;
}

[ComponentEditorProps(category: "GameScripted/Narcos/Nightclub", description: "Manually placed lights and continuous fog with one synchronized show sequence")]
class RL_ClubShowControllerComponentClass : ScriptComponentClass {}

class RL_ClubShowControllerComponent : ScriptComponent
{
	[Attribute("", desc: "Add, remove or duplicate individual lights/fog; expand each entry's Point to position it", category: "Fixtures")]
	protected ref array<ref RL_ClubFXFixture> m_aFixtures;
	[Attribute("2", desc: "Seconds for each all-on or group cue", params: "0.5 20 0.5", category: "Show")]
	protected float m_fCueSeconds;
	[Attribute("1800", desc: "Maximum playtime in seconds before automatic shutdown; zero allows unlimited operation", params: "0 86400 30", category: "Show timing")]
	protected float m_fMaxRunSeconds;
	[Attribute("300", desc: "Cooldown in seconds after manual or automatic shutdown before anyone can restart; zero disables it", params: "0 86400 30", category: "Show timing")]
	protected float m_fCooldownSeconds;
	[Attribute("1", desc: "Restrict all DJ controls to admins or the required current faction; disable for public access", category: "Access")]
	protected bool m_bRestrictAccess;
	[Attribute("1", desc: "Allow game admins regardless of faction; does not bypass the cooldown", category: "Access")]
	protected bool m_bAllowAdmins;
	[Attribute("Mafia", UIWidgets.EditBox, "Current faction allowed to operate the booth; empty means no faction access", category: "Access")]
	protected string m_sRequiredFaction;
	[Attribute("60", desc: "Local rendering distance from controller", params: "15 150 5", category: "Performance")]
	protected float m_fRenderDistance;
	[Attribute("1", desc: "Enable shadows on projected lights", category: "Performance")]
	protected bool m_bCastShadows;
	[Attribute("3", desc: "Maximum controller interaction distance", params: "1 5 0.5", category: "Control")]
	protected float m_fUseDistance;
	[Attribute("Pop", desc: "Existing car-radio station to select when starting", category: "Music")]
	protected string m_sStationLabel;
	[Attribute("", desc: "Music plays from every speaker in sync; empty plays from the controller only", category: "Music")]
	protected ref array<ref RL_ClubSpeaker> m_aSpeakers;
	[Attribute("0.7", desc: "Volume multiplier for each speaker when speakers are configured", params: "0.05 1 0.05", category: "Music")]
	protected float m_fSpeakerVolume;

	[RplProp(onRplName: "OnShowSnapshot")]
	protected bool m_bRunning;
	[RplProp(onRplName: "OnShowSnapshot")]
	protected int m_iSeed;
	[RplProp(onRplName: "OnShowSnapshot")]
	protected float m_fShowSeconds;
	[RplProp(onRplName: "OnShowSnapshot")]
	protected float m_fCooldownRemaining;
	protected float m_fCooldownEndsAt;
	protected float m_fServerStart;
	protected float m_fSnapshotTime;
	protected float m_fNextUse;
	protected bool m_bInitialized;
	protected bool m_bLayoutAttempted;
	protected ref array<ref RL_ClubFXInstance> m_aInstances = {};
	protected ref array<int> m_aSequenceGroups = {};
	protected RL_CarRadioComponent m_Radio;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (SCR_Global.IsEditMode())
			return;
		m_bInitialized = true;
		m_Radio = RL_CarRadioComponent.Cast(owner.FindComponent(RL_CarRadioComponent));
		m_fSnapshotTime = Now();
		if (Replication.IsServer())
			GetGame().GetCallqueue().CallLater(ServerTick, 1000, true);
		if (!System.IsConsoleApp())
			GetGame().GetCallqueue().CallLater(LocalTick, 250, true);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(ServerTick);
		GetGame().GetCallqueue().Remove(LocalTick);
		DestroyLocalShow();
		// RL_CarRadioComponent owns its audio/queue teardown in its own OnDelete hook.
		super.OnDelete(owner);
	}

	bool IsRunning() { return m_bRunning; }

	int GetSpeakerCount()
	{
		if (!m_aSpeakers)
			return 0;
		return m_aSpeakers.Count();
	}

	float GetSpeakerVolume() { return Math.Clamp(m_fSpeakerVolume, 0.05, 1); }

	bool GetSpeakerPosition(int index, out vector position)
	{
		if (!m_aSpeakers || !m_aSpeakers.IsIndexValid(index))
			return false;
		RL_ClubSpeaker speaker = m_aSpeakers[index];
		if (!speaker || !speaker.m_Point)
			return false;
		vector transform[4];
		speaker.m_Point.Init(GetOwner());
		speaker.m_Point.GetWorldTransform(transform);
		position = transform[3];
		return true;
	}

	float GetCooldownRemaining()
	{
		if (Replication.IsServer())
			return Math.Max(0, m_fCooldownEndsAt - Now());
		return Math.Max(0, m_fCooldownRemaining - Math.Max(0, Now() - m_fSnapshotTime));
	}

	bool HasControlAccess(SCR_ChimeraCharacter actor)
	{
		if (!actor || actor.IsDeleted())
			return false;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players)
			return false;
		int playerId = players.GetPlayerIdFromControlledEntity(actor);
		if (playerId <= 0)
			return false;
		return RL_ClubShowAccessPolicy.Allows(m_bRestrictAccess, m_bAllowAdmins, m_sRequiredFaction, SCR_Global.IsAdmin(playerId), actor.GetCurrentFaction());
	}

	string GetAccessRequirement()
	{
		if (m_bAllowAdmins && !m_sRequiredFaction.IsEmpty())
			return "Requires Admin or " + m_sRequiredFaction;
		if (m_bAllowAdmins)
			return "Requires Admin";
		if (!m_sRequiredFaction.IsEmpty())
			return "Requires " + m_sRequiredFaction;
		return "DJ controls are disabled";
	}

	bool CanUse(SCR_ChimeraCharacter actor)
	{
		if (!actor || actor.IsDeleted() || !GetOwner() || GetOwner().IsDeleted() || !RL_Utils.CanPerformAction(actor))
			return false;
		return HasControlAccess(actor) && vector.Distance(actor.GetOrigin(), GetOwner().GetOrigin()) <= Math.Clamp(m_fUseDistance, 1, 5);
	}

	bool CanRequest(SCR_ChimeraCharacter actor, int command, out string reason)
	{
		reason = "";
		if (command < 0 || command > 1)
			return false;
		if (!HasControlAccess(actor))
		{
			reason = GetAccessRequirement();
			return false;
		}
		if (!CanUse(actor))
		{
			reason = "Move closer and make sure you can interact";
			return false;
		}
		if (command == 1 && !m_bRunning)
		{
			reason = "Start the nightclub first";
			return false;
		}
		float cooldown = GetCooldownRemaining();
		if (command == 0 && !m_bRunning && cooldown > 0)
		{
			reason = "Nightclub cooldown: " + Math.Ceil(cooldown) + " seconds";
			return false;
		}
		return true;
	}

	// Enter only from the owned-character RPC, never from a client-supplied player ID.
	void HandleRequest_S(SCR_ChimeraCharacter actor, int command)
	{
		string reason;
		if (!Replication.IsServer() || !CanRequest(actor, command, reason) || Now() < m_fNextUse)
			return;
		m_fNextUse = Now() + 1;
		if (command == 0)
		{
			if (m_bRunning)
				StopShow_S();
			else
				StartShow_S();
		}
		else if (m_bRunning && command == 1 && m_Radio)
		{
			m_Radio.ClubSkipTrack_S();
		}
	}

	protected void StartShow_S()
	{
		if (!Replication.IsServer() || m_bRunning || GetCooldownRemaining() > 0)
			return;
		if (!HasConfiguredFixture() || !m_Radio || !m_Radio.ClubTuneLabel_S(m_sStationLabel))
		{
			Print("[ClubShow] Cannot start: configure at least one enabled fixture and a valid radio station with track durations.", LogLevel.WARNING);
			return;
		}
		m_iSeed = Math.RandomInt(1, 30000);
		m_fServerStart = Now();
		m_fShowSeconds = 0;
		m_fCooldownRemaining = 0;
		m_fCooldownEndsAt = 0;
		m_fSnapshotTime = Now();
		m_bRunning = true;
		Replication.BumpMe();
	}

	protected void StopShow_S()
	{
		if (!Replication.IsServer() || !m_bRunning)
			return;
		m_bRunning = false;
		m_fCooldownRemaining = Math.Clamp(m_fCooldownSeconds, 0, 86400);
		m_fCooldownEndsAt = Now() + m_fCooldownRemaining;
		m_fSnapshotTime = Now();
		if (m_Radio)
			m_Radio.PowerOff();
		Replication.BumpMe();
	}

	protected void ServerTick()
	{
		if (!Replication.IsServer())
			return;
		if (!m_bRunning)
		{
			if (m_fCooldownRemaining > 0)
			{
				m_fCooldownRemaining = GetCooldownRemaining();
				m_fSnapshotTime = Now();
				Replication.BumpMe();
			}
			return;
		}
		m_fShowSeconds = Math.Max(0, Now() - m_fServerStart);
		m_fSnapshotTime = Now();
		float maxRun = Math.Clamp(m_fMaxRunSeconds, 0, 86400);
		if (maxRun > 0 && m_fShowSeconds >= maxRun)
			StopShow_S();
		else
			Replication.BumpMe();
	}

	protected void OnShowSnapshot()
	{
		m_fSnapshotTime = Now();
	}

	protected float Now()
	{
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	protected bool HasConfiguredFixture()
	{
		if (!m_aFixtures)
			return false;
		foreach (RL_ClubFXFixture fixture : m_aFixtures)
		{
			if (fixture && fixture.m_bEnabled && fixture.m_Point && !fixture.m_Prefab.IsEmpty())
				return true;
		}
		return false;
	}

	protected void LocalTick()
	{
		if (!m_bInitialized)
			return;
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!m_bRunning || !player || vector.Distance(player.GetOrigin(), GetOwner().GetOrigin()) > Math.Clamp(m_fRenderDistance, 15, 150))
		{
			DestroyLocalShow();
			return;
		}
		if (!m_bLayoutAttempted)
			BuildLocalShow();
		float elapsed = m_fShowSeconds + Math.Max(0, Now() - m_fSnapshotTime);
		int cue = Math.Floor(elapsed / Math.Clamp(m_fCueSeconds, 0.5, 20));
		foreach (RL_ClubFXInstance fx : m_aInstances)
		{
			if (!fx.m_Entity || fx.m_Entity.IsDeleted())
				continue;
			bool enabled = RL_ClubShowSequence.IsEnabled(fx.m_bFog || fx.m_bContinuous, m_aSequenceGroups.Find(fx.m_iGroup), m_aSequenceGroups.Count(), cue);
			float phase = Pick(fx.m_iKey + 53, 360);
			foreach (NARC_ClubLightSweepComponent sweep : fx.m_Sweeps)
				sweep.ApplyShowState(enabled, elapsed, phase);
			foreach (NARC_ClubLightColorCycleComponent color : fx.m_Colors)
				color.ApplyShowState(enabled, elapsed, phase);
			foreach (LightEntity light : fx.m_Lights)
			{
				light.SetEnabled(enabled);
				if (fx.m_bAimDown)
					light.SetLightDirection("0 -1 0");
			}
			foreach (NARC_RandomParticlePhaseComponent particles : fx.m_Particles)
				particles.ApplyShowState(enabled, fx.m_bFog);
		}
	}

	// Small deterministic hash: no shared random generator and no integer overflow.
	protected int Pick(int key, int count)
	{
		int value = ((key % 30011) + m_iSeed) % 30011;
		value = (value * 109 + 1021) % 30011;
		value = (value * 109 + 1021) % 30011;
		int divisor = Math.Max(1, count);
		return value % divisor;
	}

	protected float Trace(vector start, vector end)
	{
		TraceParam trace = new TraceParam();
		trace.Start = start;
		trace.End = end;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerPresets.FireView;
		trace.Exclude = GetOwner();
		return GetOwner().GetWorld().TraceMove(trace, null);
	}

	// Collision only shortens downward beams; it never moves or suppresses a fixture.
	protected float BeamClearance(vector position, float maxLength)
	{
		float length = maxLength;
		for (int ray = 0; ray < 9; ray++)
		{
			vector direction = "0 -1 0";
			if (ray > 0)
			{
				float angle = (ray - 1) * Math.PI2 / 8;
				direction = Vector(Math.Sin(angle) * 0.6, -1, Math.Cos(angle) * 0.6);
				direction.Normalize();
			}
			length = Math.Min(length, maxLength * Trace(position, position + direction * maxLength));
		}
		return Math.Max(0.05, length - 0.2);
	}

	protected void BuildLocalShow()
	{
		m_bLayoutAttempted = true;
		if (!m_aFixtures)
			return;
		foreach (int index, RL_ClubFXFixture fixture : m_aFixtures)
		{
			if (!fixture || !fixture.m_bEnabled)
				continue;
			if (!fixture.m_Point || fixture.m_Prefab.IsEmpty())
			{
				Print("[ClubShow] Missing point or prefab: " + fixture.m_sLabel, LogLevel.WARNING);
				continue;
			}
			if (m_aInstances.Count() >= 72)
			{
				Print("[ClubShow] Local fixture limit reached (72).", LogLevel.WARNING);
				break;
			}
			Resource resource = Resource.Load(fixture.m_Prefab);
			if (!resource || !resource.IsValid())
			{
				Print("[ClubShow] Cannot load " + fixture.m_sLabel + ": " + fixture.m_Prefab, LogLevel.WARNING);
				continue;
			}
			EntitySpawnParams spawn = new EntitySpawnParams();
			spawn.TransformMode = ETransformMode.WORLD;
			fixture.m_Point.Init(GetOwner());
			fixture.m_Point.GetWorldTransform(spawn.Transform);
			spawn.Scale = Math.Clamp(fixture.m_fScale, 0.05, 2);
			IEntity entity = GetGame().SpawnEntityPrefab(resource, GetOwner().GetWorld(), spawn);
			if (!entity)
				continue;
			RL_ClubFXInstance fx = new RL_ClubFXInstance();
			fx.m_Entity = entity;
			fx.m_bFog = fixture.m_bFog;
			fx.m_bContinuous = fixture.m_bContinuous;
			fx.m_bAimDown = !fixture.m_bFog && fixture.m_bAimDown && !fixture.m_bUsePrefabMotion;
			fx.m_iGroup = Math.ClampInt(fixture.m_iSequenceGroup, 0, 31);
			fx.m_iKey = index * 71;
			CollectParts(entity, fx);
			if (!fixture.m_bFog)
			{
				if (!fixture.m_bUsePrefabMotion)
				{
					foreach (NARC_ClubLightSweepComponent sweep : fx.m_Sweeps)
						sweep.ConfigureCeilingShow(fixture.m_bAimDown, Math3D.MatrixToAngles(spawn.Transform));
				}
				float length = Math.Clamp(fixture.m_fBeamLength, 0.1, 30);
				if (fx.m_bAimDown)
					length = BeamClearance(spawn.Transform[3], length);
				foreach (NARC_RandomParticlePhaseComponent beam : fx.m_Particles)
				{
					beam.ConfigureShowDownTilt(fixture.m_fParticleDownTiltDegrees);
					beam.ConfigureShowBeam(length / spawn.Scale);
				}
				foreach (LightEntity light : fx.m_Lights)
				{
					light.SetRadius(Math.Clamp(fixture.m_fLightRadius, 0.1, 30));
					light.SetCastShadow(m_bCastShadows);
					if (fx.m_bAimDown)
						light.SetLightDirection("0 -1 0");
					else if (!fixture.m_bUsePrefabMotion)
						light.SetLightDirection(spawn.Transform[2]);
				}
				if (!fx.m_bContinuous && !m_aSequenceGroups.Contains(fx.m_iGroup))
					m_aSequenceGroups.Insert(fx.m_iGroup);
			}
			m_aInstances.Insert(fx);
		}
		m_aSequenceGroups.Sort();
		Print("[ClubShow] Placed " + m_aInstances.Count() + " fixtures at configured points; " + m_aSequenceGroups.Count() + " light groups.");
	}

	protected void CollectParts(IEntity entity, RL_ClubFXInstance fx)
	{
		LightEntity light = LightEntity.Cast(entity);
		if (light)
			fx.m_Lights.Insert(light);
		NARC_ClubLightColorCycleComponent color = NARC_ClubLightColorCycleComponent.Cast(entity.FindComponent(NARC_ClubLightColorCycleComponent));
		if (color)
			fx.m_Colors.Insert(color);
		NARC_ClubLightSweepComponent sweep = NARC_ClubLightSweepComponent.Cast(entity.FindComponent(NARC_ClubLightSweepComponent));
		if (sweep)
			fx.m_Sweeps.Insert(sweep);
		NARC_RandomParticlePhaseComponent particles = NARC_RandomParticlePhaseComponent.Cast(entity.FindComponent(NARC_RandomParticlePhaseComponent));
		if (particles)
			fx.m_Particles.Insert(particles);
		IEntity child = entity.GetChildren();
		while (child)
		{
			CollectParts(child, fx);
			child = child.GetSibling();
		}
	}

	protected void DestroyLocalShow()
	{
		foreach (RL_ClubFXInstance fx : m_aInstances)
		{
			if (fx.m_Entity)
				SCR_EntityHelper.DeleteEntityAndChildren(fx.m_Entity);
		}
		m_aInstances.Clear();
		m_aSequenceGroups.Clear();
		m_bLayoutAttempted = false;
	}
}
