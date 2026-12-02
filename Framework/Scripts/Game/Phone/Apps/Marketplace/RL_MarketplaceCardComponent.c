//! One Market-Bait ad card. A focusable button: the D-pad moves between cards, A (or a click) texts the seller, and on
//! the player's own free-text post it selects the card for Delete. Outline in the category colour, brighter on focus.
//! Cards are reused, so SetAd always sets every field.
class RL_MarketplaceCardComponent : ScriptedWidgetComponent
{
	protected Widget m_wRoot;
	protected ImageWidget m_wIconBg;
	protected ImageWidget m_wIconGlyph;
	protected TextWidget m_wTitle;
	protected TextWidget m_wPrice;
	protected TextWidget m_wItem;
	protected TextWidget m_wLocation;
	protected TextWidget m_wDescription;
	protected TextWidget m_wPhone;
	protected ImageWidget m_wPillBg;
	protected TextWidget m_wPillText;

	protected RL_MarketplaceWidget m_App;
	protected int m_iCategory;
	protected bool m_bPost;
	protected bool m_bOwn;
	protected string m_sKey;
	protected string m_sTitle;
	protected string m_sSellerId;
	protected bool m_bHighlighted;

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wIconBg = ImageWidget.Cast(w.FindAnyWidget("iconBg"));
		m_wIconGlyph = ImageWidget.Cast(w.FindAnyWidget("iconGlyph"));
		m_wTitle = TextWidget.Cast(w.FindAnyWidget("titleText"));
		m_wPrice = TextWidget.Cast(w.FindAnyWidget("priceText"));
		m_wItem = TextWidget.Cast(w.FindAnyWidget("itemText"));
		m_wLocation = TextWidget.Cast(w.FindAnyWidget("locationText"));
		m_wDescription = TextWidget.Cast(w.FindAnyWidget("descriptionText"));
		m_wPhone = TextWidget.Cast(w.FindAnyWidget("phoneText"));
		m_wPillBg = ImageWidget.Cast(w.FindAnyWidget("pillBg"));
		m_wPillText = TextWidget.Cast(w.FindAnyWidget("pillText"));
		RL_MarketplaceVisuals.InitFrame(w, false);
		RL_MarketplaceVisuals.ApplyTexture(m_wPillBg, RL_MarketplaceVisuals.ICON_BG);

		// Player-written text must not be treated as localization keys
		SetNoLocalization(m_wTitle);
		SetNoLocalization(m_wItem);
		SetNoLocalization(m_wLocation);
		SetNoLocalization(m_wDescription);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		m_App = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetNoLocalization(TextWidget w)
	{
		if (w) w.SetFlags(WidgetFlags.NO_LOCALIZATION);
	}

	//------------------------------------------------------------------------------------------------
	//! showCategory: also name the category (the "My posts" list mixes them).
	void SetAd(notnull RL_MarketplaceWidget app, int category, int price, bool isPost, string key, string title, string description, string location, string itemName, string sellerId, bool own, bool showCategory)
	{
		m_App = app;
		m_iCategory = category;
		m_bPost = isPost;
		m_bOwn = own;
		m_sKey = key;
		m_sTitle = title;
		m_sSellerId = sellerId;

		Color accent = RL_MarketplaceRules.CategoryColor(category);
		RL_MarketplaceVisuals.SetIcon(m_wIconBg, m_wIconGlyph, category);

		if (m_wTitle) m_wTitle.SetText(title);
		if (m_wPrice)
		{
			m_wPrice.SetText(RL_MarketplaceRules.PriceText(price));
			if (price > 0)
				m_wPrice.SetColor(Color.FromSRGBA(92, 230, 128, 255));
			else
				m_wPrice.SetColor(Color.FromSRGBA(200, 210, 225, 255));
		}

		// Houses and vehicles name the house or model; posts name their category only in the mixed list.
		string item;
		if (!isPost)
			item = itemName;
		if (showCategory)
		{
			if (item.IsEmpty())
				item = RL_MarketplaceRules.CategoryName(category);
			else
				item = RL_MarketplaceRules.CategoryName(category) + "  |  " + item;
		}
		if (m_wItem)
		{
			m_wItem.SetText(item);
			m_wItem.SetColor(accent);
			m_wItem.SetVisible(!item.IsEmpty());
		}
		if (m_wLocation)
		{
			m_wLocation.SetText("Location: " + location);
			m_wLocation.SetVisible(!location.IsEmpty());
		}
		if (m_wDescription)
		{
			m_wDescription.SetText(description);
			m_wDescription.SetVisible(!description.IsEmpty());
		}
		if (m_wPhone) m_wPhone.SetText("Phone: " + sellerId);

		if (m_wPillText)
		{
			if (own)
			{
				m_wPillText.SetText("YOUR POST");
				m_wPillText.SetColor(Color.FromSRGBA(242, 204, 102, 255));
			}
			else
			{
				m_wPillText.SetText("TEXT SELLER");
				m_wPillText.SetColor(Color.FromInt(Color.WHITE));
			}
		}
		if (m_wPillBg)
		{
			if (own)
				m_wPillBg.SetColor(Color.FromSRGBA(64, 54, 18, 255));
			else
				m_wPillBg.SetColor(new Color(accent.R() * 0.55, accent.G() * 0.55, accent.B() * 0.55, 1));
		}

		UpdateLook();
		if (m_wRoot) m_wRoot.SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	bool IsOwnPost()
	{
		return m_bOwn && m_bPost;
	}

	//------------------------------------------------------------------------------------------------
	bool IsOwn()
	{
		return m_bOwn;
	}

	//------------------------------------------------------------------------------------------------
	string GetKey()
	{
		return m_sKey;
	}

	//------------------------------------------------------------------------------------------------
	string GetTitle()
	{
		return m_sTitle;
	}

	//------------------------------------------------------------------------------------------------
	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLook()
	{
		if (m_wRoot) RL_MarketplaceVisuals.SetFrameColor(m_wRoot, RL_MarketplaceRules.CategoryColor(m_iCategory), m_bHighlighted);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (button != 0 || !m_App) return false;
		m_App.OnCardActivated(this);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnFocus(Widget w, int x, int y)
	{
		m_bHighlighted = true;
		UpdateLook();
		if (m_App) m_App.OnCardFocused(this);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnFocusLost(Widget w, int x, int y)
	{
		m_bHighlighted = false;
		UpdateLook();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		m_bHighlighted = true;
		UpdateLook();
		if (m_App) m_App.OnCardFocused(this);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (GetGame().GetWorkspace().GetFocusedWidget() == m_wRoot) return false;
		m_bHighlighted = false;
		UpdateLook();
		return false;
	}
}
