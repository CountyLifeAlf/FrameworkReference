// Rotate/zoom input for the item shop's 3D preview (modelled on BI's
// SCR_InventoryCharacterWidgetHelper). Mouse: drag over the preview to rotate,
// wheel to zoom. Gamepad: right stick rotates; triggers zoom while inspecting.
// Registered as a workspace handler so it sees mouse events even though the
// preview widget ignores the cursor; it never consumes events.
class RL_ItemShopPreviewInput : ScriptedWidgetComponent
{
	protected static const float MOUSE_ROTATE_SENSITIVITY = 0.35;	// degrees per pixel
	protected static const float STICK_ROTATE_SPEED = 140.0;		// degrees per second
	protected static const float WHEEL_ZOOM_STEP = -2.0;			// FOV per wheel notch
	protected static const float TRIGGER_ZOOM_SPEED = 30.0;		// FOV per second
	protected static const float MIN_FOV = 12.0;
	protected static const float MAX_FOV = 60.0;
	protected static const vector ROTATION_LIMIT_MIN = "-45 -180 0";
	protected static const vector ROTATION_LIMIT_MAX = "45 180 0";

	protected Widget m_wArea;
	protected WorkspaceWidget m_wWorkspace;
	protected InputManager m_InputManager;
	protected bool m_bDragging;
	protected int m_iLastMouseX;
	protected int m_iLastMouseY;
	protected float m_fPendingWheel;
	protected float m_fAccumulatedZoom;

	void Attach(Widget area)
	{
		m_wArea = area;
		m_wWorkspace = GetGame().GetWorkspace();
		m_InputManager = GetGame().GetInputManager();
		if (m_wWorkspace) m_wWorkspace.AddHandler(this);
	}

	void Detach()
	{
		if (m_wWorkspace) m_wWorkspace.RemoveHandler(this);
		m_wWorkspace = null;
		m_wArea = null;
		m_bDragging = false;
	}

	protected bool IsOverArea(int x, int y)
	{
		if (!m_wArea || !m_wArea.IsVisible()) return false;
		float posX, posY, sizeX, sizeY;
		m_wArea.GetScreenPos(posX, posY);
		m_wArea.GetScreenSize(sizeX, sizeY);
		return x >= posX && x <= posX + sizeX && y >= posY && y <= posY + sizeY;
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button == 0 && IsOverArea(x, y))
		{
			m_bDragging = true;
			m_iLastMouseX = x;
			m_iLastMouseY = y;
		}
		return false;
	}

	override bool OnMouseButtonUp(Widget w, int x, int y, int button)
	{
		if (button == 0) m_bDragging = false;
		return false;
	}

	override bool OnMouseWheel(Widget w, int x, int y, int wheel)
	{
		if (IsOverArea(x, y)) m_fPendingWheel += wheel;
		return false;
	}

	//! Applies this frame's input to item preview attributes. Returns true if the preview needs refreshing.
	bool Update(float timeSlice, PreviewRenderAttributes attributes, bool inspecting)
	{
		if (!attributes) return false;
		vector rotation;
		float zoom;
		if (!Consume(timeSlice, inspecting, rotation, zoom)) return false;

		if (rotation[0] != 0 || rotation[1] != 0)
			attributes.RotateItemCamera(rotation, ROTATION_LIMIT_MIN, ROTATION_LIMIT_MAX);
		if (zoom != 0)
		{
			attributes.ZoomCamera(zoom, MIN_FOV, MAX_FOV);
			m_fAccumulatedZoom += zoom;
		}
		return true;
	}

	//! This frame's input as a rotation (degrees: pitch, yaw) and zoom (FOV units; positive
	//! zooms out). Used directly by previews that aren't driven by PreviewRenderAttributes.
	bool Consume(float timeSlice, bool inspecting, out vector rotation, out float zoom)
	{
		rotation = vector.Zero;
		zoom = 0;
		if (!m_InputManager) return false;

		if (m_bDragging)
		{
			int mouseX, mouseY;
			WidgetManager.GetMousePos(mouseX, mouseY);
			rotation[1] = (mouseX - m_iLastMouseX) * MOUSE_ROTATE_SENSITIVITY;
			rotation[0] = (mouseY - m_iLastMouseY) * MOUSE_ROTATE_SENSITIVITY;
			m_iLastMouseX = mouseX;
			m_iLastMouseY = mouseY;
		}

		if (!m_InputManager.IsUsingMouseAndKeyboard())
		{
			rotation[1] = rotation[1] + m_InputManager.GetActionValue("MenuScrollHorizontal") * STICK_ROTATE_SPEED * timeSlice;
			rotation[0] = rotation[0] - m_InputManager.GetActionValue("MenuScrollVertical") * STICK_ROTATE_SPEED * timeSlice;
			if (inspecting)
			{
				zoom += m_InputManager.GetActionValue("MenuNavLeft_NoScroll") * TRIGGER_ZOOM_SPEED * timeSlice;
				zoom -= m_InputManager.GetActionValue("MenuNavRight_NoScroll") * TRIGGER_ZOOM_SPEED * timeSlice;
			}
		}

		if (m_fPendingWheel != 0)
		{
			zoom += m_fPendingWheel * WHEEL_ZOOM_STEP;
			m_fPendingWheel = 0;
		}

		return rotation[0] != 0 || rotation[1] != 0 || zoom != 0;
	}

	//! Restores the camera for the next item (rotation and our accumulated zoom).
	void Reset(PreviewRenderAttributes attributes)
	{
		m_bDragging = false;
		m_fPendingWheel = 0;
		if (!attributes) return;
		attributes.ResetDeltaRotation();
		if (m_fAccumulatedZoom != 0) attributes.ZoomCamera(-m_fAccumulatedZoom, MIN_FOV, MAX_FOV);
		m_fAccumulatedZoom = 0;
	}
}
