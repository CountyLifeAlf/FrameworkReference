sealed modded class SCR_EntityHelper
{
	override static void DeleteEntityAndChildren(IEntity entity)
	{
		if(Replication.IsServer())
		{
			if (entity) Print("[DeleteDebug] DeleteEntityAndChildren " + entity + " was deleted");
			//Debug.DumpStack();
		}
		if (entity)
			RplComponent.DeleteRplEntity(entity, false);
	}
}

/*
modded class SCR_DestructibleBuildingEntity
{
	void ~SCR_DestructibleBuildingEntity()
	{
		if (!GetGame().InPlayMode())
			return;
		
		if(Replication.IsServer())
		{
			//PrintFormat("[DeleteDebug] %1 was deleted", this);
			//Debug.DumpStack();
		}
	}
}
*/
modded class SCR_DestructibleBuildingComponent
{
	protected override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		EnableDamageHandling(false);
	}
	protected override void OnFilteredContact(IEntity owner, IEntity other, Contact contact) {}
	protected override void OnFrame(IEntity owner, float timeSlice) {}
}


sealed modded class SCR_CampaignBuildingNetworkComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_AddBuildingValue(int buildingValue, RplId compId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_AddBuildingValue", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_RemoveEditorMode(int playerID, RplId compId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_RemoveEditorMode", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_RequestEnterBuildingMode(RplId rplProviderId, int playerID, bool UserActionActivationOnly, bool UserActionUsed, bool useAllAvailableProviders)  {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_RequestEnterBuildingMode", eOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_RequestBuildModeProvider() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_RequestBuildModeProvider", eOwner);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_AddXPReward(int playerId) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_AddXPReward", eOwner);
	}
}

modded class SCR_PlacingEditorComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void CreateEntityServer(SCR_EditorPreviewParams params, RplId prefabID, int playerID, int entityIndex, bool isQueue, array<RplId> recipientIds, bool canBePlayer, RplId holderId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlacingEditorComponent] CreateEntityServer", eOwner);
	}

	override static SCR_EditableEntityComponent SpawnEntityResource(SCR_EditorPreviewParams params, Resource prefabResource, int playerID = 0, bool isQueue = false, SCR_EditableEntityComponent recipient = null, bool canBePlayer = false) {
		RL_Utils.LogRpcAsk("[SCR_PlacingEditorComponent] SpawnEntityResource", playerID);
		return null;
	}

	override void OnBeforeEntityCreatedServer(ResourceName prefab) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_PlacingEditorComponent] OnBeforeEntityCreatedServer", eOwner);
	}

}
/*
modded class SCR_InventoryStorageManagerComponent
{
	override void AskServerToDeleteEntity(IEntity ent)
	{
		Print("[DeleteDebug FIX] AskServerToDeleteEntity");
		if(!ent)
			return;

		InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(ent);
		if(!itemComponent)
			return;

		RplComponent rplComp = RL_Comp<RplComponent>.Find(ent);
		if (!rplComp)
			return;
			
		RplId rplId = rplComp.Id();
		Rpc(RpcAsk_ServerToDeleteEntity, rplId);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_ServerToDeleteEntity(RplId targetRplId)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_ServerToDeleteEntity", eOwner);
		return;
	}
}
*/
modded class SCR_BaseGameMode
{
	protected bool m_bRoleChangeLocked = false;

	override protected void OnGameModeStart()
	{
		super.OnGameModeStart();
		if (Replication.IsServer())
		{
			SaveGameManager mgr = GetGame().GetSaveGameManager();
			if (mgr)
			{
				mgr.SetSavingAllowed(false);
				PrintFormat("[DeleteDebug FIX] Vanilla SaveGameManager autosave disabled");
			}
		}
	}

	override void EndGameMode(SCR_GameModeEndData endData)
	{
		Print("[DeleteDebug FIX] SCR_BaseGameMode");
	}

	override void OnPlayerRoleChange(int playerId, EPlayerRole roleFlags)
	{
		if (m_bRoleChangeLocked)
		{
			PrintFormat("[DeleteDebug FIX] Blocked recursive OnPlayerRoleChange player %1", playerId);
			return;
		}
		m_bRoleChangeLocked = true;
		super.OnPlayerRoleChange(playerId, roleFlags);
		m_bRoleChangeLocked = false;
	}
}

/*
sealed modded class SCR_PrefabDeleterEntity
{
	override private bool QueryEntities(IEntity e)
	{
		Print("[DeleteDebug FIX] SCR_PrefabDeleterEntity");
		return true;
	}
}
*/

sealed modded class SCR_ScenarioFrameworkActionDeleteEntity
{

	override void OnActivate(IEntity object)
	{
		Print("[DeleteDebug FIX] SCR_ScenarioFrameworkActionDeleteEntity OnActivate");
	}
}
sealed modded class SCR_ScenarioFrameworkActionAddItemToInventory
{
	override void OnActivate(IEntity object)
	{
		Print("[DeleteDebug FIX] SCR_ScenarioFrameworkActionAddItemToInventory OnActivate");
	}
}

sealed modded class SCR_Tutorial_Intro_WakeUp
{
	override protected void OnPlayerSpawned()
	{
		Print("[DeleteDebug FIX] SCR_Tutorial_Intro_WakeUp OnPlayerSpawned");
	}

}
sealed modded class SCR_TutorialStageHub
{
	override protected void PrepareWorldAssets()
	{
		Print("[DeleteDebug FIX] PrepareWorldAssets");
	}
}
sealed modded class SCR_TutorialLogic_SeizingCourse
{
	override void OnCourseStart()
	{
		Print("[DeleteDebug FIX] SCR_TutorialLogic_SeizingCourse OnCourseStart");
	}

	override void OnCourseEnd()
	{
		Print("[DeleteDebug FIX] SCR_TutorialLogic_SquadLeadership OnCourseEnd");
	}
}
sealed modded class SCR_TutorialLogic_SquadLeadership
{
	override void HandleRemnantGroup(string groupName)
	{
		Print("[DeleteDebug FIX] SCR_TutorialLogic_SquadLeadership HandleRemnantGroup");
	}
}
sealed modded class SCR_Tutorial_SquadLeadership_ORDER_MOVE_2
{
	override void OnWaypointAdded(AIWaypoint wp)
	{
		Print("[DeleteDebug FIX] SCR_Tutorial_SquadLeadership_ORDER_MOVE_2 OnWaypointAdded");
	}
}
sealed modded class SCR_TutorialGamemodeComponent
{
	protected override void OnGameModeStart()
	{
		Print("[DeleteDebug FIX] SCR_TutorialGamemodeComponent OnGameModeStart");
	}
	override void DespawnCourseAssets()
	{
		Print("[DeleteDebug FIX] SCR_TutorialGamemodeComponent DespawnCourseAssets");
		
	}
	override IEntity SpawnAsset(string name, ResourceName type, IEntity spawnpoint = null, bool respawn = true)
	{
		Print("[DeleteDebug FIX] SCR_TutorialGamemodeComponent SpawnAsset");
		return null;
	}
	override void HandleGarbage(bool force = false)
	{
		Print("[DeleteDebug FIX] SCR_TutorialGamemodeComponent HandleGarbage");
	}
}
sealed modded class SCR_TutorialLogic_CombatEngineering
{
	override void OnCourseStart()
	{
		Print("[DeleteDebug FIX] SCR_TutorialLogic_CombatEngineering OnCourseStart");
	}
}


modded class SCR_GridSpawnerEntity
{
	override protected void DeleteEntities()
	{
		Print("[DeleteDebug FIX] SCR_GridSpawnerEntity DeleteEntities");
	}
	override protected bool Spawn(int index, out vector centerPoint)
	{
		Print("[DeleteDebug FIX] SCR_GridSpawnerEntity Spawn");
		return false;
	}
}
sealed modded class SCR_CampaignBuildingEditorComponent
{
	override protected void EOnEditorDeactivate()
	{
		Print("[DeleteDebug FIX] EOnEditorDeactivate");
	}
}
sealed modded class SCR_LifetimeComponent
{
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_fLifeTime || !owner || owner.IsDeleted()) return;
		if (m_fLifeTime < 0)
		{
			Print("[DeleteDebug FIX] SCR_LifetimeComponent EOnFrame");
			SCR_EntityHelper.DeleteEntityAndChildren(owner);
			return;
		}
		m_fLifeTime -= timeSlice;
	}
}

sealed modded class SCR_DefenderSpawnerComponent
{
	void ~SCR_DefenderSpawnerComponent()
	{
		Print("[DeleteDebug FIX] SCR_DefenderSpawnerComponent");
	}
}
sealed modded class SCR_CatalogEntitySpawnerComponent
{
	void ~SCR_CatalogEntitySpawnerComponent()
	{
		Print("[DeleteDebug FIX] SCR_CatalogEntitySpawnerComponent");
	}
	override void DeletePreviewEntity()
	{
		Print("[DeleteDebug FIX] SCR_CatalogEntitySpawnerComponent DeletePreviewEntity");
	}
}
modded class SCR_CampaignMilitaryBaseComponent
{
	override protected void RemoveFortifications()
	{
		Print("[DeleteDebug FIX] SCR_CatalogEntitySpawnerComponent RemoveFortifications");
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignMilitaryBaseComponent] RemoveFortifications", eOwner);
	}

	override void OnServiceBuilt_AfterInit(SCR_ServicePointComponent service) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignMilitaryBaseComponent] OnServiceBuilt_AfterInit", eOwner);
	}

	override void SpawnBuilding(ResourceName prefab, vector position, vector rotation, bool isMainTent = false) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CampaignMilitaryBaseComponent] SpawnBuilding", eOwner);
	}
}
sealed modded class SCR_CampaignBuildingManagerComponent
{
	override protected void RemoveEditorMode(int playerID)
	{
		Print("[DeleteDebug FIX] SCR_CampaignBuildingManagerComponent RemoveEditorMode");
		SCR_EditorManagerEntity editorManager = GetEditorManagerEntity(playerID);
		if (!editorManager)
			return;

		SCR_EditorModeEntity editorModeEntity = editorManager.FindModeEntity(EEditorMode.BUILDING);
		if (!editorModeEntity)
			return;

		SCR_EntityHelper.DeleteEntityAndChildren(editorModeEntity);
	}
}
sealed modded class SCR_CampaignBuildingLayoutComponent
{
	override void DeletePreview()
	{
		Print("[DeleteDebug FIX] SCR_CampaignBuildingLayoutComponent DeletePreview");
	}
	override void SpawnComposition()
	{
		Print("[DeleteDebug FIX] SCR_CampaignBuildingLayoutComponent SpawnComposition");
	}
}
sealed modded class SCR_CampaignBuildingCompositionComponent
{
	override void CheckExistingChild()
	{
		Print("[DeleteDebug FIX] SCR_CampaignBuildingCompositionComponent CheckExistingChild");
	}
}
/*
sealed modded class SCR_ChimeraAIAgent
{
	override void EnsureAILimit()
	{
		//CALLED A LOT
		//Print("[DeleteDebug FIX] SCR_CampaignBuildingCompositionComponent EnsureAILimit");
	}
}
*/
sealed modded class SCR_AIDebugVisualization
{
	override static void Init()
	{
		Print("[DeleteDebug FIX] SCR_AIDebugVisualization Init");
	}
}

modded class AZS_RESTCalls {
	override static AZS_RESTCalls GetInstance() {
		Print("[AZS_RESTCalls] Disabled");
		m_pRestCtx = null;
		return null;
	}
}


// more null checks because apparently we can do their job better than them
modded class SCR_PushVehicleAction {
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		if (!pOwnerEntity || pOwnerEntity.IsDeleted()) return;
		IEntity eOwnerRoot = pOwnerEntity.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted()) return;
		m_Rpl = RplComponent.Cast(eOwnerRoot.FindComponent(RplComponent));
		m_fApplicationInterval = 1 / m_iForceApplicationFrequency;
#ifdef ENABLE_DIAG
		DiagMenu.RegisterBool(SCR_DebugMenuID.DEBUGUI_VEHICLES_UNFLIP, "", "Visualize push force", "Vehicles");
#endif
	}

	//! Can this action be shown in the UI to the provided user entity?
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		if (!super.CanBeShownScript(user))
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		if (character.IsInVehicle())
			return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
			return false;

		if (controller.IsSwimming())
			return false;

		if (controller.GetStance() == ECharacterStance.PRONE)
			return false;

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		IEntity owner = eOwner.GetRootParent();
		if (!owner || owner.IsDeleted()) return false;
		CharacterAnimationComponent characterAnimationComp = controller.GetAnimationComponent();
		if (!characterAnimationComp || characterAnimationComp.GetLinkedEntity() == owner)
			return false;

		Physics physics = owner.GetPhysics();
		if (!physics)
			return false;

		if (m_fLinearSpeedLimit > 0 && physics.GetVelocity().LengthSq() > m_fLinearSpeedLimit * m_fLinearSpeedLimit)
			return false;

		if (m_fAngularSpeedLimit > 0 && physics.GetAngularVelocity().LengthSq() > m_fAngularSpeedLimit * m_fAngularSpeedLimit)
			return false;

		return true;
	}

	override protected void ApplyForce(IEntity rootEntity, IEntity pUserEntity, float timeSlice, vector forceOffset = vector.Zero)
	{
		// Only run where vehicle is being simulated
		if (!m_Rpl || m_Rpl.Role() != RplRole.Authority && !m_Rpl.IsOwnerProxy())
			return;

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character || !rootEntity || rootEntity.IsDeleted() || character.IsDeleted())
			return;

		m_fApplicationDeltaTime += timeSlice;
		if (m_fApplicationDeltaTime < m_fApplicationInterval)
			return;

		// Get force origin, target and direction
		vector forceOrigin = character.EyePosition();
		Physics physics = rootEntity.GetPhysics();
		if (!physics) return;
		SCR_ChimeraCharacter SCRcharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		string cid = "0";
		if (SCRcharacter) cid = SCRcharacter.GetCharacterId();
		Print("[SCR_PushVehicleAction] ApplyForce " + forceOffset + " cid=" + cid + " " + rootEntity);
		vector forceTarget = rootEntity.CoordToParent(physics.GetCenterOfMass());
		//equal Y to ensure that foce vector isnt going to have odd angle because of the distance between the player and the vehicle
		forceOrigin[1] = forceTarget[1];
		vector forceDirection = vector.Direction(forceTarget, forceOrigin);
		//normalized to prevent force scaling based on how far player is away from the vehicle
		forceDirection.Normalize();

		float force = Math.Min(m_fMassToForce * physics.GetMass(), m_fForceLimit);
		if (!m_bPull)
			force *= -1;

		float linearSpeedFactor = 1;
		if (m_fLinearSpeedLimit > 0)
			linearSpeedFactor -= Math.Clamp(physics.GetVelocity().LengthSq() / (m_fLinearSpeedLimit * m_fLinearSpeedLimit), 0, 1);

		float angularSpeedFactor = 1;
		if (m_fAngularSpeedLimit > 0)
			angularSpeedFactor -= Math.Clamp(physics.GetAngularVelocity().LengthSq() / (m_fAngularSpeedLimit * m_fAngularSpeedLimit), 0, 1);

		vector impulse = (m_fApplicationDeltaTime * force * linearSpeedFactor * angularSpeedFactor) * forceDirection;
		m_fApplicationDeltaTime = 0;
		// Apply force above and below center of mass for best efficiency
		physics.ApplyImpulseAt(forceTarget + forceOffset, impulse * FORCE_SCALE);

		if (forceOffset != vector.Zero)
			physics.ApplyImpulseAt(forceTarget - (forceOffset * m_fCounterForceOffsetMultiplier), impulse * COUNTERFORCE_SCALE);//lowered by another 50% to reduce sliding

#ifdef ENABLE_DIAG
		if (DiagMenu.GetBool(SCR_DebugMenuID.DEBUGUI_VEHICLES_UNFLIP))
		{
			m_aShapes.Clear();
			ShapeFlags shapeFlags = ShapeFlags.NOZBUFFER | ShapeFlags.TRANSP | ShapeFlags.DOUBLESIDE | ShapeFlags.NOOUTLINE;
			m_aShapes.Insert(Shape.CreateArrow(forceTarget, forceTarget + forceOffset, 0.1, Color.BLUE, shapeFlags));
			m_aShapes.Insert(Shape.CreateArrow(forceOrigin, forceOrigin - forceDirection, 0.1, Color.RED, shapeFlags));
			m_aShapes.Insert(Shape.CreateArrow(forceTarget + forceOffset, forceTarget + forceOffset + impulse, 1, Color.GREEN, shapeFlags));
			if (forceOffset != vector.Zero)
			{
				m_aShapes.Insert(Shape.CreateArrow(forceTarget, forceTarget - (forceOffset * m_fCounterForceOffsetMultiplier), 0.1, Color.PINK, shapeFlags));
				m_aShapes.Insert(Shape.CreateArrow(forceTarget - (forceOffset * m_fCounterForceOffsetMultiplier), forceTarget - (forceOffset * m_fCounterForceOffsetMultiplier) + (impulse * COUNTERFORCE_SCALE), 1, Color.BLACK, shapeFlags));
			}
		}
#endif
	}

	//! Called when someone tries to perform the continuous action, user entity is typically character
	override void PerformContinuousAction(IEntity pOwnerEntity, IEntity pUserEntity, float timeSlice)
	{
		if (pOwnerEntity && !pOwnerEntity.IsDeleted()) ApplyForce(pOwnerEntity.GetRootParent(), pUserEntity, timeSlice);
	}

}

modded class SCR_PlayerController
{
	override void EOnInit(IEntity owner)
	{
		if (!owner) return;
		super.EOnInit(owner);
	}

	override protected void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		if (!to)
		{
			PrintFormat("[DeleteDebug FIX] OnControlledEntityChanged null entity blocked");
			return;
		}
		super.OnControlledEntityChanged(from, to);
	}
}

modded class SCR_PlayerRadioSpawnPointCampaign
{
	override bool CanFinalizeSpawn_S(SCR_SpawnRequestComponent requestComponent, SCR_SpawnData data, IEntity entity)
	{
		if (!entity) return false;
		return super.CanFinalizeSpawn_S(requestComponent, data, entity);
	}
}

modded class SCR_PerceivedFactionManagerComponent
{
	override void OnPlayerSpawnFinalize_S(SCR_SpawnRequestComponent requestComponent, SCR_SpawnHandlerComponent handlerComponent, SCR_SpawnData data, IEntity entity)
	{
		if (!entity) return;
		super.OnPlayerSpawnFinalize_S(requestComponent, handlerComponent, data, entity);
	}
}

modded class SCR_DestructionDamageManagerComponent
{
	override void DeleteParentWithEffects()
	{
		if (GetDestructionBaseData().GetDestructionQueued())
			return;
		super.DeleteParentWithEffects();
	}

	override void DeleteDestructibleDelayed()
	{
		if (GetDestructionBaseData().GetDestructionQueued())
			return;
		GetDestructionBaseData().SetDestructionQueued(true);
		super.DeleteDestructibleDelayed();
	}
}
modded class SCR_CompartmentAccessComponent
{
	private int m_iMoveInRetry = 0;
	override protected void MoveInVehicleOwner(RplId slotEntityID, int slotID, bool performWhenPaused)
	{
		if(!RplComponent.Cast(Replication.FindItem(slotEntityID)))
		{
			m_iMoveInRetry++;
			if(m_iMoveInRetry > 150)
			{
				PrintFormat("[DeleteDebug FIX] MoveInVehicleOwner slot %1 never replicated after %2 attempts", slotEntityID, m_iMoveInRetry);
				m_iMoveInRetry = 0;
				return;
			}
			GetGame().GetCallqueue().CallLater(MoveInVehicleOwner, 75, false, slotEntityID, slotID, performWhenPaused);
			return;
		}
		m_iMoveInRetry = 0;
		super.MoveInVehicleOwner(slotEntityID, slotID, performWhenPaused);
	}
}

modded class SCR_EditableEntityUIRuleTracker {
	override bool HasState(SCR_EditableEntityComponent entity) {
		if (!entity || !m_SlotManager || !m_Rule) return false;
		return (entity.GetEntityStates() | m_SlotManager.GetForcedStates()) & m_Rule.GetStates();
	}
}

modded class SCR_EntityToolbarItemEditorUIComponent {
	override void SetEntity(SCR_EditableEntityComponent entity, Widget widget, SCR_EditableEntitySlotManagerUIComponent slotManager) {
		if (!entity || !widget) return;
		if (slotManager) {		
			Widget slotWidget = widget.FindAnyWidget(m_sIconWidgetName);
			if (slotWidget) {
				SCR_EditableEntityBaseSlotUIComponent slot = SCR_EditableEntityBaseSlotUIComponent.Cast(slotWidget.FindHandler(SCR_EditableEntityBaseSlotUIComponent));
				if (slot) slotManager.InsertSlotExternal(entity, slot);
			}
		} else {
			Debug.Error2(ToString(), string.Format("SCR_EditableEntitySlotManagerUIComponent UI component is missing on %1!", widget.GetName()));
		}
		
		SCR_UIInfo info = entity.GetInfo();
		if (info) {
			m_NameWidget = TextWidget.Cast(widget.FindAnyWidget(m_sNameWidgetName));
			if (m_NameWidget) {
				//--- Set name after a delay - GetPlayerID() would return incorrect value for newly created players
				GetGame().GetCallqueue().CallLater(SetName, 1, false, entity);
			
				//--- Add refresh event (e.g., when group identity changes)
				if (entity.GetOnUIRefresh()) {
					entity.GetOnUIRefresh().Insert(RefreshName);
					m_Entity = entity;
				}
			}
		}
	}
}

#ifdef WORKBENCH
modded class ForestGeneratorEntity {
	override protected int GenerateEntities(notnull array<float> previousPoints2D, SCR_ForestGeneratorOutlinePositionChecker outlineChecker, bool forceRegeneration = false)
	{
		WorldEditorAPI worldEditorAPI = _WB_GetEditorAPI();

		BaseWorld world = worldEditorAPI.GetWorld();
		if (!world)
			return 0;

		// create new trees

		Debug.BeginTimeMeasure();
		RefreshObstacles();
		Debug.EndTimeMeasure("Obstacles scan");

		// draw obstacles
		if (m_bDrawDebugShapesObstacles)
		{
			foreach (SCR_ObstacleDetectorSplineInfo info : s_ObstacleDetector.GetObstacles())
			{
				if (info.m_fClearance == 0) // an area obstacle
				{
					s_DebugShapeManager.AddAABBRectangleXZ(info.m_vMinWithClearance, info.m_vMaxWithClearance);
				}
				else // a road-like obstacle
				{
					vector maxWithClearance;
					foreach (int index, vector minWithClearance : info.m_aMinsWithClearance)
					{
						maxWithClearance = info.m_aMaxsWithClearance[index];
						s_DebugShapeManager.AddAABBRectangleXZ(minWithClearance, maxWithClearance);
					}
				}
			}
		}

		bool partialGeneration = !forceRegeneration && m_bAllowPartialRegeneration && m_Source.GetNumChildren() > 0;

		bool useScaleCurve = m_fGlobalOutlineScaleCurveDistance > 0 && !m_aGlobalOutlineScaleCurve.IsEmpty();
		float scaleCurveDistanceDivisor;
		array<float> curveKnots;
		if (useScaleCurve)
		{
			// scaleCurveDistanceDivisor = 1 / m_fGlobalOutlineScaleCurveDistance;
			scaleCurveDistanceDivisor = SCALE_CURVE_RANGE / m_fGlobalOutlineScaleCurveDistance;
			// scaleCurveDistanceDivisor = 1;
			curveKnots = {};
			foreach (vector scalePoint : m_aGlobalOutlineScaleCurve)
			{
				curveKnots.Insert(scalePoint[0]);
			}
		}

		// init done

		int topLevelEntitiesCount, bottomLevelEntitiesCount;
		int smallOutlineEntitiesCount, middleOutlineEntitiesCount;
		int clusterEntitiesCount, otherEntitiesCount;
		int generatedEntitiesCount;
		int setVariableValueCalls;

		TraceParam traceParam = new TraceParam();
		traceParam.Flags = TraceFlags.WORLD;

		map<ResourceName, ref SCR_RandomisationEditorData> randomValuesMap = new map<ResourceName, ref SCR_RandomisationEditorData>();
		SCR_RandomisationEditorData randomisationData;
		SCR_ForestGeneratorTreeBase baseEntry;
		IEntitySource entitySource;
		vector entityMatrix[4];
		FallenTree fallenTree;
		WideForestGeneratorClusterObject wideObject;

		for (int i, count = m_Grid.GetEntryCount(); i < count; ++i)
		{
			vector worldPos;
			baseEntry = m_Grid.GetEntry(i, worldPos);
			if (!baseEntry.m_Prefab) // .IsEmpty()
				continue;

			worldPos[1] = world.GetSurfaceY(worldPos[0], worldPos[2]);							// snaps to ground here
			vector localPos = CoordToLocal(worldPos);
			localPos[1] = localPos[1] + baseEntry.m_fVerticalOffset;

			if (partialGeneration) // TODO: move to Grid population instead?
			{
				if (
					Math2D.IsPointInPolygon(previousPoints2D, localPos[0], localPos[2]) &&		// if in the old shape
					!outlineChecker.IsPosWithinSetDistance(localPos)							// and not near a new outline
				)
					continue;
			}

			float scale = baseEntry.m_fScale;
			if (useScaleCurve && scale > 0)
			{
				float distanceFromShape = SCR_Math3D.GetDistanceFromSplineXZ(m_aShapePoints, localPos);
				if (distanceFromShape <= m_fGlobalOutlineScaleCurveDistance)
				{
					// (m_fOutlineScaleCurveDistance - distanceFromShape) because right-to-left curve reading
					float scaleFactor = LegacyCurve.Curve(ECurveType.CatmullRom, (m_fGlobalOutlineScaleCurveDistance - distanceFromShape) * scaleCurveDistanceDivisor, m_aGlobalOutlineScaleCurve, curveKnots)[1];

					if (scaleFactor < SCALE_CURVE_MIN_VALUE)
						scaleFactor = SCALE_CURVE_MIN_VALUE;
					else
					if (scaleFactor > SCALE_CURVE_MAX_VALUE)
						scaleFactor = SCALE_CURVE_MAX_VALUE;

					scale *= scaleFactor;
				}
			}

			if (scale < MIN_POSSIBLE_SCALE_VALUE)
			{
				PrintFormat("Avoiding near-zero scale tree (scale = %1 < %2)", scale, MIN_POSSIBLE_SCALE_VALUE, level: LogLevel.DEBUG);
				continue;
			}

			if (s_Benchmark)
				s_Benchmark.BeginMeasure("obstacleDetection");

			// providing a generated entities list would hinder performance here
			bool hasObstacle = s_ObstacleDetector.HasObstacle(worldPos);

			if (s_Benchmark)
				s_Benchmark.EndMeasure("obstacleDetection");

			if (hasObstacle)
				continue;

			if (partialGeneration)
			{
				if (m_bDrawDebugShapesRegeneration)
					s_DebugShapeManager.AddLine(worldPos, worldPos + DEBUG_VERTICAL_LINE, REGENERATION_CREATION_COLOUR);
			}

			if (s_Benchmark)
				s_Benchmark.BeginMeasure("createEntity");
			if (!worldEditorAPI) continue;

			entitySource = worldEditorAPI.CreateEntity(baseEntry.m_Prefab, string.Empty, m_iSourceLayerID, m_Source, localPos, vector.Zero);

			if (s_Benchmark)
				s_Benchmark.EndMeasure("createEntity");

			generatedEntitiesCount++;
			switch (baseEntry.m_eType)
			{
				case SCR_ETreeType.TOP:				topLevelEntitiesCount++;		break;
				case SCR_ETreeType.BOTTOM:			bottomLevelEntitiesCount++;		break;
				case SCR_ETreeType.MIDDLE_OUTLINE:	middleOutlineEntitiesCount++;	break;
				case SCR_ETreeType.SMALL_OUTLINE:	smallOutlineEntitiesCount++;	break;
				case SCR_ETreeType.CLUSTER:			clusterEntitiesCount++;			break;
				default:							otherEntitiesCount++;			break;
			}

			if (m_bDrawDebugShapes)
				s_DebugShapeManager.AddSphere(worldPos, 1 + 5 - (int)baseEntry.m_eType, GetColorForTree(baseEntry.m_iGroupIndex, baseEntry.m_eType), ShapeFlags.NOOUTLINE);
				// 1 + 5 because 5x SCR_ETreeType types

			if (!entitySource || !worldEditorAPI) continue;
			IEntity sourcetoent = worldEditorAPI.SourceToEntity(entitySource);
			if (!sourcetoent) continue;
			sourcetoent.GetTransform(entityMatrix);

			if (s_Benchmark)
				s_Benchmark.BeginMeasure("editSequenceCalculation");

			float randomVerticalOffset;
			vector randomAngles; // pitch yaw roll
			bool alignToNormal;

			if (!randomValuesMap.Find(baseEntry.m_Prefab, randomisationData))
			{
				randomisationData = SCR_RandomisationEditorData.CreateFromEntitySource(entitySource);
				randomValuesMap.Insert(baseEntry.m_Prefab, randomisationData);
			}

			if (randomisationData)
			{
				randomVerticalOffset = SafeRandomFloatInclusive(randomisationData.m_vRandomVertOffset[0], randomisationData.m_vRandomVertOffset[1]);

				randomAngles[0] = SafeRandomFloatInclusive(-randomisationData.m_fRandomPitchAngle, randomisationData.m_fRandomPitchAngle);
				randomAngles[1] = SafeRandomFloatInclusive(0, 360);
				randomAngles[2] = SafeRandomFloatInclusive(-randomisationData.m_fRandomRollAngle, randomisationData.m_fRandomRollAngle);

				alignToNormal = randomisationData.m_bAlignToNormal;
			}
			else
			{
				if (baseEntry.m_fVerticalOffset > 0)
					randomVerticalOffset = SafeRandomFloatInclusive(-baseEntry.m_fVerticalOffset, baseEntry.m_fVerticalOffset);

				if (baseEntry.m_fRandomPitchAngle > 0)
					randomAngles[0] = SafeRandomFloatInclusive(-baseEntry.m_fRandomPitchAngle, baseEntry.m_fRandomPitchAngle);

				randomAngles[1] = SafeRandomFloatInclusive(0, 360);

				if (baseEntry.m_fRandomRollAngle > 0)
					randomAngles[2] = SafeRandomFloatInclusive(-baseEntry.m_fRandomRollAngle, baseEntry.m_fRandomRollAngle);

				// alignToNormal = false;
			}

			fallenTree = FallenTree.Cast(baseEntry);
			wideObject = WideForestGeneratorClusterObject.Cast(baseEntry);

			if (wideObject)
				alignToNormal = wideObject.m_bAlignToNormal;
			else
			if (fallenTree)
				alignToNormal = fallenTree.m_bAlignToNormal;

			if (randomAngles[1] != 0) // yaw first
				SCR_Math3D.RotateAround(entityMatrix, entityMatrix[3], entityMatrix[1], -Math.DEG2RAD * randomAngles[1], entityMatrix);

			if (randomAngles[0] != 0)
				SCR_Math3D.RotateAround(entityMatrix, entityMatrix[3], entityMatrix[0], -Math.DEG2RAD * randomAngles[0], entityMatrix);

			if (randomAngles[2] != 0)
				SCR_Math3D.RotateAround(entityMatrix, entityMatrix[3], entityMatrix[2], -Math.DEG2RAD * randomAngles[2], entityMatrix);

			if (alignToNormal)
			{
				traceParam.Start = worldPos + vector.Up;
				traceParam.End = worldPos - vector.Up;
				world.TraceMove(traceParam, null);

				entityMatrix[1] = traceParam.TraceNorm.Normalized();					// newUp
				entityMatrix[0] = (entityMatrix[1] * entityMatrix[2]).Normalized();		// newRight
				entityMatrix[2] = (entityMatrix[0] * entityMatrix[1]).Normalized();		// newForward
			}

			vector angles = Math3D.MatrixToAngles(entityMatrix);

			if (s_Benchmark)
				s_Benchmark.EndMeasure("editSequenceCalculation");

			if (s_Benchmark)
				s_Benchmark.BeginMeasure("editSequence");

			if (angles != vector.Zero || scale != 1)
			{
				worldEditorAPI.BeginEditSequence(entitySource);

				if (angles != vector.Zero)
					worldEditorAPI.SetVariableValue(entitySource, null, "angles", string.Format("%1 %2 %3", angles[1], angles[0], angles[2]));

				if (scale != 1)
					worldEditorAPI.SetVariableValue(entitySource, null, "scale", scale.ToString());

				worldEditorAPI.EndEditSequence(entitySource);
			}

			if (s_Benchmark)
				s_Benchmark.EndMeasure("editSequence");
		}

		ClearObstacles(); // frees RAM

		if (m_bPrintArea)
			Print("Area of the polygon is: " + m_fArea.ToString(lenDec: 2) + " square meters", LogLevel.NORMAL);

		if (m_bPrintEntitiesCount)
		{
			Print("Forest generator generated: " + topLevelEntitiesCount + " entities in top level", LogLevel.NORMAL);
			Print("Forest generator generated: " + bottomLevelEntitiesCount + " entities in bottom level", LogLevel.NORMAL);
			Print("Forest generator generated: " + middleOutlineEntitiesCount + " entities in middle outline", LogLevel.NORMAL);
			Print("Forest generator generated: " + smallOutlineEntitiesCount + " entities in small outline", LogLevel.NORMAL);
			Print("Forest generator generated: " + clusterEntitiesCount + " entities in clusters", LogLevel.NORMAL);
			if (otherEntitiesCount > 0)
				Print("Forest generator generated: " + clusterEntitiesCount + " uncategorised entities", LogLevel.WARNING);

			Print("Forest generator generated: " + generatedEntitiesCount + " entities in total (" + setVariableValueCalls + " WE API calls)", LogLevel.NORMAL);
		}

		return generatedEntitiesCount;
	}
}
#endif

// fix more nullpointers in base game code because incompetence aka no nullcheck andys ruined this engine
// let the vme happen because ai slop
/*
modded class SCR_InventoryStorageManagerComponent {
	override protected void OnItemAdded(BaseInventoryStorageComponent storageOwner, IEntity item) {		
		if (!item || !m_Storage) return;
		super.OnItemAdded(storageOwner, item);

		SCR_ConsumableItemComponent consumable = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
		if (consumable && consumable.GetConsumableType() == SCR_EConsumableType.BANDAGE) m_iHealthEquipment++;

		if (m_Storage && storageOwner == m_Storage.GetWeaponStorage()) ExecuteItemInsertionCallback(item, storageOwner, true);
	}
}
*/


modded class SCR_TransformingEditorComponent {
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void StartEditingServer(int pivotId, array<int> entityIds, vector dummyVector, vector transform[4], bool isUnderwater, EEditorTransformVertical verticalMode) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_TransformingEditorComponent] StartEditingServer", eOwner);

		super.StartEditingServer(pivotId, entityIds, dummyVector, transform, isUnderwater, verticalMode);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void ConfirmEditingServer(SCR_EditorPreviewParams params, int playerID) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_TransformingEditorComponent] ConfirmEditingServer", eOwner);

		super.ConfirmEditingServer(params, playerID);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void CancelEditingServer() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_TransformingEditorComponent] CancelEditingServer", eOwner);

		super.CancelEditingServer();
	}
}

