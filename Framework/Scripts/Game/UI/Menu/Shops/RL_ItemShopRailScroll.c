// Faster wheel scrolling and a draggable thumb for the item shop's horizontal card
// rail. Registered as a workspace handler (like RL_ItemShopPreviewInput) so it sees
// wheel/drag input over the rail; it never consumes events.
class RL_ItemShopRailScroll : ScriptedWidgetComponent
{
	protected static const float WHEEL_STEP_PX = 320.0;	// screen px per wheel notch (~1.5 cards)
	protected static const float SMOOTHING = 18.0;		// higher = snappier glide to target
	protected static const float MIN_THUMB_PX = 48.0;
	protected static const float TRACK_HIT_PAD_PX = 10.0;

	protected ScrollLayoutWidget m_wScroll;
	protected Widget m_wContent;
	protected Widget m_wTrack;
	protected Widget m_wTrackRoot;
	protected SizeLayoutWidget m_wSpacer;
	protected SizeLayoutWidget m_wThumbSize;
	protected WorkspaceWidget m_wWorkspace;

	protected bool m_bDragging;
	protected float m_fGrabOffsetPx;
	protected float m_fTargetPx = -1;

	void Attach(Widget root)
	{
		if (!root) return;
		m_wScroll = ScrollLayoutWidget.Cast(root.FindAnyWidget("RailScroll"));
		m_wContent = root.FindAnyWidget("RailList");
		m_wTrack = root.FindAnyWidget("RailScrollTrack");
		m_wTrackRoot = root.FindAnyWidget("RailScrollTrackSize");
		m_wSpacer = SizeLayoutWidget.Cast(root.FindAnyWidget("RailScrollSpacer"));
		m_wThumbSize = SizeLayoutWidget.Cast(root.FindAnyWidget("RailScrollThumbSize"));
		m_wWorkspace = GetGame().GetWorkspace();
		if (m_wWorkspace) m_wWorkspace.AddHandler(this);
	}

	void Detach()
	{
		if (m_wWorkspace) m_wWorkspace.RemoveHandler(this);
		m_wWorkspace = null;
		m_wScroll = null;
		m_bDragging = false;
	}

	//! Call when the rail is refilled so a stale glide target doesn't drag it sideways.
	void ResetTarget()
	{
		m_fTargetPx = -1;
		m_bDragging = false;
	}

	protected bool IsOver(Widget w, int x, int y, float pad)
	{
		if (!w || !w.IsVisibleInHierarchy()) return false;
		float posX, posY, sizeX, sizeY;
		w.GetScreenPos(posX, posY);
		w.GetScreenSize(sizeX, sizeY);
		return x >= posX - pad && x <= posX + sizeX + pad && y >= posY - pad && y <= posY + sizeY + pad;
	}

	//! Scrollable distance in screen px (content wider than the viewport).
	protected float GetRangePx()
	{
		if (!m_wScroll || !m_wContent) return 0;
		float viewW, viewH, contentW, contentH;
		m_wScroll.GetScreenSize(viewW, viewH);
		m_wContent.GetScreenSize(contentW, contentH);
		return Math.Max(0, contentW - viewW);
	}

	protected float GetCurrentPx()
	{
		float x, y;
		m_wScroll.GetSliderPos(x, y);
		return x * GetRangePx();
	}

	protected void GetThumbMetrics(out float trackX, out float trackW, out float thumbW)
	{
		float trackY, trackH;
		m_wTrack.GetScreenPos(trackX, trackY);
		m_wTrack.GetScreenSize(trackW, trackH);
		float viewW, viewH, contentW, contentH;
		m_wScroll.GetScreenSize(viewW, viewH);
		m_wContent.GetScreenSize(contentW, contentH);
		thumbW = trackW;
		if (contentW > 0) thumbW = Math.Clamp(trackW * viewW / contentW, MIN_THUMB_PX, trackW);
	}

	override bool OnMouseWheel(Widget w, int x, int y, int wheel)
	{
		if (!m_wScroll || !IsOver(m_wScroll, x, y, 0) && !IsOver(m_wTrack, x, y, TRACK_HIT_PAD_PX)) return false;
		float range = GetRangePx();
		if (range <= 0) return false;
		float from = m_fTargetPx;
		if (from < 0) from = GetCurrentPx();
		// Wheel up scrolls left, like the native behaviour, just much further per notch.
		m_fTargetPx = Math.Clamp(from - wheel * WHEEL_STEP_PX, 0, range);
		return false;
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button != 0 || !m_wScroll || !IsOver(m_wTrack, x, y, TRACK_HIT_PAD_PX) || GetRangePx() <= 0) return false;

		float trackX, trackW, thumbW;
		GetThumbMetrics(trackX, trackW, thumbW);
		float sliderX, sliderY;
		m_wScroll.GetSliderPos(sliderX, sliderY);
		float thumbX = trackX + sliderX * (trackW - thumbW);

		// Grab the thumb where it was clicked; clicking the track centres the thumb there.
		if (x >= thumbX && x <= thumbX + thumbW) m_fGrabOffsetPx = x - thumbX;
		else m_fGrabOffsetPx = thumbW * 0.5;
		m_bDragging = true;
		m_fTargetPx = -1;
		DragTo(x);
		return false;
	}

	override bool OnMouseButtonUp(Widget w, int x, int y, int button)
	{
		if (button == 0) m_bDragging = false;
		return false;
	}

	protected void DragTo(int mouseX)
	{
		float trackX, trackW, thumbW;
		GetThumbMetrics(trackX, trackW, thumbW);
		float travel = trackW - thumbW;
		if (travel <= 0) return;
		float ratio = Math.Clamp((mouseX - m_fGrabOffsetPx - trackX) / travel, 0, 1);
		m_wScroll.SetSliderPos(ratio, 0);
	}

	void Update(float timeSlice)
	{
		if (!m_wScroll || !m_wContent || !m_wTrack) return;

		float range = GetRangePx();
		if (m_wTrackRoot)
		{
			if (range > 0) m_wTrackRoot.SetOpacity(1);
			else m_wTrackRoot.SetOpacity(0);
		}

		if (m_bDragging)
		{
			int mouseX, mouseY;
			WidgetManager.GetMousePos(mouseX, mouseY);
			DragTo(mouseX);
		}
		else if (m_fTargetPx >= 0 && range > 0)
		{
			float current = GetCurrentPx();
			float next = Math.Lerp(current, m_fTargetPx, Math.Clamp(timeSlice * SMOOTHING, 0, 1));
			if (Math.AbsFloat(m_fTargetPx - next) < 1)
			{
				next = m_fTargetPx;
				m_fTargetPx = -1;
			}
			m_wScroll.SetSliderPos(next / range, 0);
		}

		UpdateThumb();
	}

	protected void UpdateThumb()
	{
		if (!m_wSpacer || !m_wThumbSize || !m_wWorkspace) return;
		float trackX, trackW, thumbW;
		GetThumbMetrics(trackX, trackW, thumbW);
		float sliderX, sliderY;
		m_wScroll.GetSliderPos(sliderX, sliderY);
		// Size overrides are in layout units; the metrics above are screen pixels.
		m_wSpacer.SetWidthOverride(m_wWorkspace.DPIUnscale(sliderX * (trackW - thumbW)));
		m_wThumbSize.SetWidthOverride(m_wWorkspace.DPIUnscale(thumbW));
	}
}
