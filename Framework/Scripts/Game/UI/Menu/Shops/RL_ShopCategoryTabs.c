// Shared shop category rows (two staggered rows, a third once two are full), including
// controller navigation. Each menu owns its own instance so resizing and catalogue invalidation are local.
class RL_ShopCategoryTabs
{
	protected static const float CATEGORY_ROW_STAGGER = 24.0;
	protected static const float CATEGORY_TAB_GAP = 4.0;
	protected static const float CATEGORY_ROW_HEIGHT = 36.0;
	// Rows shrink toward this height so a third row still fits the bar.
	protected static const float CATEGORY_MIN_ROW_HEIGHT = 28.0;
	protected static const float CATEGORY_ROW_GAP = 6.0;
	protected static const int CATEGORY_MIN_ROWS = 2;
	protected static const int CATEGORY_MAX_ROWS = 3;
	protected static const int CATEGORY_FONT_SIZE = 14;
	protected static const int CATEGORY_MIN_FONT_SIZE = 10;
	protected float m_fCategoryWidth = -1;
	protected float m_fCategoryHeight = -1;

	void Invalidate()
	{
		m_fCategoryWidth = -1;
		m_fCategoryHeight = -1;
	}

	void Update(Widget container, array<RL_ItemShopTabComponent> tabs)
	{
		if (!container || !container.IsVisibleInHierarchy() || tabs.IsEmpty()) return;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float width, height;
		container.GetScreenSize(width, height);
		width = workspace.DPIUnscale(width);
		height = workspace.DPIUnscale(height);
		if (width <= 0 || height <= 0) return;
		if (Math.AbsFloat(width - m_fCategoryWidth) < 1 && Math.AbsFloat(height - m_fCategoryHeight) < 1) return;

		int maxRows = Math.Floor((height + CATEGORY_ROW_GAP) / (CATEGORY_MIN_ROW_HEIGHT + CATEGORY_ROW_GAP));
		maxRows = Math.ClampInt(maxRows, CATEGORY_MIN_ROWS, CATEGORY_MAX_ROWS);

		array<float> widths = {};
		array<int> rowStarts = {};
		float requiredWidth;
		float padding = 8;
		// Wrap onto another row at the normal label size first. Labels shrink only once every
		// row is full, so names are never abbreviated or hidden behind scrolling.
		MeasureCategoryTabs(tabs, CATEGORY_FONT_SIZE, padding, widths);
		for (int rows = CATEGORY_MIN_ROWS; rows <= maxRows; rows++)
		{
			requiredWidth = SplitCategoryRows(widths, rows, rowStarts);
			if (requiredWidth <= width) break;
		}
		for (int fontSize = CATEGORY_FONT_SIZE - 1; fontSize >= CATEGORY_MIN_FONT_SIZE && requiredWidth > width; fontSize--)
		{
			MeasureCategoryTabs(tabs, fontSize, padding, widths);
			requiredWidth = SplitCategoryRows(widths, maxRows, rowStarts);
		}
		if (requiredWidth > width)
		{
			padding = 4;
			MeasureCategoryTabs(tabs, CATEGORY_MIN_FONT_SIZE, padding, widths);
			requiredWidth = SplitCategoryRows(widths, maxRows, rowStarts);
		}

		int rowCount = rowStarts.Count();
		float rowHeight = Math.Min(CATEGORY_ROW_HEIGHT, (height - (rowCount - 1) * CATEGORY_ROW_GAP) / rowCount);
		float rowScale = rowHeight / CATEGORY_ROW_HEIGHT;
		float startX = Math.Max(0, (width - requiredWidth) * 0.5);
		float x = startX;
		float y = Math.Max(0, (height - rowCount * rowHeight - (rowCount - 1) * CATEGORY_ROW_GAP) * 0.5);
		int row;
		array<float> centers = {};
		foreach (int i, RL_ItemShopTabComponent tab : tabs)
		{
			if (row + 1 < rowCount && i == rowStarts[row + 1])
			{
				row++;
				x = startX + GetRowIndent(row);
				y += rowHeight + CATEGORY_ROW_GAP;
			}
			Widget root = tab.GetRootWidget();
			root.SetName(string.Format("ShopCategory_%1", tab.GetCategoryId()));
			// Vertical padding follows the row height so shorter rows keep the label centred.
			Widget content = root.FindAnyWidget("TabContent");
			if (content) OverlaySlot.SetPadding(content, padding, 6 * rowScale, padding, 8 * rowScale);
			FrameSlot.SetSizeToContent(root, false);
			FrameSlot.SetAnchor(root, 0, 0);
			FrameSlot.SetAlignment(root, 0, 0);
			FrameSlot.SetPos(root, x, y);
			FrameSlot.SetSize(root, widths[i], rowHeight);
			centers.Insert(x + widths[i] * 0.5);
			x += widths[i] + CATEGORY_TAB_GAP;
		}
		SetCategoryNavigation(tabs, rowStarts, centers);
		m_fCategoryWidth = width;
		m_fCategoryHeight = height;
	}

	protected void MeasureCategoryTabs(array<RL_ItemShopTabComponent> tabs, int fontSize, float padding, array<float> widths)
	{
		widths.Clear();
		foreach (RL_ItemShopTabComponent tab : tabs)
		{
			Widget root = tab.GetRootWidget();
			TextWidget label = TextWidget.Cast(root.FindAnyWidget("TabLabel"));
			TextWidget count = TextWidget.Cast(root.FindAnyWidget("TabCount"));
			// The selected category's item count remains in the bottom rail. Keep
			// these tabs name-only so every owned or purchasable category is readable.
			if (count) count.SetVisible(false);
			float labelWidth, textHeight;
			if (label)
			{
				LayoutSlot.SetPadding(label, 0, 0, 0, 0);
				label.SetExactFontSize(fontSize);
				label.Update();
				label.GetTextSize(labelWidth, textHeight);
			}
			// GetTextSize already uses reference-resolution units, like FrameSlot.
			// Include both side paddings and rounding slack.
			widths.Insert(labelWidth + padding * 2 + 4);
		}
	}

	//! Balances the tabs over at most rowCount rows: the narrowest width they still fit in.
	//! Fills rowStarts with the first tab of each row and returns the widest row.
	protected float SplitCategoryRows(array<float> widths, int rowCount, array<int> rowStarts)
	{
		float low, high;
		foreach (float tabWidth : widths)
		{
			low = Math.Max(low, tabWidth);
			high += tabWidth + CATEGORY_TAB_GAP;
		}
		high += CATEGORY_ROW_STAGGER;
		float widestRow;
		for (int step = 0; step < 20; step++)
		{
			float mid = (low + high) * 0.5;
			if (FillCategoryRows(widths, mid, rowStarts, widestRow) <= rowCount) high = mid;
			else low = mid;
		}
		FillCategoryRows(widths, high, rowStarts, widestRow);
		return widestRow;
	}

	//! Wraps the tabs into rows no wider than maxWidth; returns the number of rows used.
	protected int FillCategoryRows(array<float> widths, float maxWidth, array<int> rowStarts, out float widestRow)
	{
		rowStarts.Clear();
		widestRow = 0;
		float rowWidth;
		foreach (int i, float tabWidth : widths)
		{
			if (rowStarts.IsEmpty() || rowWidth + CATEGORY_TAB_GAP + tabWidth > maxWidth)
			{
				rowStarts.Insert(i);
				rowWidth = GetRowIndent(rowStarts.Count() - 1) + tabWidth;
			}
			else rowWidth += CATEGORY_TAB_GAP + tabWidth;
			widestRow = Math.Max(widestRow, rowWidth);
		}
		return rowStarts.Count();
	}

	//! Every other row starts a little to the right, so the rows read as staggered.
	protected float GetRowIndent(int row)
	{
		if (row % 2 == 1) return CATEGORY_ROW_STAGGER;
		return 0;
	}

	protected void SetCategoryNavigation(array<RL_ItemShopTabComponent> tabs, array<int> rowStarts, array<float> centers)
	{
		int count = tabs.Count();
		int rowCount = rowStarts.Count();
		int row;
		foreach (int i, RL_ItemShopTabComponent tab : tabs)
		{
			if (row + 1 < rowCount && i == rowStarts[row + 1]) row++;
			Widget root = tab.GetRootWidget();
			// Reset vertical links when resizing moves a category to another row.
			root.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.ESCAPE);
			root.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.ESCAPE);
			if (i > 0)
				root.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.EXPLICIT, tabs[i - 1].GetRootWidget().GetName());
			if (i + 1 < count)
				root.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.EXPLICIT, tabs[i + 1].GetRootWidget().GetName());
			if (row > 0)
				LinkNearestTab(root, WidgetNavigationDirection.UP, tabs, centers, centers[i], rowStarts[row - 1], rowStarts[row]);
			if (row + 1 < rowCount)
				LinkNearestTab(root, WidgetNavigationDirection.DOWN, tabs, centers, centers[i], rowStarts[row + 1], GetRowEnd(rowStarts, row + 1, count));
		}
	}

	//! Points the given direction at the tab in [start, end) whose centre is closest to center.
	protected void LinkNearestTab(Widget root, WidgetNavigationDirection direction, array<RL_ItemShopTabComponent> tabs, array<float> centers, float center, int start, int end)
	{
		int nearest = start;
		float distance = float.MAX;
		for (int j = start; j < end; j++)
		{
			float candidate = Math.AbsFloat(center - centers[j]);
			if (candidate < distance)
			{
				distance = candidate;
				nearest = j;
			}
		}
		root.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, tabs[nearest].GetRootWidget().GetName());
	}

	protected int GetRowEnd(array<int> rowStarts, int row, int count)
	{
		if (row + 1 < rowStarts.Count()) return rowStarts[row + 1];
		return count;
	}

}
