//! Market-Bait textures (Tools/UILayouts/marketplace_theme.py) and the frame look shared by tiles and cards:
//! a dark fill in three slices and a white outline in three slices tinted with the category colour, brighter when focused.
class RL_MarketplaceVisuals
{
	static const ResourceName CARD_FILL_TOP = "{466DA5FDE6EA7158}UI/Textures/Phone/Marketplace/card_fill_top.edds";
	static const ResourceName CARD_FILL_MID = "{EBE366E41D772DA3}UI/Textures/Phone/Marketplace/card_fill_mid.edds";
	static const ResourceName CARD_FILL_BOT = "{5E02BD9D3687B3E7}UI/Textures/Phone/Marketplace/card_fill_bot.edds";
	static const ResourceName CARD_LINE_TOP = "{F510884ABB2C7D24}UI/Textures/Phone/Marketplace/card_line_top.edds";
	static const ResourceName CARD_LINE_MID = "{589E4B5340B121DF}UI/Textures/Phone/Marketplace/card_line_mid.edds";
	static const ResourceName CARD_LINE_BOT = "{ED7F902A6B41BF9B}UI/Textures/Phone/Marketplace/card_line_bot.edds";
	static const ResourceName TILE_FILL_TOP = "{4881876A1D0254B4}UI/Textures/Phone/Marketplace/tile_fill_top.edds";
	static const ResourceName TILE_FILL_MID = "{E50F4473E69F084F}UI/Textures/Phone/Marketplace/tile_fill_mid.edds";
	static const ResourceName TILE_FILL_BOT = "{50EE9F0ACD6F960B}UI/Textures/Phone/Marketplace/tile_fill_bot.edds";
	static const ResourceName TILE_LINE_TOP = "{FBFCAADD40C458C8}UI/Textures/Phone/Marketplace/tile_line_top.edds";
	static const ResourceName TILE_LINE_MID = "{567269C4BB590433}UI/Textures/Phone/Marketplace/tile_line_mid.edds";
	static const ResourceName TILE_LINE_BOT = "{E393B2BD90A99A77}UI/Textures/Phone/Marketplace/tile_line_bot.edds";
	static const ResourceName ICON_BG = "{9E7999AC64BF8715}UI/Textures/Phone/Marketplace/icon_bg.edds";

	//! Outline brightness when not focused.
	protected static const float LINE_IDLE = 0.6;

	//------------------------------------------------------------------------------------------------
	static void ApplyTexture(ImageWidget image, ResourceName texture)
	{
		if (!image) return;
		if (!image.LoadImageTexture(0, texture))
			Print("[RL_MarketplaceVisuals] Texture did not load: " + texture, LogLevel.WARNING);
		image.SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	//! Loads the fill and line slices named fillTop/fillMid/fillBot and lineTop/lineMid/lineBot under root.
	static void InitFrame(notnull Widget root, bool tile)
	{
		ResourceName fillTop = CARD_FILL_TOP;
		ResourceName fillMid = CARD_FILL_MID;
		ResourceName fillBot = CARD_FILL_BOT;
		ResourceName lineTop = CARD_LINE_TOP;
		ResourceName lineMid = CARD_LINE_MID;
		ResourceName lineBot = CARD_LINE_BOT;
		if (tile)
		{
			fillTop = TILE_FILL_TOP;
			fillMid = TILE_FILL_MID;
			fillBot = TILE_FILL_BOT;
			lineTop = TILE_LINE_TOP;
			lineMid = TILE_LINE_MID;
			lineBot = TILE_LINE_BOT;
		}
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("fillTop")), fillTop);
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("fillMid")), fillMid);
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("fillBot")), fillBot);
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("lineTop")), lineTop);
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("lineMid")), lineMid);
		ApplyTexture(ImageWidget.Cast(root.FindAnyWidget("lineBot")), lineBot);
	}

	//------------------------------------------------------------------------------------------------
	//! Tints the outline slices; full colour when highlighted.
	static void SetFrameColor(notnull Widget root, Color color, bool highlighted)
	{
		Color c = new Color(color.R(), color.G(), color.B(), color.A());
		if (!highlighted) c = new Color(color.R() * LINE_IDLE, color.G() * LINE_IDLE, color.B() * LINE_IDLE, color.A());
		SetColor(root.FindAnyWidget("lineTop"), c);
		SetColor(root.FindAnyWidget("lineMid"), c);
		SetColor(root.FindAnyWidget("lineBot"), c);
	}

	//------------------------------------------------------------------------------------------------
	//! The category icon: tinted rounded square (iconBg) with the white glyph (iconGlyph) on top.
	static void SetIcon(ImageWidget iconBg, ImageWidget iconGlyph, int category)
	{
		ApplyTexture(iconBg, ICON_BG);
		if (iconBg) iconBg.SetColor(RL_MarketplaceRules.CategoryColor(category));
		ApplyTexture(iconGlyph, RL_MarketplaceRules.CategoryGlyph(category));
		if (iconGlyph) iconGlyph.SetColor(Color.FromInt(Color.WHITE));
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetColor(Widget w, Color color)
	{
		if (w) w.SetColor(color);
	}

	//------------------------------------------------------------------------------------------------
	//! Explicit D-pad navigation for focusable widgets laid out in a grid (columns = 1 for a list); every edge stops.
	//! Automatic navigation inside the phone can move focus out of the app (RL_TextListBoxComponent links its rows the
	//! same way). namePrefix renames the widgets so the names are unique; empty keeps their own (already unique) names.
	static void LinkGrid(notnull array<Widget> widgets, int columns, string namePrefix)
	{
		int count = widgets.Count();
		if (columns < 1) columns = 1;
		if (!namePrefix.IsEmpty())
		{
			for (int i = 0; i < count; i++)
			{
				if (widgets[i]) widgets[i].SetName(namePrefix + i);
			}
		}

		int lastRow = (count - 1) / columns;
		for (int i = 0; i < count; i++)
		{
			Widget w = widgets[i];
			if (!w) continue;

			int column = i % columns;
			int row = i / columns;
			int down = i + columns;
			// A short last row: going down from above it lands on its last widget
			if (down >= count && row < lastRow) down = count - 1;
			int left = -1;
			if (column > 0) left = i - 1;
			int right = -1;
			if (column < columns - 1) right = i + 1;

			Link(w, WidgetNavigationDirection.UP, widgets, i - columns);
			Link(w, WidgetNavigationDirection.DOWN, widgets, down);
			Link(w, WidgetNavigationDirection.LEFT, widgets, left);
			Link(w, WidgetNavigationDirection.RIGHT, widgets, right);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Link(notnull Widget w, WidgetNavigationDirection direction, notnull array<Widget> widgets, int target)
	{
		if (target >= 0 && target < widgets.Count() && widgets[target])
			w.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, widgets[target].GetName());
		else
			w.SetNavigation(direction, WidgetNavigationRuleType.STOP, "");
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps child visible inside scroll, moving it as little as possible.
	static void ScrollIntoView(ScrollLayoutWidget scroll, Widget child)
	{
		if (!scroll || !child) return;

		float viewX, viewY, viewW, viewH;
		scroll.GetScreenPos(viewX, viewY);
		scroll.GetScreenSize(viewW, viewH);
		float childX, childY, childW, childH;
		child.GetScreenPos(childX, childY);
		child.GetScreenSize(childW, childH);
		float sliderX, sliderY;
		scroll.GetSliderPosPixels(sliderX, sliderY);

		if (childY < viewY)
			sliderY -= viewY - childY;
		else if (childY + childH > viewY + viewH)
			sliderY += childY + childH - viewY - viewH;
		else
			return;
		scroll.SetSliderPosPixels(0, sliderY);
	}
}
