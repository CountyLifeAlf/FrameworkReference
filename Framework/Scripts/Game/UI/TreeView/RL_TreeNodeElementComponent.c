//! Element component for a single tree node in the tree view.
//! Extends SCR_ModularButtonComponent to leverage focus/hover/click handling.
class RL_TreeNodeElementComponent : SCR_ModularButtonComponent
{
	// Widget name constants
	[Attribute("NodeText")]
	protected string m_sTextWidgetName;
	
	[Attribute("ExpandIndicator")]
	protected string m_sExpandIndicatorName;
	
	[Attribute("IndentSpacer")]
	protected string m_sIndentSpacerName;
	
	[Attribute("NodeIcon")]
	protected string m_sIconWidgetName;
	
	[Attribute("Background")]
	protected string m_sBackgroundWidgetName;
	
	[Attribute("BuyPriceText")]
	protected string m_sBuyPriceWidgetName;
	
	[Attribute("SellPriceText")]
	protected string m_sSellPriceWidgetName;
	
	// Indent width per depth level in pixels
	[Attribute("24")]
	protected int m_iIndentWidth;
	
	protected static const ref Color EQUIPPED_TEXT_COLOR = new Color(0.0, 0.85, 1.0, 0.9);
	protected static const ref Color IN_CART_TEXT_COLOR = new Color(0.78, 0.93, 1.0, 0.9);
	protected static const ref Color DEFAULT_TEXT_COLOR = new Color(1.0, 1.0, 1.0, 0.85);
	protected static const ref Color DISABLED_TEXT_COLOR = new Color(0.5, 0.5, 0.5, 0.5);
	
	protected static const ref Color ACCENT_EQUIPPED = new Color(0.0, 0.85, 1.0, 1.0);
	protected static const ref Color ACCENT_IN_CART = new Color(0.45, 0.4, 0.85, 1.0);
	protected static const ref Color BADGE_EQUIPPED = new Color(0.0, 0.85, 1.0, 1.0);
	protected static const ref Color BADGE_IN_CART = new Color(0.55, 0.5, 0.92, 1.0);
	
	// Widget references
	protected TextWidget m_wText;
	protected ImageWidget m_wExpandIndicator;
	protected Widget m_wExpandIndicatorSize;
	protected Widget m_wIndentSpacer;
	protected ImageWidget m_wIcon;
	protected Widget m_wIconSize;
	protected Widget m_wBackground;
	protected TextWidget m_wBuyPriceText;
	protected TextWidget m_wSellPriceText;
	protected Widget m_wBuyPriceSize;
	protected Widget m_wSellPriceSize;
	protected Widget m_wAccentBarSize;
	protected ImageWidget m_wAccentBar;
	protected TextWidget m_wStatusBadge;
	
	// Node data reference
	protected ref RL_TreeNodeData m_NodeData;
	
	// Current depth level for indentation
	protected int m_iDepth;
	
	// Visual state
	protected bool m_bShowExpandIndicator;
	protected bool m_bIsExpanded;
	
	// Event invokers
	ref ScriptInvoker m_OnNodeClicked = new ScriptInvoker(); // (RL_TreeNodeElementComponent comp, RL_TreeNodeData data)
	ref ScriptInvoker m_OnNodeFocused = new ScriptInvoker(); // (RL_TreeNodeElementComponent comp)
	
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		
		// Find widget references
		m_wText = TextWidget.Cast(w.FindAnyWidget(m_sTextWidgetName));
		m_wExpandIndicator = ImageWidget.Cast(w.FindAnyWidget(m_sExpandIndicatorName));
		m_wExpandIndicatorSize = w.FindAnyWidget("ExpandIndicatorSize");
		m_wIndentSpacer = w.FindAnyWidget(m_sIndentSpacerName);
		m_wIcon = ImageWidget.Cast(w.FindAnyWidget(m_sIconWidgetName));
		m_wIconSize = w.FindAnyWidget("IconSize");
		m_wBackground = w.FindAnyWidget(m_sBackgroundWidgetName);
		m_wBuyPriceText = TextWidget.Cast(w.FindAnyWidget(m_sBuyPriceWidgetName));
		m_wSellPriceText = TextWidget.Cast(w.FindAnyWidget(m_sSellPriceWidgetName));
		m_wBuyPriceSize = w.FindAnyWidget("BuyPriceSize");
		m_wSellPriceSize = w.FindAnyWidget("SellPriceSize");
		m_wAccentBarSize = w.FindAnyWidget("AccentBarSize");
		m_wAccentBar = ImageWidget.Cast(w.FindAnyWidget("AccentBar"));
		m_wStatusBadge = TextWidget.Cast(w.FindAnyWidget("StatusBadge"));
		
		m_bToggledOnlyThroughApi = true;
	}
	
	//! Set the node data for this element
	//! \param nodeData The tree node data to display
	//! \param depth The depth level for indentation (0 = root)
	void SetNodeData(RL_TreeNodeData nodeData, int depth = 0)
	{
		m_NodeData = nodeData;
		m_iDepth = depth;
		
		if (!nodeData)
			return;
		
		// Update label
		if (m_wText)
			m_wText.SetText(nodeData.GetLabel());
		
		// Update icon
		UpdateIcon();
		
		// Update expand indicator
		UpdateExpandIndicator();
		
		// Update indentation
		UpdateIndentation();
		
		UpdateEquippedHighlight();
		UpdateStateIndicators();
		UpdatePriceColumns();
	}
	
	//! Update price column visibility and values from shop item node data
	protected void UpdatePriceColumns()
	{
		RL_ShopItemNodeData itemData = RL_ShopItemNodeData.Cast(m_NodeData.GetData());
		if (!itemData || !itemData.HasPriceData())
		{
			if (m_wBuyPriceSize)
				m_wBuyPriceSize.SetVisible(false);
			if (m_wSellPriceSize)
				m_wSellPriceSize.SetVisible(false);
			return;
		}
		
		string buyPrice = itemData.GetBuyPrice();
		bool hasBuy = !buyPrice.IsEmpty();
		if (m_wBuyPriceSize)
			m_wBuyPriceSize.SetVisible(hasBuy);
		if (m_wBuyPriceText && hasBuy)
			m_wBuyPriceText.SetText(buyPrice);
		
		string sellPrice = itemData.GetSellPrice();
		bool hasSell = !sellPrice.IsEmpty();
		if (m_wSellPriceSize)
			m_wSellPriceSize.SetVisible(hasSell);
		if (m_wSellPriceText && hasSell)
			m_wSellPriceText.SetText(sellPrice);
	}
	
	void UpdateEquippedHighlight()
	{
		if (!m_wText || !m_NodeData)
			return;
		
		RL_ShopItemNodeData itemData = RL_ShopItemNodeData.Cast(m_NodeData.GetData());
		if (itemData)
		{
			if (itemData.IsDisabled())
			{
				m_wText.SetColor(DISABLED_TEXT_COLOR);
				return;
			}
			
			if (itemData.IsInCart())
			{
				m_wText.SetColor(IN_CART_TEXT_COLOR);
				return;
			}
			
			if (itemData.IsEquipped())
			{
				m_wText.SetColor(EQUIPPED_TEXT_COLOR);
				return;
			}
		}
		
		m_wText.SetColor(DEFAULT_TEXT_COLOR);
	}
	
	void UpdateStateIndicators()
	{
		if (!m_NodeData)
		{
			HideStateIndicators();
			return;
		}
		
		RL_ShopItemNodeData itemData = RL_ShopItemNodeData.Cast(m_NodeData.GetData());
		if (!itemData)
		{
			HideStateIndicators();
			return;
		}
		
		if (itemData.IsInCart())
		{
			ShowAccentBar(ACCENT_IN_CART);
			HideStatusBadge();
			return;
		}
		
		if (itemData.IsEquipped())
		{
			ShowAccentBar(ACCENT_EQUIPPED);
			HideStatusBadge();
			return;
		}
		
		HideStateIndicators();
	}
	
	protected void ShowAccentBar(Color color)
	{
		if (m_wAccentBarSize)
			m_wAccentBarSize.SetVisible(true);
		if (m_wAccentBar)
			m_wAccentBar.SetColor(color);
	}
	
	protected void ShowStatusBadge(string text, Color color)
	{
		if (!m_wStatusBadge)
			return;
		m_wStatusBadge.SetVisible(true);
		m_wStatusBadge.SetText(text);
		m_wStatusBadge.SetColor(color);
	}
	
	protected void HideStatusBadge()
	{
		if (m_wStatusBadge)
			m_wStatusBadge.SetVisible(false);
	}
	
	protected void HideStateIndicators()
	{
		if (m_wAccentBarSize)
			m_wAccentBarSize.SetVisible(false);
		HideStatusBadge();
	}
	
	//! Check if this node is disabled
	bool IsDisabled()
	{
		if (!m_NodeData)
			return false;
		
		RL_ShopItemNodeData itemData = RL_ShopItemNodeData.Cast(m_NodeData.GetData());
		return itemData && itemData.IsDisabled();
	}
	
	//! Get the node data
	//! \return The tree node data
	RL_TreeNodeData GetNodeData()
	{
		return m_NodeData;
	}
	
	//! Update the expand/collapse indicator visibility and state
	void UpdateExpandIndicator()
	{
		if (!m_wExpandIndicator)
			return;
		
		if (!m_NodeData)
		{
			m_wExpandIndicator.SetVisible(false);
			if (m_wExpandIndicatorSize)
				m_wExpandIndicatorSize.SetVisible(false);
			return;
		}
		
		bool hasChildren = m_NodeData.HasChildren();
		m_wExpandIndicator.SetVisible(hasChildren);
		if (m_wExpandIndicatorSize)
			m_wExpandIndicatorSize.SetVisible(hasChildren);
		m_bShowExpandIndicator = hasChildren;
		
		if (hasChildren)
		{
			float rotation = 0;
			if (m_NodeData.IsExpanded())
				rotation = 90;
			
			m_wExpandIndicator.SetRotation(rotation);
			m_bIsExpanded = m_NodeData.IsExpanded();
		}
	}
	
	//! Update the icon widget
	protected void UpdateIcon()
	{
		if (!m_wIcon)
			return;
		
		if (!m_NodeData || !m_NodeData.HasIcon())
		{
			m_wIcon.SetVisible(false);
			if (m_wIconSize)
				m_wIconSize.SetVisible(false);
			return;
		}
		
		m_wIcon.SetVisible(true);
		if (m_wIconSize)
			m_wIconSize.SetVisible(true);
		m_wIcon.LoadImageFromSet(0, m_NodeData.GetIconImageset(), m_NodeData.GetIconName());
	}
	
	//! Update the indentation based on node depth
	protected void UpdateIndentation()
	{
		if (!m_wIndentSpacer)
			return;
		
		// Calculate indent width based on depth
		int indentPixels = m_iDepth * m_iIndentWidth;
		
		// Set the spacer width
		SizeLayoutWidget sizeLayout = SizeLayoutWidget.Cast(m_wIndentSpacer);
		if (sizeLayout)
		{
			sizeLayout.EnableWidthOverride(true);
			sizeLayout.SetWidthOverride(indentPixels);
		}
	}
	
	//! Set the expanded visual state
	//! \param expanded True if node is expanded
	void SetExpandedVisual(bool expanded)
	{
		m_bIsExpanded = expanded;
		
		if (m_wExpandIndicator && m_bShowExpandIndicator)
		{
			float rotation = 0;
			if (expanded)
				rotation = 90;
			
			m_wExpandIndicator.SetRotation(rotation);
		}
		
		if (m_NodeData)
			m_NodeData.SetExpanded(expanded);
	}
	
	//! Check if this element has children (is expandable)
	//! \return True if node has children
	bool HasChildren()
	{
		return m_NodeData && m_NodeData.HasChildren();
	}
	
	//! Check if this element is currently expanded
	//! \return True if expanded
	bool IsExpanded()
	{
		return m_bIsExpanded;
	}
	
	//! Set the label text directly
	//! \param text The text to display
	void SetText(string text)
	{
		if (m_wText)
			m_wText.SetText(text);
	}
	
	//! Set buy price text and show the column
	//! \param price The formatted price string to display
	void SetBuyPrice(string price)
	{
		if (m_wBuyPriceText)
			m_wBuyPriceText.SetText(price);
		
		if (m_wBuyPriceSize)
			m_wBuyPriceSize.SetVisible(!price.IsEmpty());
	}
	
	//! Set sell price text and show the column
	//! \param price The formatted price string to display
	void SetSellPrice(string price)
	{
		if (m_wSellPriceText)
			m_wSellPriceText.SetText(price);
		
		if (m_wSellPriceSize)
			m_wSellPriceSize.SetVisible(!price.IsEmpty());
	}
	
	//! Show or hide price columns (for shops that display prices in columns)
	//! \param show True to show price columns
	void ShowPriceColumns(bool show)
	{
		if (m_wBuyPriceSize)
			m_wBuyPriceSize.SetVisible(show);
		
		if (m_wSellPriceSize)
			m_wSellPriceSize.SetVisible(show);
	}
	
	//! Set icon from imageset
	//! \param imageset Path to imageset resource
	//! \param iconName Name of the icon in the imageset
	void SetIcon(ResourceName imageset, string iconName)
	{
		if (!m_wIcon)
			return;
		
		if (imageset.IsEmpty() || iconName.IsEmpty())
		{
			m_wIcon.SetVisible(false);
			if (m_wIconSize)
				m_wIconSize.SetVisible(false);
			return;
		}
		
		m_wIcon.SetVisible(true);
		if (m_wIconSize)
			m_wIconSize.SetVisible(true);
		m_wIcon.LoadImageFromSet(0, imageset, iconName);
	}
	
	//! Override to handle click events
	override bool OnClick(Widget w, int x, int y, int button)
	{
		// Block clicks on disabled nodes
		if (IsDisabled())
			return false;
		
		bool result = super.OnClick(w, x, y, button);
		
		// Invoke our custom node clicked event
		if (m_OnNodeClicked) m_OnNodeClicked.Invoke(this, m_NodeData);
		
		return result;
	}
	
	//! Override to handle focus gained
	override bool OnFocus(Widget w, int x, int y)
	{
		bool result = super.OnFocus(w, x, y);
		
		if (m_OnNodeFocused) m_OnNodeFocused.Invoke(this);
		
		return result;
	}
}
