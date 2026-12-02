enum RL_PreviewDisplayMode {
	CHARACTER_VIEW,
	ITEM_VIEW
}

class RL_PreviewComponent : ScriptedWidgetComponent {
	
	// UI Constants
	private const string PREVIEW_WORLD_PREFAB = "{DB4D5D3418488473}Prefabs/Preview/RL_PreviewWorld.et";
	private const string RENDER_TARGET_WIDGET_NAME = "ItemPreview";
	
	// Camera Configuration
	private const float CAMERA_FAR_PLANE = 200.0;
	private const float CAMERA_NEAR_PLANE = 0.005;
	private const float CAMERA_FOV = 38.0;
	private const float CAMERA_MOVE_THRESHOLD = 0.03;
	private const float CAMERA_SENSITIVITY = 0.01;
	private const float GAMEPAD_SENSITIVITY = 5.0;
	
	// Camera Limits
	private const float MIN_PITCH_ANGLE = -60.0;
	private const float MAX_PITCH_ANGLE = 45.0;
	private const float MOVEMENT_THRESHOLD = 0.05;
	private const float DISTANCE_THRESHOLD = 0.1;
	
	// Distance Multipliers
	private const float CHARACTER_DISTANCE_MULTIPLIER = 1.5;
	private const float ITEM_DISTANCE_MULTIPLIER = 1.25;
	private const float MIN_ZOOM_FACTOR = 0.45;
	private const float MAX_ZOOM_FACTOR = 2.5;
	private const float ZOOM_DISTANCE_PER_UNIT = 0.04;
	
	// Core Components
	private Widget rootWidget;
	private RenderTargetWidget renderWidget;
	private InputManager inputManager;
	
	// Preview World Management
	private BaseWorld previewWorld;
	private ref SharedItemRef worldReference;
	private int cameraId = -1;
	private GenericEntity previewEntity;
	
	// Item Management
	private InventoryItemComponent targetItemComponent;
	private IEntity sourceEntity;
	
	// Camera State
	private vector targetCameraPosition = vector.One;
	private vector targetLookPosition = vector.Zero;
	private vector currentLookPosition;
	private vector currentCameraMatrix[4];
	private vector cameraDirection;
	private float cameraDistance;
	
	// Entity Measurements
	private vector entityCenter = vector.Zero;
	private float entitySize = 0.0;
	private float defaultDistance = 1.0;
	private int m_iClonedVisualCount;

	// Studio mode (vehicle shop): custom environment, lit entities, fixed viewing angle.
	private ResourceName m_sEnvironmentPrefab = PREVIEW_WORLD_PREFAB;
	private bool m_bLitEntities;
	private bool m_bUseViewDirection;
	private vector m_vViewDirection;
	private float m_fDistanceMultiplier = ITEM_DISTANCE_MULTIPLIER;
	// Studio key light: the environment's sun, re-aimed from high above the camera side
	// every frame so the visible faces stay evenly lit as the camera orbits.
	private const float STUDIO_LIGHT_ELEVATION = 80.0;	// nearly straight over the vehicle
	private GenericWorldLightEntity m_StudioLight;
	
	// Control State
	private RL_PreviewDisplayMode displayMode;
	private bool isFocused = false;
	private bool canMoveCamera = true;
	private bool allowCameraTargetChange = true;
	private bool disableAutoFocus = false;
	
	// Input Tracking
	private int previousMouseX;
	private int previousMouseY;

	// Initialization & Setup
	
	override protected void HandlerAttached(Widget w) {
		if (SCR_Global.IsEditMode())
			return;
	
		rootWidget = w;
		renderWidget = RenderTargetWidget.Cast(w.FindAnyWidget(RENDER_TARGET_WIDGET_NAME));
		
		inputManager = GetGame().GetInputManager();
		if (!inputManager) {
			Print("RL_PreviewComponent: Failed to get InputManager", LogLevel.ERROR);
			return;
		}
	}
	
	void Initialize(IEntity characterEntity) {
		// Reserved for future character-specific initialization
	}
	
	// Public Interface
	
	void SetCameraMovementEnabled(bool enabled) {
		canMoveCamera = enabled;
	}
	
	void ConfigurePreview(RL_PreviewDisplayMode mode, IEntity entity, bool resetCamera = true) {
		if (!worldReference)
			CreatePreviewWorld();
		if (!worldReference || !previewWorld)
			return;
		
		sourceEntity = entity;
		
		if (entity) {
			targetItemComponent = RL_Comp<InventoryItemComponent>.Find(entity);
			if (!targetItemComponent) {
				LogError(string.Format("Entity %1 missing InventoryItemComponent", entity));
				return;
			}
		} else {
			targetItemComponent = null;
		}
		
		disableAutoFocus = false;

		if (mode != displayMode) {
			disableAutoFocus = false;
			displayMode = mode;
			resetCamera = true;
		}

		if (!targetItemComponent)
			return;
		
		RefreshPreviewEntity();
		if (!previewEntity)
			return;
		ConfigureCameraTarget(resetCamera);
	}

	void ConfigurePreviewFromWorldEntity(RL_PreviewDisplayMode mode, IEntity entity, bool resetCamera = true) {
		if (!entity)
			return;

		if (!worldReference)
			CreatePreviewWorld();
		if (!worldReference || !previewWorld)
			return;

		if (previewEntity) {
			SCR_EntityHelper.DeleteEntityAndChildren(previewEntity);
			previewEntity = null;
		}

		sourceEntity = null;
		targetItemComponent = null;
		m_iClonedVisualCount = 0;
		previewEntity = CreateVisualCloneTree(entity, null);
		if (!previewEntity || m_iClonedVisualCount == 0) {
			if (previewEntity) {
				SCR_EntityHelper.DeleteEntityAndChildren(previewEntity);
				previewEntity = null;
			}
			return;
		}

		sourceEntity = previewEntity;
		PositionAndMeasureEntity();
		OptimizeChildEntities();

		disableAutoFocus = false;
		if (mode != displayMode) {
			displayMode = mode;
			resetCamera = true;
		}

		ConfigureCameraTarget(resetCamera);
	}

	//! Call before the first ConfigurePreview*: renders in the given environment (e.g. BI's
	//! inventory studio world), keeps scene lighting on the entity, and frames it from a
	//! fixed direction (e.g. above and to the front-side) at size * distanceMultiplier.
	void SetStudioMode(ResourceName environmentPrefab, vector viewDirection, float distanceMultiplier) {
		if (!environmentPrefab.IsEmpty())
			m_sEnvironmentPrefab = environmentPrefab;
		m_bLitEntities = true;
		m_bUseViewDirection = true;
		m_vViewDirection = viewDirection.Normalized();
		m_fDistanceMultiplier = distanceMultiplier;
	}

	//! External orbit input in degrees (used when the shop drives the camera itself).
	void Orbit(float yawDegrees, float pitchDegrees) {
		if (!previewWorld || (yawDegrees == 0 && pitchDegrees == 0))
			return;
		disableAutoFocus = true;
		RotateCamera(yawDegrees * Math.DEG2RAD / CAMERA_SENSITIVITY, pitchDegrees * Math.DEG2RAD / CAMERA_SENSITIVITY);
	}

	//! External zoom input; positive moves the camera away. Clamped around the auto-fit distance.
	void Zoom(float amount) {
		if (!previewWorld || amount == 0 || entitySize <= 0)
			return;
		cameraDistance = Math.Clamp(cameraDistance + amount * ZOOM_DISTANCE_PER_UNIT * entitySize, entitySize * MIN_ZOOM_FACTOR, entitySize * MAX_ZOOM_FACTOR);
	}

	void SetPreviewVisible(bool visible) {
		if (renderWidget)
			renderWidget.SetVisible(visible);
	}

	void SetCameraPosition(vector position) {
		if (allowCameraTargetChange)
			targetCameraPosition = position;
	}
	
	GenericEntity GetPreviewEntity() {
		return previewEntity;
	}
	
	void ConfigurePreviewFromPrefab(RL_PreviewDisplayMode mode, ResourceName prefab, bool resetCamera = true) {
		if (!worldReference)
			CreatePreviewWorld();
		if (!worldReference || !previewWorld)
			return;
		
		if (previewEntity) {
			SCR_EntityHelper.DeleteEntityAndChildren(previewEntity);
			previewEntity = null;
			sourceEntity = null;
			targetItemComponent = null;
		}
		
		Resource loadedResource = Resource.Load(prefab);
		if (!loadedResource || !loadedResource.IsValid())
			return;
		
		previewEntity = GenericEntity.Cast(GetGame().SpawnEntityPrefabLocal(loadedResource, previewWorld));
		if (!previewEntity)
			return;
		
		sourceEntity = previewEntity;
		
		DestroyEntityPhysics(previewEntity);
		OptimizeEntityForPreview(previewEntity);
		PositionAndMeasureEntity();
		OptimizeChildEntities();
		
		disableAutoFocus = false;
		if (mode != displayMode) {
			displayMode = mode;
			resetCamera = true;
		}
		
		ConfigureCameraTarget(resetCamera);
	}
	
	private void DestroyEntityPhysics(IEntity entity) {
		if (!entity) return;
		
		IEntity child = entity.GetChildren();
		while (child) {
			Physics childPhys = child.GetPhysics();
			if (childPhys)
				childPhys.Destroy();
			child = child.GetSibling();
		}
		
		Physics phys = entity.GetPhysics();
		if (phys)
			phys.Destroy();
	}
	
	// Preview World Management
	
	private void CreatePreviewWorld() {
		DestroyPreview();
		
		worldReference = BaseWorld.CreateWorld("PreviewWorld", "PreviewWorld");
		if (!worldReference) {
			previewWorld = null;
			cameraId = -1;
			return;
		}
		
		previewWorld = worldReference.GetRef();
		if (!previewWorld) {
			worldReference = null;
			cameraId = -1;
			return;
		}
		
		cameraId = 0;
		
		SetupCamera();
		CreateWorldEnvironment();
		
		if (renderWidget) {
			renderWidget.SetWorld(previewWorld, cameraId);
			renderWidget.SetClearColor(true, 0x00000000);
			renderWidget.SetBlendMode(RenderTargetWidgetBlendMode.ALPHA_BLEND);
		}
	}
	
	private void SetupCamera() {
		previewWorld.SetCameraType(cameraId, CameraType.PERSPECTIVE);
		previewWorld.SetCameraFarPlane(cameraId, CAMERA_FAR_PLANE);
		previewWorld.SetCameraNearPlane(cameraId, CAMERA_NEAR_PLANE);
		previewWorld.SetCameraVerticalFOV(cameraId, CAMERA_FOV);
		
		vector cameraMatrix[4];
		cameraMatrix[3] = targetCameraPosition;
		SCR_Math3D.LookAt(targetCameraPosition, targetLookPosition, vector.Up, cameraMatrix);
		
		previewWorld.SetCameraEx(cameraId, cameraMatrix);
	}
	
	private void CreateWorldEnvironment() {
		Resource worldResource = Resource.Load(m_sEnvironmentPrefab);
		if (!worldResource.IsValid())
			return;
		IEntity environment = GetGame().SpawnEntityPrefabLocal(worldResource, previewWorld);
		if (m_bUseViewDirection)
			m_StudioLight = FindWorldLight(environment);
	}

	private GenericWorldLightEntity FindWorldLight(IEntity entity) {
		if (!entity)
			return null;
		GenericWorldLightEntity light = GenericWorldLightEntity.Cast(entity);
		if (light)
			return light;
		IEntity child = entity.GetChildren();
		while (child) {
			light = FindWorldLight(child);
			if (light)
				return light;
			child = child.GetSibling();
		}
		return null;
	}

	//! Points the sun from above the camera's side (the light entity's forward faces the source).
	private void UpdateStudioLight() {
		if (!m_StudioLight)
			return;
		vector flat = Vector(cameraDirection[0], 0, cameraDirection[2]);
		if (flat.Length() < 0.01)
			flat = vector.Forward;
		flat.Normalize();
		float elevation = STUDIO_LIGHT_ELEVATION * Math.DEG2RAD;
		vector toLight = (flat * Math.Cos(elevation)) + (vector.Up * Math.Sin(elevation));
		toLight.Normalize();

		vector mat[4];
		m_StudioLight.GetTransform(mat);
		vector origin = mat[3];
		Math3D.DirectionAndUpMatrix(toLight, vector.Up, mat);
		mat[3] = origin;
		m_StudioLight.SetTransform(mat);
	}
	
	void DestroyPreview() {
		Print("[DeleteDebug] PreviewCompDestroyPreview");
		if (previewEntity) {
			SCR_EntityHelper.DeleteEntityAndChildren(previewEntity);
			previewEntity = null;
		}
		
		sourceEntity = null;
		targetItemComponent = null;
		
		if (renderWidget)
			renderWidget.SetWorld(null, 0);
		
		cameraId = -1;
		m_StudioLight = null;
		previewWorld = null;
		worldReference = null;
	}
	
	// Entity Management
	
	private void RefreshPreviewEntity() {
		Print("[DeleteDebug] PreviewCompRefreshPreviewEntity");
		if (previewEntity) {
			SCR_EntityHelper.DeleteEntityAndChildren(previewEntity);
			previewEntity = null;
		}
		
		if (!targetItemComponent || !previewWorld)
			return;

		previewEntity = GenericEntity.Cast(targetItemComponent.CreatePreviewEntity(previewWorld, cameraId));
		if (!previewEntity)
			return;
		
		OptimizeEntityForPreview(previewEntity);
		PositionAndMeasureEntity();
		OptimizeChildEntities();
	}

	private GenericEntity CreateVisualCloneTree(IEntity source, IEntity parent) {
		if (!source || !previewWorld)
			return null;

		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		source.GetWorldTransform(spawnParams.Transform);

		GenericEntity clone = GenericEntity.Cast(GetGame().SpawnEntity(GenericEntity, previewWorld, spawnParams));
		if (!clone)
			return null;

		VObject visualObject = source.GetVObject();
		if (visualObject) {
			clone.SetObject(visualObject, "");
			OptimizeEntityForPreview(clone);
			m_iClonedVisualCount++;
		}

		if (parent)
			parent.AddChild(clone, -1, EAddChildFlags.AUTO_TRANSFORM);

		IEntity child = source.GetChildren();
		while (child) {
			CreateVisualCloneTree(child, clone);
			child = child.GetSibling();
		}

		return clone;
	}
	
	private void PositionAndMeasureEntity() {
		if (!previewEntity)
			return;
		
		previewEntity.SetOrigin(vector.Up);
		previewEntity.Update();

		vector minBounds, maxBounds;
		previewEntity.GetWorldBounds(minBounds, maxBounds);

		entityCenter = vector.Lerp(minBounds, maxBounds, 0.5);
		defaultDistance = vector.Distance(minBounds, maxBounds);
		entitySize = defaultDistance;
	}
	
	private void OptimizeChildEntities() {
		if (!previewEntity)
			return;
		
		IEntity child = previewEntity.GetChildren();
		while (child) {
			IEntity next = child.GetSibling();
			OptimizeEntityForPreview(child);
			child = next;
		}
	}
	
	private void OptimizeEntityForPreview(IEntity entity) {
		if (!entity)
			return;
		if (!entity.GetVObject())
			return;
		
		if (m_bLitEntities)
			entity.SetVComponentFlags(VCFlags.NOFILTER);
		else
			entity.SetVComponentFlags(VCFlags.NOFILTER | VCFlags.NOLIGHT);
		entity.SetFixedLOD(0);
	}
	
	// Camera Control
	
	private void ConfigureCameraTarget(bool shouldReset) {
		vector lookPosition, direction;
		float targetDistance = entitySize * CHARACTER_DISTANCE_MULTIPLIER;

		if (!disableAutoFocus && CalculateCameraTargets(sourceEntity, lookPosition, direction, targetDistance)) {
			cameraDirection = direction.Normalized();
			targetLookPosition = lookPosition;
			cameraDistance = targetDistance;
		}
	}
	
	private bool CalculateCameraTargets(IEntity entity, out vector lookPosition, out vector direction, out float distance) {
		if (!entity)
			return false;
			
		lookPosition = entityCenter;
		
		if (SCR_ChimeraCharacter.Cast(entity)) {
			distance = entitySize * CHARACTER_DISTANCE_MULTIPLIER;
			direction = vector.Direction(lookPosition, lookPosition + (vector.Forward + vector.Right));
		} else if (m_bUseViewDirection) {
			distance = entitySize * m_fDistanceMultiplier;
			direction = m_vViewDirection;
		} else {
			distance = entitySize * ITEM_DISTANCE_MULTIPLIER;
			
			// Maintain camera side preference
			if (currentCameraMatrix[3][0] < -0.1)
				direction = vector.Direction(lookPosition, lookPosition - vector.Right);
			else
				direction = vector.Direction(lookPosition, lookPosition + vector.Right);
		}
		
		return true;
	}
	
	private void UpdateCameraPosition(float deltaTime) {
		if (!worldReference || !previewWorld || cameraId < 0)
			return;
		
		previewWorld.GetCamera(cameraId, currentCameraMatrix);
		
		vector targetPosition = targetLookPosition + (cameraDirection * cameraDistance);
		
		// Smooth camera position interpolation
		float positionDistance = vector.Distance(currentCameraMatrix[3], targetPosition);
		if (positionDistance > DISTANCE_THRESHOLD) {
			currentCameraMatrix[3] = currentCameraMatrix[3] + ((targetPosition - currentCameraMatrix[3]));
		}
		
		// Smooth look position interpolation
		float lookDistance = vector.Distance(currentLookPosition, targetLookPosition);
		if (lookDistance > DISTANCE_THRESHOLD) {
			currentLookPosition = currentLookPosition + ((targetLookPosition - currentLookPosition));
		}

		SCR_Math3D.LookAt(currentCameraMatrix[3], currentLookPosition, vector.Up, currentCameraMatrix);
		previewWorld.SetCameraEx(cameraId, currentCameraMatrix);
		UpdateStudioLight();
	}
	
	// Input Handling
	
	private void ProcessCameraInput(float deltaTime) {
		if (!canMoveCamera)
			return;

		bool isMouseAndKeyboard = inputManager.IsUsingMouseAndKeyboard();
		
		if (isMouseAndKeyboard && !isFocused)
			return;
		
		if (isMouseAndKeyboard && !(Debug.GetMouseState(MouseState.LEFT) & Debug.MB_PRESSED_MASK))
			return;
		
		vector movement = GetInputMovement(isMouseAndKeyboard, deltaTime);
		if (movement.Length() == 0)
			return;
		
		disableAutoFocus = true;
		RotateCamera(movement[0], movement[1]);
	}
	
	private vector GetInputMovement(bool isMouseAndKeyboard, float deltaTime) {
		float moveX = 0, moveY = 0;

		if (isMouseAndKeyboard) {
			float currentX = inputManager.GetActionValue("MouseX");
			float currentY = inputManager.GetActionValue("MouseY");
			
			if (previousMouseX != 0 && previousMouseY != 0) {
				moveX = previousMouseX - currentX;
				moveY = previousMouseY - currentY;
			}

			previousMouseX = currentX;
			previousMouseY = currentY;
		} else {
			float stickX = inputManager.GetActionValue("Inventory_InspectPanX");
			float stickY = inputManager.GetActionValue("Inventory_InspectPanY");
			
			if ((Math.AbsFloat(stickX) + Math.AbsFloat(stickY)) < CAMERA_MOVE_THRESHOLD)
				return vector.Zero;

			moveX = stickX * GAMEPAD_SENSITIVITY * deltaTime;
			moveY = stickY * -GAMEPAD_SENSITIVITY * deltaTime;
		}

		return Vector(moveX, moveY, 0);
	}
	
	private void RotateCamera(float inputX, float inputY) {
		if (!previewWorld)
			return;
		
		vector newMatrix[4];
		
		if (((Math.AbsFloat(inputY) + Math.AbsFloat(inputX)) * CAMERA_SENSITIVITY) > MOVEMENT_THRESHOLD)
			allowCameraTargetChange = false;

		newMatrix = currentCameraMatrix;
		newMatrix[3] = targetLookPosition + (cameraDirection * cameraDistance);

		// Horizontal rotation
		SCR_Math3D.RotateAround(newMatrix, targetLookPosition, currentCameraMatrix[1], inputX * CAMERA_SENSITIVITY, newMatrix);
		cameraDirection = vector.Direction(targetLookPosition, newMatrix[3]).Normalized();

		// Vertical rotation with limits
		SCR_Math3D.RotateAround(newMatrix, targetLookPosition, currentCameraMatrix[0], inputY * CAMERA_SENSITIVITY, newMatrix);

		if (!IsValidCameraAngle(newMatrix, inputY))
			return;

		cameraDirection = vector.Direction(targetLookPosition, newMatrix[3]).Normalized();
	}
	
	private bool IsValidCameraAngle(vector matrix[4], float inputY) {
		vector angles = Math3D.MatrixToAngles(matrix);
		
		if (inputY > 0 && angles[1] < MIN_PITCH_ANGLE)
			return false;
		
		if (inputY < 0 && angles[1] > MAX_PITCH_ANGLE)
			return false;
			
		return true;
	}
	
	// Event Handlers
	
	override bool OnFocus(Widget w, int x, int y) {
		isFocused = true;
		return super.OnFocus(w, x, y);
	}
	
	override bool OnFocusLost(Widget w, int x, int y) {
		isFocused = false;
		return super.OnFocusLost(w, x, y);
	}
	
	override bool OnMouseEnter(Widget w, int x, int y) {
		isFocused = true;
		return super.OnMouseEnter(w, x, y);
	}
	
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y) {
		isFocused = false;
		return super.OnMouseLeave(w, enterW, x, y);
	}
	
	// Update Loop
	
	void Update(float deltaTime) {
		if (!worldReference || !previewWorld || cameraId < 0)
			return;
		
		ProcessCameraInput(deltaTime);
		UpdateCameraPosition(deltaTime);
	}
	
	// Utility Methods
	
	private void LogError(string message) {
		Print(string.Format("RL_PreviewComponent: %1", message), LogLevel.ERROR);
	}
}
