// Furniture store on the shared shop shell (RL_ShopMenuBase): category tabs, search, card
// rail, studio preview of the real prefab (rotate/zoom, inspect), description and a cash
// checkout of one item at a time; the menu stays open for the next purchase. Presentation
// only: the server derives the buyer and the shop, re-resolves the price (AXEMAN discount
// included) and checks cash and donator level (RpcAsk_PurchaseFurniture).
class RL_FurnitureShopUI : RL_ShopMenuBase
{
	protected static const ref array<string> FURNITURE_CATEGORIES = {
		"Unknown",      // 0
		"Misc",         // 1
		"Furniture",    // 2
		"Decorations",  // 3
		"Appliances",   // 4
		"Outdoor",      // 5
		"Unique"        // 6
	};

	protected static const ResourceName CARD_LAYOUT = "{9675411B6ED75EA6}UI/Layouts/Shops/ItemShop_Card.layout";
	// Same neutral studio as the dealership.
	protected static const ResourceName STUDIO_WORLD = "{B4249C4A648430E4}Prefabs/UI/Shops/RL_VehicleStudioWorld.et";
	protected static const vector STUDIO_VIEW_DIRECTION = "0.72 0.42 0.55";
	protected static const float STUDIO_DISTANCE_MULTIPLIER = 1.1;
	protected static const float ZOOM_INPUT_SCALE = 1.0;
	// Events in {C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp
	protected static const string SOUND_CHECKOUT = "SOUND_SHOP_CHECKOUT";

	protected ItemPreviewManagerEntity m_itemPreviewManager;
	protected TextWidget m_wSelectedBuyValue;
	protected TextWidget m_wSelectedItemDescription;
	protected TextWidget m_wUnitPriceValue;
	protected TextWidget m_wCashValue;
	protected TextWidget m_wAfterValue;

	// Preview prefab overrides from the backend rows, by shop item ID.
	protected ref map<int, ResourceName> m_mPreviewPrefabs = new map<int, ResourceName>();

	override void OnMenuOpen()
	{
		// This shop drives the preview camera itself (shared rotate/zoom input).
		m_bPreviewBuiltInInput = false;
		super.OnMenuOpen();
		if (m_previewManager) m_previewManager.SetStudioMode(STUDIO_WORLD, STUDIO_VIEW_DIRECTION, STUDIO_DISTANCE_MULTIPLIER);

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (world) m_itemPreviewManager = world.GetItemPreviewManager();

		m_wSelectedBuyValue = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedBuyValue"));
		m_wSelectedItemDescription = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedItemDescription"));
		m_wUnitPriceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("unitPriceValue"));
		m_wCashValue = TextWidget.Cast(m_wRoot.FindAnyWidget("bankValue"));
		m_wAfterValue = TextWidget.Cast(m_wRoot.FindAnyWidget("cartTotalValue"));

		ShowSelection(null);
		SetPending(false);
		ApplyLayoutState();
		UpdatePlayerCash();
	}

	// The shared shell builds everything from OnShopLoaded; the legacy list isn't used.
	override void FillShop()
	{
	}

	override protected bool ParseShopData(string results)
	{
		RL_FurnitureShopArray castedResults = new RL_FurnitureShopArray();
		castedResults.ExpandFromRAW(results);
		if (!castedResults.data || castedResults.data.IsEmpty()) return false;

		m_shopData = {};
		m_mPreviewPrefabs.Clear();
		foreach (RL_FurnitureShopItem furniture : castedResults.data)
		{
			if (!furniture) continue;
			m_shopData.Insert(furniture);
			if (!furniture.GetPreviewPrefab().IsEmpty()) m_mPreviewPrefabs.Set(furniture.GetId(), furniture.GetPreviewPrefab());
		}
		return !m_shopData.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	// Shop hooks
	//------------------------------------------------------------------------------------------------
	override protected ResourceName GetCardLayout()
	{
		return CARD_LAYOUT;
	}

	override protected ItemPreviewManagerEntity GetCardPreviewManager()
	{
		return m_itemPreviewManager;
	}

	override protected bool RequiresCash()
	{
		return true;
	}

	override protected string GetShopTitle()
	{
		return "FURNITURE STORE";
	}

	override protected int NormalizeCategory(int categoryId)
	{
		if (categoryId < 1 || categoryId >= FURNITURE_CATEGORIES.Count()) return 1;
		return categoryId;
	}

	override protected string GetCategoryLabel(int categoryId)
	{
		string label = FURNITURE_CATEGORIES[NormalizeCategory(categoryId)];
		label.ToUpper();
		return label;
	}

	override protected string GetCardPriceText(RL_BaseShopItem item)
	{
		return FormatPrice(GetPrice(item));
	}

	override protected void OnPreviewInput(float timeSlice)
	{
		if (!m_PreviewInput || !m_previewManager) return;
		vector rotation;
		float zoom;
		if (!m_PreviewInput.Consume(timeSlice, m_bInspecting, rotation, zoom)) return;
		m_previewManager.Orbit(-rotation[1], -rotation[0]);
		m_previewManager.Zoom(zoom * ZOOM_INPUT_SCALE);
	}

	//------------------------------------------------------------------------------------------------
	// Selection and preview
	//------------------------------------------------------------------------------------------------
	override protected void ShowSelection(RL_BaseShopItem item)
	{
		super.ShowSelection(item);

		if (!item)
		{
			if (m_previewManager) m_previewManager.SetPreviewVisible(false);
			SetText(m_wSelectedBuyValue, "-");
			SetText(m_wUnitPriceValue, "-");
			SetText(m_wSelectedItemDescription, "Browse the categories below or search to preview an item.");
			UpdatePlayerCash();
			return;
		}

		SetText(m_wSelectedBuyValue, FormatPrice(GetPrice(item)));
		SetText(m_wUnitPriceValue, FormatPrice(GetPrice(item)));

		string description = RL_ShopUtils.GetEntityDescription(item.GetPrefab());
		if (description.IsEmpty()) description = "No description available.";
		SetText(m_wSelectedItemDescription, description);

		PreviewFurniture(item);
		UpdatePlayerCash();
		UpdateActionButtons();
	}

	//! Spawns the prefab (or its preview override) locally, copies only its meshes into the studio world, then deletes
	//! it. Spawning a full furniture prefab straight into the studio world crashed the client.
	protected void PreviewFurniture(RL_BaseShopItem item)
	{
		if (!m_previewManager) return;
		ResourceName prefab = m_mPreviewPrefabs.Get(item.GetId());
		if (prefab.IsEmpty()) prefab = item.GetPrefab();
		Resource resource;
		if (!prefab.IsEmpty()) resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
		{
			m_previewManager.SetPreviewVisible(false);
			return;
		}

		IEntity source = RL_Utils.SpawnEntityPrefabLocal(resource, null);
		if (!source)
		{
			m_previewManager.SetPreviewVisible(false);
			return;
		}
		Physics physics = source.GetPhysics();
		if (physics) physics.SetInteractionLayer(EPhysicsLayerDefs.CharNoCollide);

		m_previewManager.ConfigurePreviewFromWorldEntity(RL_PreviewDisplayMode.ITEM_VIEW, source);
		SCR_EntityHelper.DeleteEntityAndChildren(source);
		m_previewManager.SetPreviewVisible(m_previewManager.GetPreviewEntity() != null);
	}

	//------------------------------------------------------------------------------------------------
	// Purchase (cash)
	//------------------------------------------------------------------------------------------------
	//! Display price after the AXEMAN discount (the server computes the same).
	protected int GetPrice(RL_BaseShopItem item)
	{
		if (!item) return 0;
		return RL_FurnitureShopUtils.GetPrice(m_character, item.GetPrice());
	}

	override protected void UpdatePlayerCash()
	{
		if (!m_character) return;
		int cash = m_character.GetCash();
		SetText(m_wPlayerCashValue, RL_Utils.FormatMoney(cash));
		SetText(m_wCashValue, RL_Utils.FormatMoney(cash));

		int price = GetPrice(m_SelectedItem);
		if (price < 1)
		{
			SetText(m_wAfterValue, "-");
			return;
		}
		if (price > cash) SetText(m_wAfterValue, "Not enough");
		else SetText(m_wAfterValue, RL_Utils.FormatMoney(cash - price));
	}

	override protected void UpdateActionButtons()
	{
		RL_BaseShopItem item = m_SelectedItem;
		bool buyable = item && item.GetPrice() > 0 && !IsLocked(item);
		if (m_buyButton) m_buyButton.SetEnabled(!m_bTxnPending && !IsCheckoutCoolingDown() && buyable);
	}

	override protected void OnPurchase(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_character.IsSpamming()) return;
		if (RejectIfCheckoutCooling()) return;

		RL_BaseShopItem item = m_SelectedItem;
		if (!item || item.GetPrice() < 1)
		{
			RL_Utils.Notify("Select an item first.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		if (RejectIfLocked(item)) return;
		if (GetPrice(item) > m_character.GetCash())
		{
			RL_Utils.Notify("You don't have enough cash.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		SetPending(true);
		m_character.PurchaseFurniture(m_iShopId, item.GetId());
	}

	override protected void OnTxnResult(bool success, bool selling)
	{
		SetPending(false);
		UpdatePlayerCash();
		if (!success) return;
		PlayShopSound(SOUND_CHECKOUT);
		StartCheckoutCooldown();
	}
}
