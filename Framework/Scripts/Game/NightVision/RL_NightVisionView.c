//! Wearer-side presentation of night vision goggles: swaps the camera HDR and film-grain post-process
//! (the same slots BI's SCR_NV2DSightsComponent uses on the LAV-25 gunner sight) and draws the tube vignette.
//! First person only. One source at a time; RL_NightVisionComponent drives it every frame while the
//! local player's goggles are down and releases it otherwise. The wearer picks a gain level (StepGain); it is
//! purely visual and stays on this machine for the session.
sealed class RL_NightVisionView
{
	protected static const float VIGNETTE_ASPECT = 16.0 / 9.0;
	protected static const int VIGNETTE_SORT = 0;
	//! Scope (PIP) cameras use HDR slot 10 in SCR_2DPIPSightsComponent
	protected static const int PIP_HDR_PRIORITY = 10;

	protected static RL_NightVisionComponent s_Source;
	protected static bool s_bEffectApplied;
	protected static int s_iEffectCamera = -1;
	protected static SCR_2DPIPSightsComponent s_PIPSights;
	protected static int s_iPIPCamera = -1;
	protected static ResourceName s_sAppliedHDR;
	protected static ResourceName s_sAppliedPIPHDR;

	//! Wearer's gain level for the session, -1 until first used (then the goggles' default)
	protected static int s_iGain = -1;

	protected static Widget s_wRoot;
	protected static Widget s_wMask;
	protected static Widget s_wBarA;
	protected static Widget s_wBarB;
	protected static int s_iLayoutWidth;
	protected static int s_iLayoutHeight;

	//------------------------------------------------------------------------------------------------
	static void Update(notnull RL_NightVisionComponent source, notnull RL_NightVisionComponentClass data)
	{
		if (s_Source && s_Source != source)
			Release(s_Source);

		s_Source = source;

		bool firstPerson = IsLocalFirstPerson();
		UpdateVignette(firstPerson, data);

		bool effect = firstPerson && source.IsPowered();
		UpdateMainCamera(effect, data);
		UpdatePIPCamera(effect, data);
	}

	//------------------------------------------------------------------------------------------------
	static void Release(RL_NightVisionComponent source)
	{
		if (!source || source != s_Source)
			return;

		BaseWorld world = GetGame().GetWorld();
		if (world)
		{
			if (s_bEffectApplied)
				RestoreMainCamera(world, s_iEffectCamera);

			RestorePIPCamera(world);
		}

		s_bEffectApplied = false;
		s_iEffectCamera = -1;
		DestroyVignette();
		s_Source = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Wearer's gain knob: one level brighter (+1) or darker (-1) while the goggles are down
	static void StepGain(int delta)
	{
		if (!s_Source)
			return;

		RL_NightVisionComponentClass data = s_Source.GetData();
		if (!data || data.GetGainLevels() < 2)
			return;

		int gain = Math.ClampInt(CurrentGain(data) + delta, 0, data.GetGainLevels() - 1);
		if (gain == CurrentGain(data))
			return;

		s_iGain = gain;
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_INV_HOTKEY_CONFIRM);
	}

	//------------------------------------------------------------------------------------------------
	//! Current gain level, clamped to what these goggles offer
	static int CurrentGain(notnull RL_NightVisionComponentClass data)
	{
		if (s_iGain < 0)
			return data.GetDefaultGain();

		return Math.ClampInt(s_iGain, 0, data.GetGainLevels() - 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsLocalFirstPerson()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || controller.IsDead())
			return false;

		return !controller.IsInThirdPersonView();
	}

	//------------------------------------------------------------------------------------------------
	protected static void UpdateMainCamera(bool effect, RL_NightVisionComponentClass data)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		int camera = world.GetCurrentCameraId();
		if (!effect || camera < 0)
		{
			if (s_bEffectApplied)
				RestoreMainCamera(world, s_iEffectCamera);

			s_bEffectApplied = false;
			s_iEffectCamera = -1;
			return;
		}

		ResourceName hdr = data.GetHDRMaterial(CurrentGain(data));
		if (s_bEffectApplied && camera == s_iEffectCamera && hdr == s_sAppliedHDR)
			return;

		if (s_bEffectApplied && camera != s_iEffectCamera)
			RestoreMainCamera(world, s_iEffectCamera);

		if (!hdr.IsEmpty())
			world.SetCameraPostProcessEffect(camera, SCR_NV2DSightsComponentClass.HDR_PRIORITY, PostProcessEffectType.HDR, hdr);

		if (!data.GetGrainMaterial().IsEmpty())
			world.SetCameraPostProcessEffect(camera, SCR_NV2DSightsComponentClass.FILM_GRAIN_PRIORITY, PostProcessEffectType.FilmGrain, data.GetGrainMaterial());

		s_bEffectApplied = true;
		s_iEffectCamera = camera;
		s_sAppliedHDR = hdr;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts back the world defaults. Narcos maps use the stock GenericWorldPP_Default, whose slots 16 and 19
	//! hold exactly these vanilla materials.
	protected static void RestoreMainCamera(BaseWorld world, int camera)
	{
		if (camera < 0)
			return;

		world.SetCameraPostProcessEffect(camera, SCR_NV2DSightsComponentClass.HDR_PRIORITY, PostProcessEffectType.HDR, SCR_NV2DSightsComponentClass.DEFAULT_HDR_EFFECT_MATERIAL);
		world.SetCameraPostProcessEffect(camera, SCR_NV2DSightsComponentClass.FILM_GRAIN_PRIORITY, PostProcessEffectType.FilmGrain, SCR_NV2DSightsComponentClass.DEFAULT_GRAIN_EFFECT_MATERIAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Scope picture-in-picture cameras render separately; give them the same image. RAYZI's own NV
	//! scopes manage their scope camera themselves and are left alone.
	protected static void UpdatePIPCamera(bool effect, RL_NightVisionComponentClass data)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		SCR_2DPIPSightsComponent sights;
		if (effect && SCR_2DPIPSightsComponent.IsPIPActive())
			sights = GetLocalPIPSights();

		if (!sights)
		{
			RestorePIPCamera(world);
			return;
		}

		int camera = sights.GetPIPCameraIndex();
		ResourceName hdr = data.GetHDRMaterial(CurrentGain(data));
		if (sights == s_PIPSights && camera == s_iPIPCamera && hdr == s_sAppliedPIPHDR)
			return;

		if (sights != s_PIPSights || camera != s_iPIPCamera)
			RestorePIPCamera(world);

		if (!hdr.IsEmpty())
			world.SetCameraPostProcessEffect(camera, PIP_HDR_PRIORITY, PostProcessEffectType.HDR, hdr);

		if (!data.GetGrainMaterial().IsEmpty())
			world.SetCameraPostProcessEffect(camera, SCR_NV2DSightsComponentClass.FILM_GRAIN_PRIORITY, PostProcessEffectType.FilmGrain, data.GetGrainMaterial());

		s_PIPSights = sights;
		s_iPIPCamera = camera;
		s_sAppliedPIPHDR = hdr;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RestorePIPCamera(BaseWorld world)
	{
		if (s_iPIPCamera < 0)
			return;

		world.SetCameraPostProcessEffect(s_iPIPCamera, SCR_NV2DSightsComponentClass.FILM_GRAIN_PRIORITY, PostProcessEffectType.None, string.Empty);

		// Still looking through the same scope: hand it back its own HDR material
		if (s_PIPSights && s_PIPSights.IsPIPEnabled())
		{
			SCR_2DPIPSightsComponentClass sightsData = SCR_2DPIPSightsComponentClass.Cast(s_PIPSights.GetComponentData(s_PIPSights.GetOwner()));
			if (sightsData)
				world.SetCameraPostProcessEffect(s_iPIPCamera, PIP_HDR_PRIORITY, PostProcessEffectType.HDR, sightsData.GetScopeHDRMaterial());
		}

		s_PIPSights = null;
		s_iPIPCamera = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_2DPIPSightsComponent GetLocalPIPSights()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
			return null;

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		SCR_2DPIPSightsComponent sights = SCR_2DPIPSightsComponent.Cast(weaponManager.GetCurrentSights());
		if (!sights || !sights.IsPIPEnabled())
			return null;

		if (RAYZI_2DPIPNightVisionComponent.Cast(sights))
			return null;

		return sights;
	}

	//------------------------------------------------------------------------------------------------
	protected static void UpdateVignette(bool visible, RL_NightVisionComponentClass data)
	{
		if (!visible)
		{
			if (s_wRoot)
				s_wRoot.SetVisible(false);

			return;
		}

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		if (!s_wRoot)
			CreateVignette(workspace, data);

		if (!s_wRoot)
			return;

		int width = workspace.GetWidth();
		int height = workspace.GetHeight();
		if (width != s_iLayoutWidth || height != s_iLayoutHeight)
			LayoutVignette(width, height);

		s_wRoot.SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CreateVignette(WorkspaceWidget workspace, RL_NightVisionComponentClass data)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		s_wRoot = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(Color.WHITE), VIGNETTE_SORT);
		if (!s_wRoot)
			return;

		s_wRoot.SetName("RL_NightVisionVignette");
		FrameSlot.SetAnchorMin(s_wRoot, 0, 0);
		FrameSlot.SetAnchorMax(s_wRoot, 1, 1);
		FrameSlot.SetOffsets(s_wRoot, 0, 0, 0, 0);

		WidgetFlags imageFlags = flags | WidgetFlags.BLEND | WidgetFlags.STRETCH;
		s_wMask = workspace.CreateWidget(WidgetType.ImageWidgetTypeID, imageFlags, Color.FromInt(Color.WHITE), 0, s_wRoot);
		ImageWidget maskImage = ImageWidget.Cast(s_wMask);
		if (maskImage && !data.GetVignetteTexture().IsEmpty())
			maskImage.LoadImageTexture(0, data.GetVignetteTexture());

		// Letterbox bars for screens that are not 16:9
		s_wBarA = workspace.CreateWidget(WidgetType.ImageWidgetTypeID, imageFlags, Color.FromInt(Color.BLACK), 0, s_wRoot);
		s_wBarB = workspace.CreateWidget(WidgetType.ImageWidgetTypeID, imageFlags, Color.FromInt(Color.BLACK), 0, s_wRoot);

		s_iLayoutWidth = 0;
		s_iLayoutHeight = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static void LayoutVignette(int width, int height)
	{
		s_iLayoutWidth = width;
		s_iLayoutHeight = height;
		if (!s_wMask || !s_wBarA || !s_wBarB || width <= 0 || height <= 0)
			return;

		float aspect = width / (float)height;
		if (aspect >= VIGNETTE_ASPECT)
		{
			// wider than 16:9: bars left and right
			float half = 0.5 * VIGNETTE_ASPECT / aspect;
			SetAnchors(s_wMask, 0.5 - half, 0, 0.5 + half, 1);
			SetAnchors(s_wBarA, 0, 0, 0.5 - half, 1);
			SetAnchors(s_wBarB, 0.5 + half, 0, 1, 1);
		}
		else
		{
			// narrower than 16:9: bars top and bottom
			float halfHeight = 0.5 * aspect / VIGNETTE_ASPECT;
			SetAnchors(s_wMask, 0, 0.5 - halfHeight, 1, 0.5 + halfHeight);
			SetAnchors(s_wBarA, 0, 0, 1, 0.5 - halfHeight);
			SetAnchors(s_wBarB, 0, 0.5 + halfHeight, 1, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetAnchors(Widget widget, float minX, float minY, float maxX, float maxY)
	{
		FrameSlot.SetAnchorMin(widget, minX, minY);
		FrameSlot.SetAnchorMax(widget, maxX, maxY);
		FrameSlot.SetOffsets(widget, 0, 0, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DestroyVignette()
	{
		if (s_wRoot)
			s_wRoot.RemoveFromHierarchy();

		s_wRoot = null;
		s_wMask = null;
		s_wBarA = null;
		s_wBarB = null;
		s_iLayoutWidth = 0;
		s_iLayoutHeight = 0;
	}
}
