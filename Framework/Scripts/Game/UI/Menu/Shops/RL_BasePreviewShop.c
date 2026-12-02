class RL_BasePreviewShop : ChimeraMenuBase {
	protected RplId m_entityRplId;
	protected SCR_ChimeraCharacter m_character;
	protected RL_VehicleSystemComponent m_spawnComponent;

	protected Widget m_wRoot;
	protected TextWidget m_wShopTitle;
	protected SCR_ListBoxComponent m_shopListBox;
	protected int m_selectedCategory = 1;
	protected SCR_InputButtonComponent m_buyButton;

	protected RL_PreviewComponent m_previewManager;
	// False when the shop drives the preview camera itself (RL_ShopMenuBase shops).
	protected bool m_bPreviewBuiltInInput = true;
	protected IEntity m_previewEntity;

	protected int m_iShopId = 0;
	protected ref array<ref RL_BaseShopItem> m_shopData;
	protected ref array<ref RL_BaseShopItem> m_filteredShopData;
	protected ref array<int> m_aFilteredCategories;

	override void OnMenuOpen() { 
		super.OnMenuOpen();

		RL_Hud.SetFullscreenMenuOpen(true);
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		m_wRoot = GetRootWidget();
		m_wShopTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("shopTitle"));
		m_previewManager = RL_PreviewComponent.Cast(m_wRoot.FindAnyWidget("ItemPreviewContainer").FindHandler(RL_PreviewComponent));

		m_buyButton = RL_CoolButtonComponent.FindInputButton("PurchaseButtonRoot", m_wRoot);
		if (m_buyButton) m_buyButton.m_OnActivated.Insert(OnPurchase);
		if (m_previewManager) m_previewManager.Initialize(m_character);

		Widget shopListWidget = m_wRoot.FindAnyWidget("shopList");
		if (!shopListWidget) return;
			
		m_shopListBox = SCR_ListBoxComponent.Cast(shopListWidget.FindHandler(SCR_ListBoxComponent));
		if (m_shopListBox) m_shopListBox.m_OnChanged.Insert(OnSelectedItemChanged);
	}
	
	override void OnMenuClose() {
		RL_Hud.SetFullscreenMenuOpen(false);

		if (m_previewManager) m_previewManager.DestroyPreview();
		m_previewEntity = null;

		super.OnMenuClose();
	}

	override void OnMenuUpdate(float tDelta) {
		if (m_character && RL_MedicalUtils.IsWaitingForCpr(m_character)) CloseMenu();
		if (!m_previewManager) return;
		m_previewManager.SetCameraMovementEnabled(m_bPreviewBuiltInInput);
		m_previewManager.Update(tDelta);
	}

	protected void OnSelectedItemChanged(SCR_ListBoxComponent listBox, int selectedRow, bool selected) { }
	protected void OnPurchase(SCR_InputButtonComponent btn) { }

	void OnShopLoaded(bool success, string results) {
		Print("OnShopLoaded");
		RL_BaseShopArray castedResults = new RL_BaseShopArray();
		castedResults.ExpandFromRAW(results);
		if (!castedResults || !castedResults.data) return;
		m_shopData = castedResults.data;
		if (m_shopData && m_shopData.Count() > 0) FillShop();
	}

	protected void FillShop() {
		m_filteredShopData = {};
		if (!m_shopListBox || !m_character) return;
		m_shopListBox.Clear();

		// Add shop items to list box
		m_filteredShopData = {};
		m_aFilteredCategories = {};
		foreach (RL_BaseShopItem shopItem : m_shopData) {
			//Print("[RL_BasePreviewShop] FillShop foreach");

			string displayName = RL_ShopUtils.GetEntityDisplayName(shopItem.GetPrefab());
			if (!displayName) continue;
			// Filter catrogory if it exists
			if (m_selectedCategory && m_selectedCategory != shopItem.GetCategory()) continue;
			m_shopListBox.AddItem(displayName);
			m_filteredShopData.Insert(shopItem);
			m_aFilteredCategories.Insert(shopItem.GetCategory());
		}
	}

	void SetEntities(IEntity owner, IEntity player) {
		Print("------SetEntities");
		Print(player);
		m_entityRplId = EPF_NetworkUtils.GetRplId(owner);
		m_character = SCR_ChimeraCharacter.Cast(player);
	}

	void SetShopId(int shopId) { m_iShopId = shopId; }

	void CloseMenu() {
		Print("DEBUDISABLE base shop close");
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		RL_Hud.SetFullscreenMenuOpen(false);
		RL_Utils.CloseMenu(this);
	}
}
