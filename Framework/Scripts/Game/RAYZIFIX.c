// Overrides for RayzisOptics fixes
// SCR_PlayerController fix is in RAY_ModularScopePlayerComponent.c (sealed method, full file replacement)

// Fix: Missing bounds check on array access - client can crash server with bad configId
/*modded class RAY_ModularScopeComponentV2
{
	override ResourceName GetSwapPrefab(int id)
	{
		if (!m_aAttachments || m_aAttachments.IsEmpty())
		{
			if (Replication.IsServer()) PrintFormat("[RAYZIFIX] GetSwapPrefab SKIP null/empty attachments id=%1", id);
			return string.Empty;
		}

		if (id < 0 || id >= m_aAttachments.Count())
		{
			if (Replication.IsServer()) PrintFormat("[RAYZIFIX] GetSwapPrefab SKIP OOB id=%1 count=%2", id, m_aAttachments.Count());
			return string.Empty;
		}

		return super.GetSwapPrefab(id);
	}

	override ResourceName GetRequiredPrefab(int id)
	{
		if (!m_aAttachments || m_aAttachments.IsEmpty())
		{
			if (Replication.IsServer()) PrintFormat("[RAYZIFIX] GetRequiredPrefab SKIP null/empty attachments id=%1", id);
			return string.Empty;
		}

		if (id < 0 || id >= m_aAttachments.Count())
		{
			if (Replication.IsServer()) PrintFormat("[RAYZIFIX] GetRequiredPrefab SKIP OOB id=%1 count=%2", id, m_aAttachments.Count());
			return string.Empty;
		}

		return super.GetRequiredPrefab(id);
	}
}
*/
// Fix: Braces bug - thermal post-process applied unconditionally and never cleared on disable
// Original code: only first SetCameraPostProcessEffect was inside the if(m_pMaterial) guard
// Lines 22-23 ran always. Also never branched on 'enabled' parameter.
// Also: GetOwner() and GetGame().GetWorld() chain can be null
modded class RAYZI_2DPIPThermalComponent
{
	override void SetPIPEnabled(bool enabled)
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] ThermalComponent.SetPIPEnabled SKIP null GetOwner");
			return;
		}

		const RAYZI_2DPIPThermalComponentClass data = RAYZI_2DPIPThermalComponentClass.Cast(GetComponentData(GetOwner()));
		if (!data)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] ThermalComponent.SetPIPEnabled SKIP null data");
			return;
		}

		if (m_pMaterial && enabled)
		{
			BaseWorld world = GetGame().GetWorld();
			if (world)
			{
				world.SetCameraPostProcessEffect(data.GetCameraIndex(), 10, PostProcessEffectType.HDR, data.GetScopeHDRMaterial());
				world.SetCameraPostProcessEffect(data.GetCameraIndex(), 8, PostProcessEffectType.ThermalImaging, m_rThermalPP);
				//world.SetCameraPostProcessEffect(data.GetCameraIndex(), 10, PostProcessEffectType.HDR, data.GetScopeHDRMaterial());
			}
			else
			{
				//if (Replication.IsServer()) Print("[RAYZIFIX] ThermalComponent.SetPIPEnabled SKIP null GetWorld");
			}
		}

		super.SetPIPEnabled(enabled);
	}
}

// Fix: m_pMaterial and m_PIPCamera null crash in UpdateScopeMaterial (runs every frame during ADS)
// Also: GetOwner() null in GetComponentData(GetOwner()) call
modded class RAYZI_2DPIPSightsComponent
{
	override void UpdateScopeMaterial()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.UpdateScopeMaterial SKIP null GetOwner");
			return;
		}

		if (!m_pMaterial)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.UpdateScopeMaterial SKIP null m_pMaterial");
			return;
		}

		if (!m_PIPCamera)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.UpdateScopeMaterial SKIP null m_PIPCamera");
			return;
		}

		super.UpdateScopeMaterial();
	}
}

// Fix: character.GetCharacterController().GetWeaponManagerComponent() unsafe chain
// GetCharacterController() can return null during death/init transitions - crashes client
// All 5 condition classes in Conditions.c have same bug
modded class SCRO_ReticleColorCondition
{
	override protected SCRO_CollimatorSightsComponent CurrentSights(SCR_AvailableActionsConditionData data)
	{
		IEntity controlledEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlledEntity)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(controlledEntity);
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] ReticleColorCondition SKIP null GetCharacterController");
			return null;
		}

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		BaseSightsComponent currentSights = weaponManager.GetCurrentSights();
		if (!currentSights)
			return null;

		return SCRO_CollimatorSightsComponent.Cast(currentSights);
	}
}

modded class SCRO_ReticleShapeCondition
{
	override protected SCRO_CollimatorSightsComponent CurrentSights(SCR_AvailableActionsConditionData data)
	{
		IEntity controlledEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlledEntity)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(controlledEntity);
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] ReticleShapeCondition SKIP null GetCharacterController");
			return null;
		}

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		BaseSightsComponent currentSights = weaponManager.GetCurrentSights();
		if (!currentSights)
			return null;

		return SCRO_CollimatorSightsComponent.Cast(currentSights);
	}
}

modded class SCRO_RangeFinderCondition
{
	override protected SCRO_CollimatorSightsComponent CurrentSights(SCR_AvailableActionsConditionData data)
	{
		IEntity controlledEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlledEntity)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(controlledEntity);
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] RangeFinderCondition SKIP null GetCharacterController");
			return null;
		}

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		BaseSightsComponent currentSights = weaponManager.GetCurrentSights();
		if (!currentSights)
			return null;

		return SCRO_CollimatorSightsComponent.Cast(currentSights);
	}
}

modded class SCRO_2DPIPNightVisionCondition
{
	override protected RAYZI_2DPIPNightVisionComponent CurrentNVComponent(SCR_AvailableActionsConditionData data)
	{
		IEntity controlledEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlledEntity)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(controlledEntity);
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVisionCondition SKIP null GetCharacterController");
			return null;
		}

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		BaseSightsComponent currentSights = weaponManager.GetCurrentSights();
		if (!currentSights)
			return null;

		return RAYZI_2DPIPNightVisionComponent.Cast(currentSights);
	}
}

modded class SCRO_2DPIPNightVisionInvertCondition
{
	override protected RAYZI_2DPIPNightVisionComponent CurrentNVComponent(SCR_AvailableActionsConditionData data)
	{
		IEntity controlledEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!controlledEntity)
			return null;

		ChimeraCharacter character = ChimeraCharacter.Cast(controlledEntity);
		if (!character)
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVisionInvertCondition SKIP null GetCharacterController");
			return null;
		}

		BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
		if (!weaponManager)
			return null;

		BaseSightsComponent currentSights = weaponManager.GetCurrentSights();
		if (!currentSights)
			return null;

		return RAYZI_2DPIPNightVisionComponent.Cast(currentSights);
	}
}

// Fix: m_SignalsManager null in GetActionNameScript - engine calls without CanBePerformed gate
modded class SCRO_Capsanim
{
	//--- Fix #6: Init null owner guard
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		if (!pOwnerEntity)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] Capsanim.Init SKIP null pOwnerEntity");
			return;
		}

		super.Init(pOwnerEntity, pManagerComponent);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (!m_SignalsManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] Capsanim.GetActionNameScript SKIP null m_SignalsManager");
			return false;
		}

		return super.GetActionNameScript(outName);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_SignalsManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] Capsanim.PerformAction SKIP null m_SignalsManager");
			return;
		}

		super.PerformAction(pOwnerEntity, pUserEntity);
	}
}

// Fix: GetOwner() null in signal manager init and sound playback
modded class SCRO_CollimatorSightsComponent
{
	override protected void InitializeSignalManager_Magnifier()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] CollimatorSights.InitSignalMgr SKIP null GetOwner");
			return;
		}

		super.InitializeSignalManager_Magnifier();
	}

	override protected void PlayReticleSound()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] CollimatorSights.PlayReticleSound SKIP null GetOwner");
			return;
		}

		super.PlayReticleSound();
	}

	override protected void PlayMagnifierSound()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] CollimatorSights.PlayMagnifierSound SKIP null GetOwner");
			return;
		}

		super.PlayMagnifierSound();
	}

	//--- Fix #7/#8: UpdateRange camera/world null crash
	override private void UpdateRange()
	{
		CameraManager camManager = GetGame().GetCameraManager();
		if (!camManager)
			return;

		CameraBase camera = camManager.CurrentCamera();
		if (!camera)
			return;

		if (!GetOwner())
			return;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		vector camTransform[4];
		camera.GetWorldCameraTransform(camTransform);

		vector lookDirection = camTransform[2].Normalized();
		vector startPosition = GetOwner().GetOrigin();
		vector targetPosition = startPosition + (lookDirection * maxRange);

		autoptr TraceParam trace = new TraceParam;
		ChimeraCharacter playerCharacter = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());

		trace.Exclude = playerCharacter;
		trace.Flags = TraceFlags.DEFAULT | TraceFlags.ANY_CONTACT;
		trace.LayerMask = EPhysicsLayerDefs.Projectile;
		trace.Start = startPosition;
		trace.End = targetPosition;

		float hit = world.TraceMove(trace, null);

		if (!trace.TraceEnt)
		{
			currentRange = 0;
			UpdateDigitIndices(currentRange);
			UpdateBaseReticleOffset();
			PlayReticleSound();
			return;
		}

		int distance = hit * maxRange;
		Math.Round(distance);

		if (distance > maxRange)
		{
			currentRange = 0;
			UpdateDigitIndices(currentRange);
			UpdateBaseReticleOffset();
			PlayReticleSound();
			return;
		}

		currentRange = distance;
		UpdateDigitIndices(currentRange);
		UpdateBaseReticleOffset();
		PlayReticleSound();
	}

	//--- Fix #10: ZeroingTables chain can be null in OnPostInit
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		auto tables = ZeroingTables.GetZeroingTables();
		if (tables)
			m_ZeroingTable = tables.Get(m_SelectedCaliber);

		UpdateDigitIndices(0);
	}

	//--- Fix #15: GetInputManager() null on dedicated server
	override void OnSightADSActivate()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] CollimatorSights.OnSightADSActivate SKIP null InputManager");
			return;
		}

		super.OnSightADSActivate();
	}

	override void OnSightADSDeactivated()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] CollimatorSights.OnSightADSDeactivated SKIP null InputManager");
			return;
		}

		super.OnSightADSDeactivated();
	}
}

// Fix #15: GetInputManager() null on dedicated server for MultiLevel collimator
modded class SCRO_MultiLevelCollimatorSightsComponent
{
	override void OnSightADSActivate()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] MultiLevelCollimator.OnSightADSActivate SKIP null InputManager");
			return;
		}

		super.OnSightADSActivate();
	}

	override void OnSightADSDeactivated()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] MultiLevelCollimator.OnSightADSDeactivated SKIP null InputManager");
			return;
		}

		super.OnSightADSDeactivated();
	}
}

// Fix: m_InventoryItemComp.GetOwner().GetParent() chain - GetOwner() can be null
modded class RAY_SwapModularAction
{
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_InventoryItemComp)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] SwapModularAction.CanBePerformed SKIP null m_InventoryItemComp");
			return false;
		}

		if (!m_InventoryItemComp.GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] SwapModularAction.CanBePerformed SKIP null GetOwner");
			return false;
		}

		return super.CanBePerformedScript(user);
	}
}

// Fix #13: FindComponent(WeaponComponent) can return null, Replication.FindId(null) is unsafe
modded class SCR_2DSightsComponent
{
	override protected void AdjustZoom(float value)
	{
		if (!m_SightsFovInfo || value == 0)
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		IEntity parent = owner.GetParent();

		SCR_ChimeraCharacter pParentCharacter = null;
		IEntity parentParent = parent;
		while (parentParent)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(parentParent);
			if (character)
			{
				pParentCharacter = character;
				break;
			}
			parentParent = parentParent.GetParent();
		}

		m_ZoomInputBuffer += value;

		float absoluteBufferValue = m_ZoomInputBuffer;
		if (absoluteBufferValue < 0)
			absoluteBufferValue = -absoluteBufferValue;

		int zoomSteps = Math.Floor(absoluteBufferValue);
		if (zoomSteps > 0)
		{
			for (int i = 0; i < zoomSteps; i++)
			{
				if (m_ZoomInputBuffer > 0 && m_iSelectedZoomLevel < m_SightsFovInfo.GetStepsCount() - 1)
				{
					m_iSelectedZoomLevel++;
					SelectZoomLevel(m_iSelectedZoomLevel);

					if (parent && pParentCharacter)
					{
						WeaponComponent weaponComp = WeaponComponent.Cast(parent.FindComponent(WeaponComponent));
						if (weaponComp)
							pParentCharacter.SetNewZoomLevel(m_iSelectedZoomLevel, true, Replication.FindItemId(weaponComp));
					}
				}
				else if (m_ZoomInputBuffer < 0 && m_iSelectedZoomLevel > 0)
				{
					m_iSelectedZoomLevel--;
					SelectZoomLevel(m_iSelectedZoomLevel);

					if (parent && pParentCharacter)
					{
						WeaponComponent weaponComp = WeaponComponent.Cast(parent.FindComponent(WeaponComponent));
						if (weaponComp)
							pParentCharacter.SetNewZoomLevel(m_iSelectedZoomLevel, false, Replication.FindItemId(weaponComp));
					}
				}

				if (m_ZoomInputBuffer > 0)
					m_ZoomInputBuffer -= 1.0;
				else
					m_ZoomInputBuffer += 1.0;
			}
		}

		if (m_ZoomInputBuffer > -0.1 && m_ZoomInputBuffer < 0.1)
			m_ZoomInputBuffer = 0.0;
	}
}

// Fix #14: Missing semicolon in SetPIPEnabled + GetOwner()/GetWorld() null guards
modded class RAYZI_2DPIPNightVisionComponent
{
	override void SetPIPEnabled(bool enabled)
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.SetPIPEnabled SKIP null GetOwner");
			return;
		}

		const RAYZI_2DPIPNightVisionComponentClass data = RAYZI_2DPIPNightVisionComponentClass.Cast(GetComponentData(GetOwner()));
		if (!data)
			return;

		InitNightVisionMaterials();

		BaseWorld world = GetGame().GetWorld();
		if (!world)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.SetPIPEnabled SKIP null GetWorld");
			return;
		}

		if (enabled)
		{
			world.SetCameraPostProcessEffect(data.GetCameraIndex(), 10, PostProcessEffectType.HDR, RAYZI_rScopeHDRMatrial);

			if (m_bIsNightVisionOn)
			{
				if (m_pFilmGrainMaterial1)
					world.SetCameraPostProcessEffect(data.GetCameraIndex(), 9, PostProcessEffectType.FilmGrain, m_rScopeFilmGrainMatrial);
				if (m_pFilmGrainMaterial2)
					world.SetCameraPostProcessEffect(data.GetCameraIndex(), 8, PostProcessEffectType.FilmGrain, m_rScopeFilmGrainMatrial2);
			}
			else
			{
				world.SetCameraPostProcessEffect(data.GetCameraIndex(), 9, PostProcessEffectType.None, "");
				world.SetCameraPostProcessEffect(data.GetCameraIndex(), 8, PostProcessEffectType.None, "");
			}
		}

		SynchronizeNightVisionParams(true);
		SetNVColorFadeTargetFromNVState();
		ApplyNightVisionColor();
		ApplyDesaturationWeights(true);
		super.SetPIPEnabled(enabled);
	}

	//--- Fix: InitNightVisionMaterials GetOwner() null
	override protected void InitNightVisionMaterials()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.InitNightVisionMaterials SKIP null GetOwner");
			return;
		}

		super.InitNightVisionMaterials();
	}

	//--- Fix: RegisterNVInputs/UnregisterNVInputs GetInputManager() null on server
	override protected void RegisterNVInputs()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.RegisterNVInputs SKIP null InputManager");
			return;
		}

		super.RegisterNVInputs();
	}

	override protected void UnregisterNVInputs()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.UnregisterNVInputs SKIP null InputManager");
			return;
		}

		super.UnregisterNVInputs();
	}

	//--- Fix: OnSightADSActivated/Deactivated call unsafe RegisterNVInputs + InitNightVisionMaterials
	override void OnSightADSActivated()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.OnSightADSActivated SKIP null GetOwner");
			return;
		}

		super.OnSightADSActivated();
	}

	override void OnSightADSDeactivated()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.OnSightADSDeactivated SKIP null GetOwner");
			return;
		}

		super.OnSightADSDeactivated();
	}

	//--- Fix: SwitchNightVision GetOwner() + GetWorld() chains
	override void SwitchNightVision(bool enabled)
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.SwitchNightVision SKIP null GetOwner");
			return;
		}

		BaseWorld world = GetGame().GetWorld();
		if (!world)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.SwitchNightVision SKIP null GetWorld");
			return;
		}

		super.SwitchNightVision(enabled);
	}

	//--- Fix: ApplyDesaturationWeights GetWorld().GetTimeSlice() chain
	override protected void ApplyDesaturationWeights(bool instant = false)
	{
		if (!instant)
		{
			BaseWorld world = GetGame().GetWorld();
			if (!world)
			{
				//if (Replication.IsServer()) Print("[RAYZIFIX] NightVision.ApplyDesaturationWeights SKIP null GetWorld");
				return;
			}
		}

		super.ApplyDesaturationWeights(instant);
	}
}

// Fix: MagnifierAnim - GetOwner() null in InitializeSignalManager_Magnifier and PlaySound_M
// These are on SCR_2DPIPSightsComponent via modded class in SCRO_MagnifierAnim.c
// Note: SCR_2DPIPSightsComponent is also modded by SCRO_ZoomKnobAnim.c (same class)
modded class SCR_2DPIPSightsComponent
{
	//--- Fix: MagnifierAnim InitializeSignalManager_Magnifier GetOwner() null
	override protected void InitializeSignalManager_Magnifier()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.InitSignalMgr_Magnifier SKIP null GetOwner");
			return;
		}

		super.InitializeSignalManager_Magnifier();
	}

	//--- Fix: MagnifierAnim PlaySound_M GetOwner() null (deferred via CallLater, owner may be gone)
	override protected void PlaySound_M()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.PlaySound_M SKIP null GetOwner");
			return;
		}

		super.PlaySound_M();
	}

	//--- Fix: MagnifierAnim OnSightADSActivated GetCallqueue() chain
	override void OnSightADSActivated()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.OnSightADSActivated SKIP null GetOwner");
			return;
		}

		super.OnSightADSActivated();
	}

	//--- Fix: ZoomKnobAnim InitializeSignalManager_RO GetOwner() null
	override protected void InitializeSignalManager_RO()
	{
		if (!GetOwner())
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] 2DPIPSights.InitSignalMgr_RO SKIP null GetOwner");
			return;
		}

		super.InitializeSignalManager_RO();
	}
}

// Fix: RAY_SwapModularAction - PerformActionInternal + CanBeShownScript null chains
modded class RAY_SwapModularAction
{
	override protected void PerformActionInternal(SCR_InventoryStorageManagerComponent manager, IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_InventoryManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] SwapModularAction.PerformActionInternal SKIP null m_InventoryManager");
			return;
		}

		super.PerformActionInternal(manager, pOwnerEntity, pUserEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_InventoryManager)
		{
			//if (Replication.IsServer()) Print("[RAYZIFIX] SwapModularAction.CanBeShownScript SKIP null m_InventoryManager");
			return false;
		}

		return super.CanBeShownScript(user);
	}
}

// SCR_PlayerController (RAY_AskToSetupSwappedPrefab / RAY_RPC_SetupSwappedPrefab)
// Already guarded in RAY_ModularScopePlayerComponent.c and BUGFIX-PART2-UWU.c
// Cannot override modded-class methods from another modded block
