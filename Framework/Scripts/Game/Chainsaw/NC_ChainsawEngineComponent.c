[ComponentEditorProps(category: "Narcos/Chainsaw", description: "Chainsaw engine: server-owned state, client chain/exhaust/sound/animation.")]
class NC_ChainsawEngineComponentClass : ScriptComponentClass {}

class NC_ChainsawEngineComponent : ScriptComponent
{
	static const int REQUEST_TOGGLE = 0;
	static const int REQUEST_REV = 1;
	static const int REQUEST_RELEASE = 2;

	// Start/stop phases double as the CMD_Weapon_Reload argument for the pull and kill-switch clips.
	static const int OFF = 0;
	static const int RUNNING = 1;
	static const int START_SINGLE = 10;
	static const int START_DOUBLE = 11;
	static const int STOPPING = 12;

	// Chain speed in m/s. The weapon graph plays 8 frames at 30 fps per 0.023175 m chain pitch.
	static const float CHAIN_IDLE = 0.45;
	static const float CHAIN_FULL = 6;
	static const float CHAIN_RESPONSE = 4;
	static const float CHAIN_GRAPH_SCALE = 11.50665;

	// Sound events in Sounds/Chainsaw/Chainsaw.acp. Loops wait (ms) until the one-shot's tail drops under idle level.
	static const string SND_IDLE = "SOUND_CHAINSAW_IDLE_LP";
	static const string SND_FULL = "SOUND_CHAINSAW_FULLTHROTTLE_LP";
	static const string SND_REVUP = "SOUND_CHAINSAW_REVUP";
	static const string SND_REVDOWN = "SOUND_CHAINSAW_REVDOWN";
	static const string SND_START_SINGLE = "SOUND_CHAINSAW_START_SINGLE";
	static const string SND_START_DOUBLE = "SOUND_CHAINSAW_START_DOUBLE";
	static const string SND_STOP = "SOUND_CHAINSAW_STOP";
	static const float HOLD_START_SINGLE = 2250;
	static const float HOLD_START_DOUBLE = 3650;
	static const float HOLD_REVUP = 1200;
	static const float HOLD_REVDOWN = 450;

	[Attribute("", UIWidgets.ResourceNamePicker, "Exhaust particle effect", "ptc")]
	protected ResourceName m_sExhaust;
	[Attribute("-0.087 0.04 0.20", desc: "Exhaust outlet in item local space")]
	protected vector m_vExhaustOffset;

	[RplProp(onRplName: "OnStateChanged")]
	protected int m_iPhase;
	[RplProp(onRplName: "OnStateChanged")]
	protected bool m_bThrottle;
	[RplProp(onRplName: "OnStateChanged")]
	protected WorldTimestamp m_PhaseStart;

	// Client presentation only; derived from the replicated state above.
	protected WeaponSoundComponent m_Sound;
	protected WeaponAnimationComponent m_WeaponAnim;
	protected ParticleEffectEntity m_ExhaustEffect;
	protected AudioHandle m_Loop = AudioHandle.Invalid;
	protected AudioHandle m_Rev = AudioHandle.Invalid;
	protected string m_sLoop;
	protected float m_fLoopHoldUntil;
	protected int m_iShownPhase;
	protected int m_iShownDrive;
	protected bool m_bShownThrottle;
	protected int m_iChainVar = -1;
	protected float m_fChainSpeed;
	protected float m_fChainTarget;

	//------------------------------------------------------------------------------------------------
	bool IsRunning() { return m_iPhase == RUNNING; }

	//------------------------------------------------------------------------------------------------
	//! The chainsaw this user has in hand, or null when they hold something else or are dead/unconscious.
	static NC_ChainsawEngineComponent GetHeld(IEntity user)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character) return null;
		CharacterControllerComponent ctrl = character.GetCharacterController();
		if (!ctrl || ctrl.IsDead() || ctrl.IsUnconscious()) return null;
		BaseWeaponManagerComponent manager = ctrl.GetWeaponManagerComponent();
		if (!manager) return null;
		BaseWeaponComponent weapon = manager.GetCurrentWeapon();
		if (!weapon) return null;
		return NC_ChainsawEngineComponent.Cast(weapon.GetOwner().FindComponent(NC_ChainsawEngineComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected ChimeraCharacter GetCarrier()
	{
		InventoryItemComponent item = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
		if (!item) return null;
		InventoryStorageSlot slot = item.GetParentSlot();
		if (!slot || !slot.GetStorage()) return null;
		return ChimeraCharacter.Cast(slot.GetStorage().GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsHeld()
	{
		ChimeraCharacter carrier = GetCarrier();
		return carrier && GetHeld(carrier) == this;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		if (!GetGame().InPlayMode() || System.IsConsoleApp()) return;
		m_Sound = WeaponSoundComponent.Cast(owner.FindComponent(WeaponSoundComponent));
		m_WeaponAnim = WeaponAnimationComponent.Cast(owner.FindComponent(WeaponAnimationComponent));
		// Shows a saw that streams in already running.
		GetGame().GetCallqueue().CallLater(Present);
	}

	// ---- server ----

	//------------------------------------------------------------------------------------------------
	//! Server only. The player controller has already resolved this saw from the requester's hands.
	void ServerRequest(IEntity user, int action)
	{
		if (GetHeld(user) != this) return;
		if (action == REQUEST_RELEASE)
		{
			SetThrottle(false);
			return;
		}

		CharacterControllerComponent ctrl = ChimeraCharacter.Cast(user).GetCharacterController();
		if (ctrl.IsSprinting() || ctrl.IsClimbing() || ctrl.IsChangingItem()) return;
		if (action == REQUEST_REV)
		{
			if (IsRunning()) SetThrottle(true);
			return;
		}

		if (action != REQUEST_TOGGLE || (ctrl.IsUsingItem() && !ctrl.GetInspect())) return;
		if (m_iPhase == RUNNING) SetPhase(STOPPING);
		else if (m_iPhase == OFF) SetPhase(START_SINGLE + Math.RandomInt(0, 2));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetThrottle(bool throttle)
	{
		if (m_bThrottle == throttle) return;
		m_bThrottle = throttle;
		Replication.BumpMe();
		Present();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPhase(int phase)
	{
		m_iPhase = phase;
		m_bThrottle = false;
		ChimeraWorld world = GetGame().GetWorld();
		m_PhaseStart = world.GetServerTimestamp();
		Replication.BumpMe();
		Present();

		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(CompleteSequence);
		queue.Remove(CheckHolder);
		if (phase == START_SINGLE) queue.CallLater(CompleteSequence, 1434);
		else if (phase == START_DOUBLE) queue.CallLater(CompleteSequence, 2100);
		else if (phase == STOPPING) queue.CallLater(CompleteSequence, 800);
		// While the engine is on, dropping, holstering or going down cuts it.
		if (phase != OFF) queue.CallLater(CheckHolder, 250);
	}

	//------------------------------------------------------------------------------------------------
	protected void CompleteSequence()
	{
		if (m_iPhase == STOPPING || !IsHeld()) SetPhase(OFF);
		else SetPhase(RUNNING);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckHolder()
	{
		if (m_iPhase == OFF) return;
		if (!IsHeld())
		{
			SetPhase(OFF);
			return;
		}
		GetGame().GetCallqueue().CallLater(CheckHolder, 250);
	}

	// ---- presentation (every machine with a screen) ----

	//------------------------------------------------------------------------------------------------
	protected void OnStateChanged()
	{
		GetGame().GetCallqueue().Remove(Present);
		GetGame().GetCallqueue().CallLater(Present);
	}

	//------------------------------------------------------------------------------------------------
	protected void Present()
	{
		if (System.IsConsoleApp()) return;

		int drive;
		if (IsRunning())
		{
			drive = 1;
			if (m_bThrottle) drive = 2;
		}
		if (drive != m_iShownDrive)
		{
			m_iShownDrive = drive;
			SetChainTarget(drive);
			SetExhaust(drive);
		}

		if (m_iShownPhase != m_iPhase)
		{
			m_iShownPhase = m_iPhase;
			ShowPhase();
		}

		UpdateSound();
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowPhase()
	{
		if (!IsRunning())
		{
			StopSound(m_Loop);
			StopSound(m_Rev);
			m_sLoop = "";
			m_fLoopHoldUntil = 0;
		}
		if (m_iPhase < START_SINGLE) return;

		// Late joiners and stream-ins don't replay a pull that has already happened.
		if (m_PhaseStart)
		{
			ChimeraWorld world = GetGame().GetWorld();
			if (world.GetServerTimestamp().DiffSeconds(m_PhaseStart) > 0.35) return;
		}

		if (m_Sound)
		{
			float now = GetGame().GetWorld().GetWorldTime();
			if (m_iPhase == START_SINGLE)
			{
				m_Sound.PlayStr(SND_START_SINGLE);
				m_fLoopHoldUntil = now + HOLD_START_SINGLE;
			}
			else if (m_iPhase == START_DOUBLE)
			{
				m_Sound.PlayStr(SND_START_DOUBLE);
				m_fLoopHoldUntil = now + HOLD_START_DOUBLE;
			}
			else
			{
				m_Sound.PlayStr(SND_STOP);
			}
		}

		ChimeraCharacter holder = GetCarrier();
		if (!m_WeaponAnim || !holder || GetHeld(holder) != this) return;
		CharacterAnimationComponent anim = holder.GetAnimationComponent();
		if (!anim) return;
		TAnimGraphCommand command = anim.BindCommand("CMD_Weapon_Reload");
		TAnimGraphCommand weaponCommand = m_WeaponAnim.BindCommand("CMD_Weapon_Reload");
		if (command == -1 || weaponCommand == -1) return;
		anim.CallCommand(command, m_iPhase, 0);
		m_WeaponAnim.CallCommand(weaponCommand, m_iPhase, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateSound()
	{
		if (!m_Sound) return;
		float now = GetGame().GetWorld().GetWorldTime();

		// Rev up on squeeze, rev down on release.
		bool throttle = m_bThrottle && IsRunning();
		if (throttle != m_bShownThrottle)
		{
			m_bShownThrottle = throttle;
			StopSound(m_Rev);
			if (throttle)
			{
				m_Rev = m_Sound.PlayStr(SND_REVUP);
				m_fLoopHoldUntil = now + HOLD_REVUP;
			}
			else if (IsRunning())
			{
				// Rev-down replaces full throttle at once; idle returns once it has wound down.
				if (m_sLoop == SND_FULL)
				{
					StopSound(m_Loop);
					m_sLoop = "";
				}
				m_Rev = m_Sound.PlayStr(SND_REVDOWN);
				m_fLoopHoldUntil = now + HOLD_REVDOWN;
			}
		}

		string loop;
		if (throttle) loop = SND_FULL;
		else if (IsRunning()) loop = SND_IDLE;
		if (loop == m_sLoop) return;

		if (loop != "" && now < m_fLoopHoldUntil)
		{
			int wait = Math.Max(m_fLoopHoldUntil - now, 20);
			GetGame().GetCallqueue().Remove(Present);
			GetGame().GetCallqueue().CallLater(Present, wait);
			return;
		}

		StopSound(m_Loop);
		m_sLoop = loop;
		if (loop != "") m_Loop = m_Sound.PlayStr(loop);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopSound(inout AudioHandle handle)
	{
		if (m_Sound && handle != AudioHandle.Invalid) m_Sound.Terminate(handle);
		handle = AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetExhaust(int drive)
	{
		if (drive == 0)
		{
			if (m_ExhaustEffect) m_ExhaustEffect.StopEmission();
			m_ExhaustEffect = null;
			return;
		}

		if (!m_ExhaustEffect && !m_sExhaust.IsEmpty())
		{
			ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
			params.FollowParent = GetOwner();
			params.Transform[3] = m_vExhaustOffset;
			params.PlayOnSpawn = false;
			params.DeleteWhenStopped = true;
			m_ExhaustEffect = ParticleEffectEntity.SpawnParticleEffect(m_sExhaust, params);
		}
		if (!m_ExhaustEffect) return;

		Particles particles = m_ExhaustEffect.GetParticles();
		if (particles)
		{
			float rate = 8;
			float velocity = 0.16;
			if (drive == 2)
			{
				rate = 24;
				velocity = 0.28;
			}
			particles.SetParam(-1, EmitterParam.BIRTH_RATE, rate);
			particles.SetParam(-1, EmitterParam.VELOCITY, velocity);
		}
		m_ExhaustEffect.Play();
	}

	//------------------------------------------------------------------------------------------------
	//! Frames run only while the chain eases to a new speed (about two seconds), then switch off.
	protected void SetChainTarget(int drive)
	{
		m_fChainTarget = 0;
		if (drive == 1) m_fChainTarget = CHAIN_IDLE;
		else if (drive == 2) m_fChainTarget = CHAIN_FULL;
		if (m_WeaponAnim) SetEventMask(GetOwner(), EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		m_fChainSpeed += (m_fChainTarget - m_fChainSpeed) * Math.Min(CHAIN_RESPONSE * timeSlice, 1);
		if (Math.AbsFloat(m_fChainTarget - m_fChainSpeed) < 0.001)
		{
			m_fChainSpeed = m_fChainTarget;
			ClearEventMask(owner, EntityEvent.FRAME);
		}

		// The graph can take a few frames after equip or stream-in before it binds.
		if (m_iChainVar == -1) m_iChainVar = m_WeaponAnim.BindFloatVariable("NC_ChainSpeed");
		if (m_iChainVar != -1) m_WeaponAnim.SetFloatVariable(m_iChainVar, m_fChainSpeed * CHAIN_GRAPH_SCALE);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(Present);
		queue.Remove(CompleteSequence);
		queue.Remove(CheckHolder);
		StopSound(m_Loop);
		StopSound(m_Rev);
		if (m_ExhaustEffect) m_ExhaustEffect.StopEmission();
		super.OnDelete(owner);
	}
}
