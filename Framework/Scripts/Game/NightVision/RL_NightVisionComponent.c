[ComponentEditorProps(category: "Narcos/NightVision", description: "Helmet-mounted night vision goggles: synced flip, battery drain and the wearer's view")]
class RL_NightVisionComponentClass : ScriptComponentClass
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "HDR post-process material while powered (slot 16), used when no gain levels are set", "emat")]
	protected ResourceName m_sHDRMaterial;

	[Attribute(desc: "HDR materials for the gain levels, darkest first. The wearer steps through them (Page Up / Page Down, LB + RT / LB + LT)", uiwidget: UIWidgets.ResourceAssignArray, params: "emat")]
	protected ref array<ResourceName> m_aGainHDRMaterials;

	[Attribute("1", params: "0 9 1", desc: "Gain level a wearer starts on, 0 = the first material in the list")]
	protected int m_iDefaultGain;

	[Attribute("{84CB4AF59D629394}Common/Postprocess/NightVision/NV_FilmGrain.emat", UIWidgets.ResourcePickerThumbnail, "Film grain material while powered (slot 19)", "emat")]
	protected ResourceName m_sGrainMaterial;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Tube vignette, 16:9 black texture with transparent tubes", "edds imageset")]
	protected ResourceName m_sVignetteTexture;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Tube body model; it flips about the hinge at its origin while the owner's model (G24 arm) stays on the shroud", "xob")]
	protected ResourceName m_sBodyModel;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Optional material for the tube body (colour variants)", "emat")]
	protected ResourceName m_sBodyMaterial;

	[Attribute("MI_GPNVG18", desc: "Source material name in the body model that m_sBodyMaterial replaces")]
	protected string m_sBodySourceMaterial;

	[Attribute("0 -138 0", desc: "Hinge rotation when flipped up, degrees (yaw pitch roll). The hinge sits at the body model's origin and the rest pose is flipped down")]
	protected vector m_vUpAngles;

	[Attribute("0 0 0", desc: "Where the body's hinge (its model origin) sits relative to the mount model's origin, metres in model space")]
	protected vector m_vHingeOffset;

	[Attribute("0.4", params: "0.05 3 0.05", desc: "Seconds the flip takes")]
	protected float m_fFlipSeconds;

	[Attribute("1800", params: "60 86400 1", desc: "Seconds of powered time a full battery lasts")]
	protected float m_fBatteryLifeSeconds;

	[Attribute("{12A94705DF2BFD25}Sounds/Items/_SharedData/PickUp/Items_PickUp_Generic.acp", UIWidgets.ResourcePickerThumbnail, "Sound project for the flip click", "acp")]
	protected ResourceName m_sFlipSoundProject;

	[Attribute("SOUND_EQUIP", desc: "Sound event played on every flip")]
	protected string m_sFlipSoundEvent;

	//------------------------------------------------------------------------------------------------
	int GetGainLevels()
	{
		if (!m_aGainHDRMaterials || m_aGainHDRMaterials.IsEmpty())
			return 1;

		return m_aGainHDRMaterials.Count();
	}

	//------------------------------------------------------------------------------------------------
	int GetDefaultGain()
	{
		return Math.ClampInt(m_iDefaultGain, 0, GetGainLevels() - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! HDR material for a gain level (clamped); the single m_sHDRMaterial when no levels are set
	ResourceName GetHDRMaterial(int gain)
	{
		if (!m_aGainHDRMaterials || m_aGainHDRMaterials.IsEmpty())
			return m_sHDRMaterial;

		return m_aGainHDRMaterials[Math.ClampInt(gain, 0, m_aGainHDRMaterials.Count() - 1)];
	}

	ResourceName GetGrainMaterial() { return m_sGrainMaterial; }
	ResourceName GetVignetteTexture() { return m_sVignetteTexture; }
	ResourceName GetBodyModel() { return m_sBodyModel; }

	//! SetObject remap string for the body, empty without a material override
	string GetBodyRemap()
	{
		if (m_sBodyMaterial.IsEmpty())
			return string.Empty;

		return "$remap '" + m_sBodySourceMaterial + "' '" + m_sBodyMaterial + "';";
	}

	vector GetUpAngles() { return m_vUpAngles; }
	vector GetHingeOffset() { return m_vHingeOffset; }
	float GetFlipSeconds() { return m_fFlipSeconds; }
	float GetBatteryLifeSeconds() { return m_fBatteryLifeSeconds; }
	ResourceName GetFlipSoundProject() { return m_sFlipSoundProject; }
	string GetFlipSoundEvent() { return m_sFlipSoundEvent; }
}

//! Night vision goggles mounted in a helmet's RL_HelmetNVG slot.
//! The wearer's machine runs the goggles: it picks up/down (the server relays it to everyone), drains the battery
//! while they are down and reports the charge to the server every 10 % and when it runs dry. Trusting the client here is a
//! deliberate choice (Blake, 2026-10-23): a cheater can at most give himself free battery charge.
//! Server: relays the up/down state, keeps the battery item's charge (saved with the battery), replicates the
//! percent for the tooltip and the wearer, and flips the goggles up once they are no longer on a worn helmet.
//! Every machine with a renderer: spawns a local child entity carrying the tube body and rotates it about the hinge
//! from the replicated state; the owner's own model, the mount, stays clamped to the helmet shroud. Late joiners
//! snap to the state. Bone overrides do not re-apply on slot-attached items after init (measured 2026-10-23),
//! which is why the body is a separate entity.
//! The wearer's machine also drives RL_NightVisionView (post-process + tube vignette) and hides the goggles in
//! first person, where the vignette stands in for them.
class RL_NightVisionComponent : ScriptComponent
{
	protected static const int WEARER_CHECK_MS = 5000;
	//! The wearer reports the charge to the server every this many percent lost (every 3 minutes on a 30 minute battery)
	protected static const int CHARGE_REPORT_STEP = 10;

	[RplProp(onRplName: "OnStateReplicated")]
	protected bool m_bLowered;

	//! Charge of the battery in the compartment, whole percent, -1 without one (tooltip and the wearer's drain)
	[RplProp()]
	protected int m_iBatteryPercent = -1;

	//! Bumped by the server whenever a different battery goes in or out; charge reports for an older one are ignored
	[RplProp()]
	protected int m_iBatteryEpoch;

	//! Presentation: 0 = flipped down (model rest pose), 1 = flipped up
	protected float m_fFlip = 1;
	protected IEntity m_Body;
	protected bool m_bPoseDirty;
	protected bool m_bFrameActive;
	protected bool m_bHiddenForWearer;
	protected bool m_bPresentedLowered;

	protected RL_NightVisionBatteryStorageComponent m_BatteryStorage;
	protected bool m_bWatchingWearer;
	//! Server: the battery the epoch refers to
	protected IEntity m_CurrentBattery;

	//! Wearer's machine: the charge it drains locally (0..1) and what it last saw and reported
	protected bool m_bLocalCharge;
	protected float m_fLocalCharge;
	protected int m_iSeenEpoch = -1;
	protected int m_iSeenPercent = -2;
	protected int m_iReportedPercent;

	//------------------------------------------------------------------------------------------------
	bool IsLowered() { return m_bLowered; }

	//------------------------------------------------------------------------------------------------
	//! Down with a battery that has charge left
	bool IsPowered()
	{
		return m_bLowered && GetBatteryPercent() > 0;
	}

	//------------------------------------------------------------------------------------------------
	RL_NightVisionComponentClass GetData()
	{
		return RL_NightVisionComponentClass.Cast(GetComponentData(GetOwner()));
	}

	//------------------------------------------------------------------------------------------------
	//! The goggles mounted on the helmet this character is wearing, if any
	static RL_NightVisionComponent FindOnCharacter(IEntity character)
	{
		if (!character || character.IsDeleted())
			return null;

		EquipedLoadoutStorageComponent loadoutStorage = EquipedLoadoutStorageComponent.Cast(character.FindComponent(EquipedLoadoutStorageComponent));
		if (!loadoutStorage)
			return null;

		LoadoutSlotInfo headSlot = loadoutStorage.GetSlotFromArea(LoadoutHeadCoverArea);
		if (!headSlot)
			return null;

		IEntity helmet = headSlot.GetAttachedEntity();
		if (!helmet)
			return null;

		BaseInventoryStorageComponent helmetStorage = BaseInventoryStorageComponent.Cast(helmet.FindComponent(ClothNodeStorageComponent));
		if (!helmetStorage)
			return null;

		int slotCount = helmetStorage.GetSlotsCount();
		for (int i = 0; i < slotCount; i++)
		{
			InventoryStorageSlot slot = helmetStorage.GetSlot(i);
			if (!slot)
				continue;

			IEntity attached = slot.GetAttachedEntity();
			if (!attached)
				continue;

			RL_NightVisionComponent nightVision = RL_NightVisionComponent.Cast(attached.FindComponent(RL_NightVisionComponent));
			if (nightVision)
				return nightVision;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The character wearing the helmet these goggles are mounted on, or null
	ChimeraCharacter GetWearer()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(owner.GetRootParent());
		if (!character || character == owner)
			return null;

		if (FindOnCharacter(character) != this)
			return null;

		return character;
	}

	//------------------------------------------------------------------------------------------------
	//! The battery in the compartment, if any (any machine; contents replicate)
	RL_BatteryComponent GetBattery()
	{
		if (!m_BatteryStorage)
			return null;

		return m_BatteryStorage.GetBattery();
	}

	//------------------------------------------------------------------------------------------------
	//! Battery charge in whole percent, or -1 without a battery. Server: the battery item; the wearer's machine:
	//! its local drain; anyone else: the replicated value.
	int GetBatteryPercent()
	{
		if (Replication.IsServer())
		{
			RL_BatteryComponent battery = GetBattery();
			if (!battery)
				return -1;

			return battery.GetChargePercent();
		}

		if (m_bLocalCharge && m_iBatteryPercent >= 0)
			return RL_BatteryComponent.ChargeToPercent(m_fLocalCharge);

		return m_iBatteryPercent;
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	//! Relays the wearer's choice to everyone
	void SetLowered_S(bool lowered)
	{
		if (!Replication.IsServer())
			return;

		if (lowered == m_bLowered)
			return;

		m_bLowered = lowered;
		Replication.BumpMe();

		if (m_bLowered)
			StartWatchingWearer_S();
		else
			StopWatchingWearer_S();

		if (!RL_Utils.IsDedicatedServer())
			OnStateReplicated();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a battery went in or out of the compartment, or the battery's charge changed
	void OnBatteryChanged_S()
	{
		if (!Replication.IsServer())
			return;

		RL_BatteryComponent battery = GetBattery();
		IEntity batteryEntity;
		if (battery)
			batteryEntity = battery.GetOwner();

		bool changed;
		if (batteryEntity != m_CurrentBattery)
		{
			m_CurrentBattery = batteryEntity;
			m_iBatteryEpoch++;
			changed = true;
		}

		int percent = GetBatteryPercent();
		if (percent != m_iBatteryPercent)
		{
			m_iBatteryPercent = percent;
			changed = true;
		}

		if (changed)
			Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the wearer's machine reports the charge it drained to. Reports for a battery that has since been
	//! swapped are ignored. The value is trusted on purpose (see the class comment).
	void ApplyChargeReport_S(int epoch, float charge)
	{
		if (!Replication.IsServer() || epoch != m_iBatteryEpoch)
			return;

		RL_BatteryComponent battery = GetBattery();
		if (battery)
			battery.SetCharge(charge);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartWatchingWearer_S()
	{
		if (m_bWatchingWearer)
			return;

		m_bWatchingWearer = true;
		GetGame().GetCallqueue().CallLater(CheckWearer_S, WEARER_CHECK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopWatchingWearer_S()
	{
		if (!m_bWatchingWearer)
			return;

		m_bWatchingWearer = false;
		GetGame().GetCallqueue().Remove(CheckWearer_S);
	}

	//------------------------------------------------------------------------------------------------
	//! Goggles that left a worn helmet (dropped, stored, helmet taken off, wearer gone) flip up for everyone
	protected void CheckWearer_S()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
		{
			StopWatchingWearer_S();
			return;
		}

		if (!GetWearer())
			SetLowered_S(false);
	}

	//------------------------------------------------------------------------------------------------
	// Wearer's machine
	//------------------------------------------------------------------------------------------------
	//! Follows the replicated charge (a new battery, a server-side change) and drains it locally while powered,
	//! reporting every CHARGE_REPORT_STEP percent lost and the moment it runs dry. Up to one step can be lost on a
	//! relog or crash, which is accepted (Blake, 2026-10-23).
	protected void UpdateLocalCharge(notnull RL_NightVisionComponentClass data, float timeSlice)
	{
		m_bLocalCharge = true;
		if (m_iBatteryEpoch != m_iSeenEpoch || m_iBatteryPercent != m_iSeenPercent)
		{
			// our own report coming back matches the local value; anything else replaces it
			if (m_iBatteryEpoch != m_iSeenEpoch || m_iBatteryPercent != RL_BatteryComponent.ChargeToPercent(m_fLocalCharge))
				m_fLocalCharge = Math.Max(m_iBatteryPercent, 0) / 100.0;

			m_iSeenEpoch = m_iBatteryEpoch;
			m_iSeenPercent = m_iBatteryPercent;
			m_iReportedPercent = RL_BatteryComponent.ChargeToPercent(m_fLocalCharge);
		}

		if (!m_bLowered || m_iBatteryPercent < 0 || m_fLocalCharge <= 0)
			return;

		m_fLocalCharge = Math.Max(m_fLocalCharge - timeSlice / Math.Max(data.GetBatteryLifeSeconds(), 1), 0);
		int percent = RL_BatteryComponent.ChargeToPercent(m_fLocalCharge);
		bool stepLost = percent <= m_iReportedPercent - CHARGE_REPORT_STEP;
		bool ranDry = percent == 0 && m_iReportedPercent > 0;
		if (!stepLost && !ranDry)
			return;

		m_iReportedPercent = percent;
		SCR_ChimeraCharacter wearer = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (wearer)
			wearer.ReportNightVisionCharge(m_iBatteryEpoch, m_fLocalCharge);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnParentSlotChanged(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		if (!RL_Utils.IsDedicatedServer())
		{
			// new place: rebuild the body and pose on the next tick, re-check who wears them
			m_bPoseDirty = true;
			SetFrameActive(true);
		}

		if (!Replication.IsServer() || !m_bLowered)
			return;

		if (!GetWearer())
			SetLowered_S(false);
	}

	//------------------------------------------------------------------------------------------------
	// Presentation
	//------------------------------------------------------------------------------------------------
	protected void OnStateReplicated()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		if (m_bPresentedLowered != m_bLowered)
		{
			m_bPresentedLowered = m_bLowered;
			PlayFlipSound();
		}

		SetFrameActive(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayFlipSound()
	{
		RL_NightVisionComponentClass data = GetData();
		if (!data || data.GetFlipSoundProject().IsEmpty())
			return;

		IEntity owner = GetOwner();
		SCR_SoundManagerModule soundManager = SCR_SoundManagerModule.GetInstance(owner.GetWorld());
		if (!soundManager)
			return;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = data.GetFlipSoundProject();
		soundConfig.m_sSoundEventName = data.GetFlipSoundEvent();

		SCR_AudioSource audioSource = soundManager.CreateAudioSource(owner, soundConfig, owner.GetOrigin());
		if (audioSource)
			soundManager.PlayAudioSource(audioSource);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetFrameActive(bool active)
	{
		if (active == m_bFrameActive)
			return;

		// Goggles live in inventory slots, where entity frame events do not run; tick from the call queue instead
		m_bFrameActive = active;
		if (active)
			GetGame().GetCallqueue().CallLater(FrameTick, 0, true);
		else
			GetGame().GetCallqueue().Remove(FrameTick);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsWornByLocalPlayer()
	{
		IEntity local = SCR_PlayerController.GetLocalControlledEntity();
		if (!local)
			return false;

		// Cheap check every frame; the server flips the goggles up as soon as they leave a worn helmet
		return GetOwner().GetRootParent() == local;
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyPose()
	{
		RL_NightVisionComponentClass data = GetData();
		if (!data)
			return;

		UpdateBody(data);
		if (!m_Body)
			return;

		float eased = m_fFlip * m_fFlip * (3 - 2 * m_fFlip);
		vector rotation[3];
		Math3D.AnglesToMatrix(data.GetUpAngles() * eased, rotation);
		vector local[4];
		local[0] = rotation[0];
		local[1] = rotation[1];
		local[2] = rotation[2];
		local[3] = data.GetHingeOffset();
		m_Body.SetLocalTransform(local);
		m_Body.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! The body exists only while the goggles are mounted on a helmet, where the prefab shows its worn model (the
	//! mount). On the ground and in inventories the prefab's drop model is the body itself, so nothing is spawned.
	protected void UpdateBody(notnull RL_NightVisionComponentClass data)
	{
		IEntity owner = GetOwner();
		bool wanted = !owner.IsDeleted() && !data.GetBodyModel().IsEmpty() && m_BatteryStorage != null;
		if (wanted)
		{
			InventoryStorageSlot slot = m_BatteryStorage.GetParentSlot();
			wanted = slot && ClothNodeStorageComponent.Cast(slot.GetStorage()) != null;
		}

		if (!wanted)
		{
			DestroyBody();
			return;
		}

		if (m_Body)
			return;

		Resource resource = Resource.Load(data.GetBodyModel());
		if (!resource || !resource.IsValid())
			return;

		VObject model = resource.GetResource().ToVObject();
		if (!model)
			return;

		m_Body = GetGame().SpawnEntity(GenericEntity, owner.GetWorld());
		if (!m_Body)
			return;

		m_Body.SetObject(model, data.GetBodyRemap());
		m_Body.ClearFlags(EntityFlags.TRACEABLE, false);
		owner.AddChild(m_Body, -1);

		// Born under a parent the inventory already hid: stay hidden with it
		if ((owner.GetFlags() & EntityFlags.VISIBLE) == 0 || m_bHiddenForWearer)
			m_Body.ClearFlags(EntityFlags.VISIBLE, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyBody()
	{
		if (!m_Body)
			return;

		IEntity owner = GetOwner();
		if (owner)
			owner.RemoveChild(m_Body);

		delete m_Body;
		m_Body = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The wearer's own goggles would sit in front of the first-person camera; the vignette replaces them
	protected void SetHiddenForWearer(bool hidden)
	{
		if (hidden == m_bHiddenForWearer)
			return;

		// Not recursive: a battery stored in the compartment is a child too and must stay hidden
		m_bHiddenForWearer = hidden;
		IEntity owner = GetOwner();
		if (hidden)
		{
			owner.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_Body)
				m_Body.ClearFlags(EntityFlags.VISIBLE, false);
		}
		else
		{
			owner.SetFlags(EntityFlags.VISIBLE, false);
			if (m_Body)
				m_Body.SetFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLocalFirstPerson()
	{
		ChimeraCharacter local = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!local)
			return false;

		CharacterControllerComponent controller = local.GetCharacterController();
		return controller && !controller.IsInThirdPersonView();
	}

	//------------------------------------------------------------------------------------------------
	protected void FrameTick()
	{
		IEntity owner = GetOwner();
		RL_NightVisionComponentClass data = GetData();
		if (!owner || owner.IsDeleted() || !data)
		{
			SetFrameActive(false);
			return;
		}

		float timeSlice = owner.GetWorld().GetTimeSlice();

		// hinge
		float target = 1;
		if (m_bLowered)
			target = 0;

		bool animating = m_fFlip != target;
		if (animating)
		{
			float step = timeSlice / Math.Max(data.GetFlipSeconds(), 0.01);
			if (target > m_fFlip)
				m_fFlip = Math.Min(m_fFlip + step, target);
			else
				m_fFlip = Math.Max(m_fFlip - step, target);
		}

		if (animating || m_bPoseDirty)
		{
			m_bPoseDirty = false;
			ApplyPose();
		}

		// wearer's battery and view
		bool wornLocally = IsWornByLocalPlayer();
		if (wornLocally)
		{
			UpdateLocalCharge(data, timeSlice);
		}
		else
		{
			m_bLocalCharge = false;
			m_iSeenEpoch = -1;
		}

		SetHiddenForWearer(wornLocally && IsLocalFirstPerson());

		if (m_bLowered && wornLocally)
			RL_NightVisionView.Update(this, data);
		else
			RL_NightVisionView.Release(this);

		if (!animating && !wornLocally)
			SetFrameActive(false);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		// Late joiners and streamed-in goggles snap to the replicated state without animating
		m_bPresentedLowered = m_bLowered;
		if (m_bLowered)
			m_fFlip = 0;
		else
			m_fFlip = 1;

		// The body is spawned and posed on the first tick, outside entity init; the tick then stops itself
		// unless the goggles are on the local player's head
		m_bPoseDirty = true;
		SetFrameActive(true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		if (!GetGame().InPlayMode())
			return;

		m_BatteryStorage = RL_NightVisionBatteryStorageComponent.Cast(owner.FindComponent(RL_NightVisionBatteryStorageComponent));
		if (m_BatteryStorage)
			m_BatteryStorage.m_OnParentSlotChangedInvoker.Insert(OnParentSlotChanged);

		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		StopWatchingWearer_S();
		SetFrameActive(false);
		DestroyBody();
		RL_NightVisionView.Release(this);

		if (m_BatteryStorage)
			m_BatteryStorage.m_OnParentSlotChangedInvoker.Remove(OnParentSlotChanged);

		super.OnDelete(owner);
	}
}
