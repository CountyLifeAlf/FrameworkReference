// One item card in the item shop rail: thumbnail, name, price, selection state.
// Presentation only; purchases always go through the owned character RPC.
class RL_ItemShopCardComponent : ScriptedWidgetComponent
{
	protected static const float FADE_SPEED = 10.0;

	protected Widget m_wRoot;
	protected TextWidget m_wName;
	protected TextWidget m_wPrice;
	protected ItemPreviewWidget m_wPreview;
	protected Widget m_wSelectedBar;
	protected Widget m_wHover;
	protected Widget m_wSelectedGlow;
	protected Widget m_wStar;
	protected Widget m_wLock;
	protected Widget m_wLockDim;
	protected Widget m_wDonatorGlow;
	protected Widget m_wGunBanner;
	protected TextWidget m_wGunBannerText;

	protected int m_iIndex = -1;
	protected bool m_bSelected;

	// (RL_ItemShopCardComponent card)
	protected ref ScriptInvoker m_OnActivated;
	// (RL_ItemShopCardComponent card)
	protected ref ScriptInvoker m_OnFocused;

	override void HandlerAttached(Widget w)
	{
		m_wRoot = w;
		m_wName = TextWidget.Cast(w.FindAnyWidget("CardName"));
		m_wPrice = TextWidget.Cast(w.FindAnyWidget("CardPrice"));
		m_wPreview = ItemPreviewWidget.Cast(w.FindAnyWidget("CardPreview"));
		m_wSelectedBar = w.FindAnyWidget("CardSelectedBar");
		m_wHover = w.FindAnyWidget("CardHover");
		m_wSelectedGlow = w.FindAnyWidget("CardSelectedGlow");
		m_wStar = w.FindAnyWidget("CardStar");
		m_wLock = w.FindAnyWidget("CardLock");
		m_wLockDim = w.FindAnyWidget("CardLockDim");
		m_wDonatorGlow = w.FindAnyWidget("CardDonatorGlow");
		m_wGunBanner = w.FindAnyWidget("CardGunBanner");
		m_wGunBannerText = TextWidget.Cast(w.FindAnyWidget("CardGunBannerText"));
		if (m_wHover) m_wHover.SetOpacity(0);
		ApplySelected();
	}

	ScriptInvoker GetOnActivated()
	{
		if (!m_OnActivated) m_OnActivated = new ScriptInvoker();
		return m_OnActivated;
	}

	ScriptInvoker GetOnFocused()
	{
		if (!m_OnFocused) m_OnFocused = new ScriptInvoker();
		return m_OnFocused;
	}

	void SetData(int index, string displayName, string priceText, ResourceName prefab, ItemPreviewManagerEntity previewManager)
	{
		m_iIndex = index;
		if (m_wName) m_wName.SetText(displayName);
		if (m_wPrice) m_wPrice.SetText(priceText);
		if (m_wPreview && previewManager && IsInventoryItem(prefab))
			previewManager.SetPreviewItemFromPrefab(m_wPreview, prefab);
	}

	//! The item preview renderer is for inventory items only; handing it other prefabs (furniture) crashes the client.
	protected static bool IsInventoryItem(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return false;
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return false;
		return SCR_BaseContainerTools.FindComponentSource(resource, InventoryItemComponent) != null;
	}

	//! Donator items get a gold star and glow; items above the player's level also get a lock.
	void SetDonator(bool isDonator, bool locked)
	{
		if (m_wStar) m_wStar.SetVisible(isDonator);
		if (m_wDonatorGlow) m_wDonatorGlow.SetVisible(isDonator);
		if (m_wLock) m_wLock.SetVisible(locked);
		if (m_wLockDim) m_wLockDim.SetVisible(locked);
	}

	//! Strip across the bottom of the thumbnail for gear that fits a gun (e.g. FOR PRIMARY); empty hides it.
	void SetGunBanner(string text)
	{
		if (m_wGunBannerText && !text.IsEmpty()) m_wGunBannerText.SetText(text);
		if (m_wGunBanner) m_wGunBanner.SetVisible(!text.IsEmpty());
	}

	int GetIndex()
	{
		return m_iIndex;
	}

	Widget GetRootWidget()
	{
		return m_wRoot;
	}

	void SetSelected(bool selected)
	{
		m_bSelected = selected;
		ApplySelected();
	}

	protected void ApplySelected()
	{
		if (m_wSelectedBar) m_wSelectedBar.SetVisible(m_bSelected);
		if (m_wSelectedGlow) m_wSelectedGlow.SetVisible(m_bSelected);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_OnActivated) m_OnActivated.Invoke(this);
		return false;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		if (m_OnFocused) m_OnFocused.Invoke(this);
		return false;
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 1.0, FADE_SPEED);
		return false;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (m_wHover) AnimateWidget.Opacity(m_wHover, 0.0, FADE_SPEED);
		return false;
	}

	override void HandlerDeattached(Widget w)
	{
		if (m_wHover) AnimateWidget.StopAllAnimations(m_wHover);
		if (m_OnActivated) m_OnActivated.Clear();
		if (m_OnFocused) m_OnFocused.Clear();
	}
}
