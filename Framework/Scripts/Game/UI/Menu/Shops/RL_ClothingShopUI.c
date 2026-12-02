// One cart line: a garment, optionally with accessories fitted to it, or accessories only
// for a garment the player already wears (m_bOwnedParent). Client-side intent only; the
// server re-resolves every ID and price and enforces slots/parents at checkout.
class RL_ClothingCartEntry
{
	ref RL_BaseShopItem m_Garment;			// null when only accessories are bought
	ResourceName m_sParentPrefab;			// garment the accessories attach to
	string m_sArea;							// garment slot (LoadoutAreaType name)
	bool m_bOwnedParent;					// parent is already worn; don't charge it
	ref array<ref RL_BaseShopItem> m_aAccessories = {};

	int GetTotal()
	{
		int total;
		if (m_Garment && !m_bOwnedParent) total += m_Garment.GetPrice();
		foreach (RL_BaseShopItem accessory : m_aAccessories) total += accessory.GetPrice();
		return total;
	}
}

// Clothing / barber shop on the shared shop shell (RL_ShopMenuBase). The preview is a
// local mannequin copy of the player (this client only, never replicated) dressed from an
// outfit model: what the player wears + cart + the item being tried on. It is reconciled
// against that model on every change, so nothing is left on by accident. The player's own
// character is only changed by the server after a successful purchase.
class RL_ClothingShopUI : RL_ShopMenuBase
{
	protected static const ref array<string> CLOTHING_CATEGORIES = {
		"Shirts",
		"Pants",
		"Backpacks",
		"Vests",
		"Hats",
		"Shoes",
		"Jackets",
		"Glasses",
		"Accessories",
		"Jewelry",
		"Suits",
		"Helmets",
		"Belts",
		"Admin",
		"Patches",
		"Masks"
	};
	protected static const ref array<string> BARBER_CATEGORIES = {
		"Hair",
		"Facial Hair"
	};

	protected static const int MAX_ACCESSORY_DEPTH = 3;
	protected static const int MAX_CART_LINES = 12;
	protected static const ResourceName CARD_LAYOUT = "{9675411B6ED75EA6}UI/Layouts/Shops/ItemShop_Card.layout";
	protected static const ResourceName CART_LINE_LAYOUT = "{7A3997CD7D2988A1}UI/Layouts/Shops/ItemShop_CartLine.layout";
	protected static const ResourceName SLOT_ROW_LAYOUT = "{DE51D69E3DCFED19}UI/Layouts/Shops/ItemShop_SlotRow.layout";
	// Events in {C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp
	protected static const string SOUND_ADD_TO_CART = "SOUND_ATMBEEP";
	protected static const string SOUND_CHECKOUT = "SOUND_SHOP_CHECKOUT";

	protected bool m_bBarberShop;

	// Widgets
	protected ItemPreviewWidget m_wItemPreview;
	protected ItemPreviewManagerEntity m_itemPreviewManager;
	protected SCR_InputButtonComponent m_wAddToCartButton;
	protected SCR_InputButtonComponent m_wCustomizeButton;
	protected SCR_InputButtonComponent m_wDoneButton;
	protected SCR_InputButtonComponent m_wCancelHint;
	protected Widget m_wCustomizePanel;
	protected Widget m_wCartList;
	protected Widget m_wCartEmpty;
	protected Widget m_wSlotList;
	protected Widget m_wCustomizeEmpty;
	protected TextWidget m_wSelectedBuyValue;
	protected TextWidget m_wSelectedSellValue;
	protected TextWidget m_wSelectedItemDescription;
	protected TextWidget m_wUnitPriceValue;
	protected TextWidget m_wCartTotalValue;
	protected TextWidget m_wCartCount;
	protected TextWidget m_wCustomizeWeaponName;
	protected TextWidget m_wBuildPriceValue;

	// Catalogue extras. Accessories are every catalogue item that fits a garment slot,
	// whatever shop category it is listed under.
	protected ref array<ref RL_BaseShopItem> m_aAccessoryItems = {};
	protected ref map<ResourceName, string> m_mAreaCache = new map<ResourceName, string>();
	protected ref map<string, bool> m_mAttachmentAreaCache = new map<string, bool>();

	// Outfit model. Baseline = what the player wears now (garments by area, accessories by
	// garment area then accessory area).
	protected ref map<string, ResourceName> m_mBaseline = new map<string, ResourceName>();
	protected ref map<string, ref map<string, ResourceName>> m_mBaselineAccessories = new map<string, ref map<string, ResourceName>>();

	// Cart
	protected ref array<ref RL_ClothingCartEntry> m_aCart = {};
	protected ref array<RL_ItemShopCartLineComponent> m_aCartLines = {};
	protected bool m_bCartCheckoutPending;

	// Customize
	protected bool m_bCustomizing;
	protected ref RL_BaseShopItem m_BuildGarment;
	protected ResourceName m_sBuildPrefab;
	protected string m_sBuildArea;
	protected bool m_bBuildOwned;
	protected ref array<SCR_ComboBoxComponent> m_aSlotCombos = {};
	protected ref array<string> m_aSlotAreas = {};
	protected ref array<ref array<ref RL_BaseShopItem>> m_aSlotOptions = {};
	protected ref array<int> m_aSlotSelection = {};

	// Mannequin preview
	protected IEntity m_Mannequin;
	protected PreviewRenderAttributes m_PreviewAttributes;

	//------------------------------------------------------------------------------------------------
	// Lifecycle
	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (world) m_itemPreviewManager = world.GetItemPreviewManager();

		m_wItemPreview = ItemPreviewWidget.Cast(m_wRoot.FindAnyWidget("ItemPreview"));
		m_wCustomizePanel = m_wRoot.FindAnyWidget("CustomizePanel");
		m_wCartList = m_wRoot.FindAnyWidget("CartList");
		m_wCartEmpty = m_wRoot.FindAnyWidget("CartEmpty");
		m_wSlotList = m_wRoot.FindAnyWidget("SlotList");
		m_wCustomizeEmpty = m_wRoot.FindAnyWidget("CustomizeEmpty");
		m_wSelectedBuyValue = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedBuyValue"));
		m_wSelectedSellValue = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedSellValue"));
		m_wSelectedItemDescription = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedItemDescription"));
		m_wUnitPriceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("unitPriceValue"));
		m_wCartTotalValue = TextWidget.Cast(m_wRoot.FindAnyWidget("cartTotalValue"));
		m_wCartCount = TextWidget.Cast(m_wRoot.FindAnyWidget("CartCount"));
		m_wCustomizeWeaponName = TextWidget.Cast(m_wRoot.FindAnyWidget("customizeWeaponName"));
		m_wBuildPriceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("buildPriceValue"));

		m_wAddToCartButton = RL_CoolButtonComponent.FindInputButton("AddToCartButtonRoot", m_wRoot);
		if (m_wAddToCartButton) m_wAddToCartButton.m_OnActivated.Insert(OnAddToCart);
		m_wCustomizeButton = RL_CoolButtonComponent.FindInputButton("CustomizeButtonRoot", m_wRoot);
		if (m_wCustomizeButton) m_wCustomizeButton.m_OnActivated.Insert(OnCustomizeAction);
		m_wDoneButton = RL_CoolButtonComponent.FindInputButton("DoneButtonRoot", m_wRoot);
		if (m_wDoneButton) m_wDoneButton.m_OnActivated.Insert(OnDoneAction);
		m_wCancelHint = SCR_InputButtonComponent.GetInputButtonComponent("CustomizeCancelHint", m_wRoot);
		if (m_wCancelHint) m_wCancelHint.m_OnActivated.Insert(OnBackButton);

		SetText(m_wSelectedSellValue, "-");
		ShowSelection(null);
		RefreshCart();
		SetPending(false);
		ApplyLayoutState();
	}

	override void OnMenuClose()
	{
		if (m_wAddToCartButton) m_wAddToCartButton.m_OnActivated.Remove(OnAddToCart);
		if (m_wCustomizeButton) m_wCustomizeButton.m_OnActivated.Remove(OnCustomizeAction);
		if (m_wDoneButton) m_wDoneButton.m_OnActivated.Remove(OnDoneAction);
		if (m_wCancelHint) m_wCancelHint.m_OnActivated.Remove(OnBackButton);

		if (m_PreviewInput) m_PreviewInput.Reset(m_PreviewAttributes);
		ClearSlotRows();
		ClearCartWidgets();
		DeleteMannequin();

		super.OnMenuClose();
	}

	override void SetEntities(IEntity owner, IEntity player)
	{
		super.SetEntities(owner, player);
		BuildMannequin();
	}

	//! Called by RL_OpenBarberShop (2 = barber: hair and facial hair).
	void SetClothingShopType(int shopType = 1)
	{
		m_bBarberShop = shopType == 2;
		if (m_bBarberShop && m_wShopTitle) m_wShopTitle.SetText("BARBER SHOP");
	}

	// The shared shell builds everything from OnShopLoaded; the legacy tree isn't used.
	override void FillShop()
	{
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
		if (m_bBarberShop) return "BARBER SHOP";
		return "CLOTHING STORE";
	}

	protected array<string> GetCategoryNames()
	{
		if (m_bBarberShop) return BARBER_CATEGORIES;
		return CLOTHING_CATEGORIES;
	}

	override protected int NormalizeCategory(int categoryId)
	{
		if (categoryId < 1 || categoryId > GetCategoryNames().Count()) return 1;
		return categoryId;
	}

	override protected string GetCategoryLabel(int categoryId)
	{
		string label = GetCategoryNames()[NormalizeCategory(categoryId) - 1];
		label.ToUpper();
		return label;
	}

	override protected void OnCatalogItemAdded(RL_BaseShopItem item, int categoryId)
	{
		if (IsAccessory(item)) m_aAccessoryItems.Insert(item);
	}

	override protected void BuildCatalog()
	{
		m_aAccessoryItems.Clear();
		super.BuildCatalog();
	}

	override protected bool IsBrowsingFrozen()
	{
		return m_bCustomizing;
	}

	override protected bool HandleBackOverride()
	{
		if (!m_bCustomizing) return false;
		CloseCustomize();
		return true;
	}

	override protected bool CanInspect()
	{
		return m_Mannequin != null;
	}

	override protected void FocusAfterInspect()
	{
		if (m_bCustomizing) FocusFirstSlot();
		else FocusCard(m_iSelectedCard);
	}

	override protected void OnPreviewInput(float timeSlice)
	{
		if (m_PreviewInput && m_PreviewAttributes && m_PreviewInput.Update(timeSlice, m_PreviewAttributes, m_bInspecting))
			RefreshPreview();
	}

	override protected void ApplyLayoutState()
	{
		super.ApplyLayoutState();
		if (m_wCustomizePanel) m_wCustomizePanel.SetVisible(!m_bInspecting && m_bCustomizing);
	}

	//------------------------------------------------------------------------------------------------
	// Item helpers
	//------------------------------------------------------------------------------------------------
	protected string GetArea(ResourceName prefab)
	{
		string area;
		if (m_mAreaCache.Find(prefab, area)) return area;
		typename areaType;
		if (RL_ShopUtils.GetClothingAreaType(prefab, areaType)) area = areaType.ToString();
		m_mAreaCache.Set(prefab, area);
		return area;
	}

	//! Matched by slot, not shop category (hi-vis vests, badges, NVGs, patches...).
	protected bool IsAccessory(RL_BaseShopItem item)
	{
		return item && !m_bBarberShop && IsAttachmentArea(GetArea(item.GetPrefab()));
	}

	//! Same rule the server uses to split garments from accessories in RpcAsk_PurchaseOutfit.
	protected bool IsAttachmentArea(string area)
	{
		if (area.IsEmpty() || !m_character) return false;
		bool attachment;
		if (m_mAttachmentAreaCache.Find(area, attachment)) return attachment;
		attachment = RL_ShopUtils.IsAttachmentArea(m_character, area.ToType());
		m_mAttachmentAreaCache.Set(area, attachment);
		return attachment;
	}

	//! Garment slot areas offered by a prefab (e.g. JPC pouch/plate slots).
	protected array<string> GetSlotAreas(ResourceName prefab)
	{
		array<string> areas = {};
		array<typename> slotTypes;
		if (!RL_ShopUtils.GetClothingSlotAreaTypes(prefab, slotTypes)) return areas;
		foreach (typename slotType : slotTypes)
		{
			string key = slotType.ToString();
			if (!areas.Contains(key)) areas.Insert(key);
		}
		return areas;
	}

	protected array<ref RL_BaseShopItem> GetAccessoriesForArea(string accessoryArea)
	{
		array<ref RL_BaseShopItem> options = {};
		foreach (RL_BaseShopItem accessory : m_aAccessoryItems)
		{
			if (GetArea(accessory.GetPrefab()) == accessoryArea) options.Insert(accessory);
		}
		return options;
	}

	protected bool CanCustomize(RL_BaseShopItem item)
	{
		if (!item || IsAccessory(item) || m_bBarberShop) return false;
		foreach (string area : GetSlotAreas(item.GetPrefab()))
		{
			if (!GetAccessoriesForArea(area).IsEmpty()) return true;
		}
		return false;
	}

	//! Garment (by area) in the desired outfit that offers a slot for this accessory area.
	protected string FindParentAreaFor(string accessoryArea, map<string, ResourceName> garments)
	{
		foreach (string area, ResourceName prefab : garments)
		{
			if (GetSlotAreas(prefab).Contains(accessoryArea)) return area;
		}
		return string.Empty;
	}

	//! "LoadoutJPCPouchArea" -> "JPC POUCH" for dropdown labels.
	protected string PrettyAreaName(string areaTypeName)
	{
		string name = areaTypeName;
		name.Replace("LoadoutArea", "");
		name.Replace("AreaType", "");
		name.Replace("Loadout", "");
		name.Replace("Area", "");
		name.Replace("SCR_", "");
		name.Replace("RL_", "");
		name.Replace("_", " ");

		string pretty;
		int length = name.Length();
		for (int i = 0; i < length; i++)
		{
			int code = name.ToAscii(i);
			bool upper = code >= 65 && code <= 90;
			// Space before an uppercase letter that follows a lowercase one (camel case).
			if (upper && i > 0)
			{
				int previous = name.ToAscii(i - 1);
				if (previous >= 97 && previous <= 122) pretty += " ";
			}
			pretty += name.Get(i);
		}
		pretty.TrimInPlace();
		if (pretty.IsEmpty()) pretty = "Attachment";
		pretty.ToUpper();
		return pretty;
	}

	//------------------------------------------------------------------------------------------------
	// Mannequin (local, this client only)
	//------------------------------------------------------------------------------------------------
	protected void BuildMannequin()
	{
		if (RL_Utils.IsDedicatedServer() || !m_character) return;
		DeleteMannequin();

		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(m_character);
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid()) return;
		m_Mannequin = RL_Utils.SpawnEntityPrefabLocal(resource);
		if (!m_Mannequin) return;

		Physics physics = m_Mannequin.GetPhysics();
		if (physics)
		{
			physics.SetInteractionLayer(EPhysicsLayerDefs.CharNoCollide);
			physics.SetActive(ActiveState.INACTIVE);
		}

		CaptureBaseline();
		RL_ShopUtils.RemoveAllClothing(m_Mannequin);
		Reconcile();

		SCR_CharacterInventoryStorageComponent storage = SCR_CharacterInventoryStorageComponent.Cast(m_Mannequin.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (storage && storage.GetAttributes())
			m_PreviewAttributes = PreviewRenderAttributes.Cast(storage.GetAttributes().FindAttribute(SCR_CharacterInventoryPreviewAttributes));
		RefreshPreview();
	}

	protected void DeleteMannequin()
	{
		if (m_Mannequin) SCR_EntityHelper.DeleteEntityAndChildren(m_Mannequin);
		m_Mannequin = null;
		m_PreviewAttributes = null;
	}

	//! What the player is wearing right now (read from their real character, never changed).
	protected void CaptureBaseline()
	{
		m_mBaseline.Clear();
		m_mBaselineAccessories.Clear();
		foreach (IEntity garment : RL_ShopUtils.GetEntityClothing(m_character))
		{
			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(garment);
			string area = GetArea(prefab);
			if (prefab.IsEmpty() || area.IsEmpty()) continue;
			m_mBaseline.Set(area, prefab);
			m_mBaselineAccessories.Set(area, ReadAccessories(garment));
		}
	}

	//! Accessories directly attached to a garment: accessory area -> prefab.
	protected map<string, ResourceName> ReadAccessories(IEntity garment)
	{
		map<string, ResourceName> accessories = new map<string, ResourceName>();
		BaseInventoryStorageComponent storage = RL_ShopUtils.GetClothingStorageAny(garment);
		if (!storage) return accessories;
		array<IEntity> items = {};
		storage.GetAll(items);
		foreach (IEntity item : items)
		{
			if (!item || !item.FindComponent(BaseLoadoutClothComponent)) continue;
			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
			string area = GetArea(prefab);
			if (!area.IsEmpty()) accessories.Set(area, prefab);
		}
		return accessories;
	}

	//! Desired garments: what's worn, then cart items, then the item being tried on.
	protected map<string, ResourceName> GetDesiredGarments()
	{
		map<string, ResourceName> garments = new map<string, ResourceName>();
		foreach (string area, ResourceName prefab : m_mBaseline) garments.Set(area, prefab);
		foreach (RL_ClothingCartEntry entry : m_aCart)
		{
			if (entry.m_Garment && !entry.m_bOwnedParent) garments.Set(entry.m_sArea, entry.m_Garment.GetPrefab());
		}
		if (m_bCustomizing)
		{
			if (!m_sBuildPrefab.IsEmpty()) garments.Set(m_sBuildArea, m_sBuildPrefab);
		}
		else if (m_SelectedItem && !IsAccessory(m_SelectedItem))
		{
			string area = GetArea(m_SelectedItem.GetPrefab());
			if (!area.IsEmpty()) garments.Set(area, m_SelectedItem.GetPrefab());
		}
		return garments;
	}

	//! Desired accessories on the garment in `area`: the worn ones if it's the same garment,
	//! then cart selections, then the tried-on accessory / customize choices.
	protected map<string, ResourceName> GetDesiredAccessories(string area, ResourceName garmentPrefab, map<string, ResourceName> garments)
	{
		map<string, ResourceName> accessories = new map<string, ResourceName>();
		ResourceName worn;
		if (m_mBaseline.Find(area, worn) && worn == garmentPrefab)
		{
			map<string, ResourceName> baseline;
			if (m_mBaselineAccessories.Find(area, baseline))
			{
				foreach (string accArea, ResourceName accPrefab : baseline) accessories.Set(accArea, accPrefab);
			}
		}

		foreach (RL_ClothingCartEntry entry : m_aCart)
		{
			if (entry.m_sArea != area || entry.m_sParentPrefab != garmentPrefab) continue;
			foreach (RL_BaseShopItem accessory : entry.m_aAccessories)
				accessories.Set(GetArea(accessory.GetPrefab()), accessory.GetPrefab());
		}

		if (m_bCustomizing && m_sBuildArea == area)
		{
			foreach (int i, string slotArea : m_aSlotAreas)
			{
				int selection = m_aSlotSelection[i];
				if (selection > 0 && selection <= m_aSlotOptions[i].Count())
					accessories.Set(slotArea, m_aSlotOptions[i][selection - 1].GetPrefab());
			}
		}
		else if (!m_bCustomizing && IsAccessory(m_SelectedItem))
		{
			string accArea = GetArea(m_SelectedItem.GetPrefab());
			if (FindParentAreaFor(accArea, garments) == area) accessories.Set(accArea, m_SelectedItem.GetPrefab());
		}
		return accessories;
	}

	//! Brings the mannequin in line with the outfit model: swaps garments that differ,
	//! undresses slots that shouldn't be worn, and re-fits accessories.
	protected void Reconcile()
	{
		if (!m_Mannequin) return;
		map<string, ResourceName> garments = GetDesiredGarments();

		// Undress anything not in the model.
		foreach (IEntity garment : RL_ShopUtils.GetEntityClothing(m_Mannequin))
		{
			string area = GetArea(RL_ShopUtils.ExtractEntityPrefabName(garment));
			if (!garments.Contains(area)) SCR_EntityHelper.DeleteEntityAndChildren(garment);
		}

		// Dress what differs.
		foreach (string area, ResourceName prefab : garments)
		{
			IEntity current = FindGarment(m_Mannequin, area);
			if (!current || RL_ShopUtils.ExtractEntityPrefabName(current) != prefab)
				RL_ShopUtils.SwapEntityClothing(m_Mannequin, prefab, true);
		}

		// Accessories per garment.
		foreach (string area, ResourceName prefab : garments)
		{
			IEntity garment = FindGarment(m_Mannequin, area);
			if (garment) ReconcileAccessories(garment, GetDesiredAccessories(area, prefab, garments));
		}
	}

	protected void ReconcileAccessories(IEntity garment, map<string, ResourceName> desired)
	{
		BaseInventoryStorageComponent storage = RL_ShopUtils.GetClothingStorageAny(garment);
		if (!storage) return;

		array<IEntity> items = {};
		storage.GetAll(items);
		set<string> present = new set<string>();
		foreach (IEntity item : items)
		{
			if (!item || !item.FindComponent(BaseLoadoutClothComponent)) continue;
			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
			string area = GetArea(prefab);
			ResourceName wanted;
			if (!desired.Find(area, wanted) || wanted != prefab)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(item);
				continue;
			}
			present.Insert(area);
		}

		foreach (string area, ResourceName prefab : desired)
		{
			if (!present.Contains(area)) SpawnLocalAccessory(prefab, garment);
		}
	}

	protected IEntity FindGarment(IEntity character, string area)
	{
		foreach (IEntity garment : RL_ShopUtils.GetEntityClothing(character))
		{
			if (GetArea(RL_ShopUtils.ExtractEntityPrefabName(garment)) == area) return garment;
		}
		return null;
	}

	protected IEntity SpawnLocalAccessory(ResourceName prefab, IEntity parentClothing)
	{
		if (prefab.IsEmpty() || !parentClothing) return null;
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid()) return null;

		EntitySpawnParams spawnParams();
		spawnParams.Transform[3] = parentClothing.GetOrigin();
		IEntity accessory = RL_Utils.SpawnEntityPrefabLocal(resource, spawnParams);
		if (!accessory) return null;
		if (!RL_ShopUtils.InsertAccessoryIntoClothing(parentClothing, accessory, true))
		{
			SCR_EntityHelper.DeleteEntityAndChildren(accessory);
			return null;
		}
		return accessory;
	}

	protected void UpdateMannequin()
	{
		Reconcile();
		RefreshPreview();
	}

	protected void RefreshPreview()
	{
		if (!m_itemPreviewManager || !m_wItemPreview || !m_Mannequin) return;
		m_wItemPreview.SetVisible(true);
		m_itemPreviewManager.SetPreviewItem(m_wItemPreview, m_Mannequin, m_PreviewAttributes, true);
	}

	//------------------------------------------------------------------------------------------------
	// Selection (try on)
	//------------------------------------------------------------------------------------------------
	override protected void ShowSelection(RL_BaseShopItem item)
	{
		super.ShowSelection(item);

		if (!item)
		{
			SetText(m_wSelectedBuyValue, "-");
			SetText(m_wUnitPriceValue, "-");
			SetText(m_wSelectedItemDescription, "Pick an item below to try it on. Nothing is yours until you check out.");
		}
		else
		{
			SetText(m_wSelectedBuyValue, FormatPrice(item.GetPrice()));
			SetText(m_wUnitPriceValue, FormatPrice(item.GetPrice()));
			string description = RL_ShopUtils.GetEntityDescription(item.GetPrefab());
			if (description.IsEmpty()) description = "No description available.";
			SetText(m_wSelectedItemDescription, description);

			string meta = string.Empty;
			if (IsAccessory(item) && FindParentAreaFor(GetArea(item.GetPrefab()), GetDesiredGarments()).IsEmpty())
				meta = "Attaches to a compatible garment. Wear one or add one to your cart first.";
			else if (CanCustomize(item))
				meta = "Customize to add attachments before you buy.";
			if (m_mBaseline.Get(GetArea(item.GetPrefab())) == item.GetPrefab())
				meta = "You're wearing this. Customize it to buy attachments only.";
			SetText(m_wSelectedItemMeta, meta);
		}

		UpdateMannequin();
		UpdateActionButtons();
	}

	//------------------------------------------------------------------------------------------------
	// Customize (attachments per slot)
	//------------------------------------------------------------------------------------------------
	protected void OnCustomizeAction(SCR_InputButtonComponent btn)
	{
		if (m_bCustomizing || m_bTxnPending || m_bInspecting || !AcceptAction("favourite")) return;
		RL_BaseShopItem garment = m_SelectedItem;
		if (!CanCustomize(garment))
		{
			RL_Utils.Notify("No attachments sold here fit this item.", "SHOP", 4, RL_NotificationType.WARNING);
			return;
		}
		if (RejectIfLocked(garment)) return;
		OpenCustomize(garment);
	}

	protected void OpenCustomize(RL_BaseShopItem garment)
	{
		ClearSlotRows();
		m_bCustomizing = true;
		m_BuildGarment = garment;
		m_sBuildPrefab = garment.GetPrefab();
		m_sBuildArea = GetArea(m_sBuildPrefab);
		m_bBuildOwned = m_mBaseline.Get(m_sBuildArea) == m_sBuildPrefab;
		SetText(m_wCustomizeWeaponName, GetCachedDisplayName(m_sBuildPrefab));

		map<string, ResourceName> worn;
		if (m_bBuildOwned) m_mBaselineAccessories.Find(m_sBuildArea, worn);

		foreach (string slotArea : GetSlotAreas(m_sBuildPrefab))
		{
			array<ref RL_BaseShopItem> options = GetAccessoriesForArea(slotArea);
			if (options.IsEmpty()) continue;

			Widget row = GetGame().GetWorkspace().CreateWidgets(SLOT_ROW_LAYOUT, m_wSlotList);
			if (!row) break;
			TextWidget labelWidget = TextWidget.Cast(row.FindAnyWidget("SlotLabel"));
			if (labelWidget) labelWidget.SetText(PrettyAreaName(slotArea));

			SCR_ComboBoxComponent combo = SCR_ComboBoxComponent.GetComboBoxComponent("SlotCombo", row);
			if (!combo)
			{
				row.RemoveFromHierarchy();
				continue;
			}

			string noneLabel = "None";
			ResourceName wornAccessory;
			if (worn && worn.Find(slotArea, wornAccessory)) noneLabel = "Keep " + GetCachedDisplayName(wornAccessory);
			combo.AddItem(noneLabel);
			foreach (RL_BaseShopItem option : options)
			{
				string optionLabel = string.Format("%1  (+%2)", GetCachedDisplayName(option.GetPrefab()), RL_Utils.FormatMoney(option.GetPrice()));
				if (IsLocked(option)) optionLabel = string.Format("%1  (Donator %2)", GetCachedDisplayName(option.GetPrefab()), option.GetDonatorLevel());
				combo.AddItem(optionLabel);
			}
			combo.SetCurrentItem(0, false, false, false);
			combo.m_OnChanged.Insert(OnSlotChanged);

			m_aSlotCombos.Insert(combo);
			m_aSlotAreas.Insert(slotArea);
			m_aSlotOptions.Insert(options);
			m_aSlotSelection.Insert(0);
		}

		if (m_wCustomizeEmpty) m_wCustomizeEmpty.SetVisible(m_aSlotCombos.IsEmpty());
		ApplyLayoutState();
		UpdateBuildPrice();
		UpdateMannequin();
		FocusFirstSlot();
	}

	protected void FocusFirstSlot()
	{
		if (m_aSlotCombos.IsEmpty()) return;
		Widget comboRoot = m_aSlotCombos[0].GetRootWidget();
		if (comboRoot) GetGame().GetWorkspace().SetFocusedWidget(comboRoot);
	}

	protected void OnSlotChanged(SCR_ComboBoxComponent combo, int index)
	{
		if (!m_bCustomizing) return;
		int slot = m_aSlotCombos.Find(combo);
		if (slot < 0) return;
		if (index > 0 && index <= m_aSlotOptions[slot].Count() && RejectIfLocked(m_aSlotOptions[slot][index - 1]))
		{
			combo.SetCurrentItem(m_aSlotSelection[slot], false, false, false);
			return;
		}
		m_aSlotSelection[slot] = index;
		UpdateBuildPrice();
		UpdateMannequin();
	}

	protected array<ref RL_BaseShopItem> GetBuildAccessories()
	{
		array<ref RL_BaseShopItem> accessories = {};
		foreach (int i, int selection : m_aSlotSelection)
		{
			if (selection > 0 && selection <= m_aSlotOptions[i].Count()) accessories.Insert(m_aSlotOptions[i][selection - 1]);
		}
		return accessories;
	}

	protected void UpdateBuildPrice()
	{
		int total;
		if (m_BuildGarment && !m_bBuildOwned) total = m_BuildGarment.GetPrice();
		foreach (RL_BaseShopItem accessory : GetBuildAccessories()) total += accessory.GetPrice();
		SetText(m_wBuildPriceValue, RL_Utils.FormatMoney(total));
	}

	protected void OnDoneAction(SCR_InputButtonComponent btn)
	{
		if (!m_bCustomizing || !m_BuildGarment || !AcceptAction("favourite")) return;
		array<ref RL_BaseShopItem> accessories = GetBuildAccessories();
		if (m_bBuildOwned && accessories.IsEmpty())
		{
			CloseCustomize();
			return;
		}

		RL_ClothingCartEntry entry = new RL_ClothingCartEntry();
		entry.m_Garment = m_BuildGarment;
		entry.m_sParentPrefab = m_sBuildPrefab;
		entry.m_sArea = m_sBuildArea;
		entry.m_bOwnedParent = m_bBuildOwned;
		foreach (RL_BaseShopItem accessory : accessories) entry.m_aAccessories.Insert(accessory);
		if (AddCartEntry(entry))
			RL_Utils.Notify(string.Format("Added %1 to your cart.", GetCachedDisplayName(m_sBuildPrefab)), "SHOP", 3);
		CloseCustomize();
	}

	protected void CloseCustomize()
	{
		if (!m_bCustomizing) return;
		m_bCustomizing = false;
		m_BuildGarment = null;
		m_sBuildPrefab = ResourceName.Empty;
		ClearSlotRows();
		ApplyLayoutState();
		UpdateMannequin();
		UpdateActionButtons();
		FocusCard(m_iSelectedCard);
	}

	protected void ClearSlotRows()
	{
		foreach (SCR_ComboBoxComponent combo : m_aSlotCombos)
		{
			if (combo) combo.m_OnChanged.Remove(OnSlotChanged);
		}
		m_aSlotCombos.Clear();
		m_aSlotAreas.Clear();
		m_aSlotOptions.Clear();
		m_aSlotSelection.Clear();
		RemoveAllChildren(m_wSlotList);
	}

	//------------------------------------------------------------------------------------------------
	// Cart
	//------------------------------------------------------------------------------------------------
	override protected void UpdatePlayerCash()
	{
		if (!m_wPlayerCashValue || !m_character) return;
		m_wPlayerCashValue.SetText(RL_Utils.FormatMoney(m_character.GetCash()));
	}

	override protected void UpdateActionButtons()
	{
		bool idle = !m_bTxnPending && !m_bCustomizing;
		RL_BaseShopItem item = m_SelectedItem;
		bool locked = item && IsLocked(item);
		bool buyable = item && !locked && m_mBaseline.Get(GetArea(item.GetPrefab())) != item.GetPrefab();
		if (m_wAddToCartButton) m_wAddToCartButton.SetEnabled(idle && buyable);
		if (m_wCustomizeButton) m_wCustomizeButton.SetEnabled(idle && !locked && CanCustomize(item));
		if (m_buyButton) m_buyButton.SetEnabled(idle && !m_aCart.IsEmpty());
	}

	protected void OnAddToCart(SCR_InputButtonComponent btn)
	{
		if (m_bCustomizing || m_bTxnPending || !AcceptAction("addToCart")) return;
		RL_BaseShopItem item = m_SelectedItem;
		if (!item)
		{
			RL_Utils.Notify("Select an item first.", "SHOP", 4, RL_NotificationType.ERROR);
			return;
		}
		if (RejectIfLocked(item)) return;

		RL_ClothingCartEntry entry = new RL_ClothingCartEntry();
		if (IsAccessory(item))
		{
			map<string, ResourceName> garments = GetDesiredGarments();
			string parentArea = FindParentAreaFor(GetArea(item.GetPrefab()), garments);
			if (parentArea.IsEmpty())
			{
				RL_Utils.Notify("Wear or add a compatible garment first.", "SHOP", 4, RL_NotificationType.WARNING);
				return;
			}
			entry.m_sArea = parentArea;
			entry.m_sParentPrefab = garments.Get(parentArea);
			entry.m_bOwnedParent = true;
			// The parent is worn or already in the cart; either way it isn't charged here.
			entry.m_aAccessories.Insert(item);
		}
		else
		{
			entry.m_Garment = item;
			entry.m_sArea = GetArea(item.GetPrefab());
			entry.m_sParentPrefab = item.GetPrefab();
		}
		AddCartEntry(entry);
	}

	//! A garment replaces any other cart line for the same slot; accessories replace an
	//! accessory for the same attachment slot on the same garment.
	protected bool AddCartEntry(RL_ClothingCartEntry entry)
	{
		if (!entry) return false;

		for (int i = m_aCart.Count() - 1; i >= 0; i--)
		{
			RL_ClothingCartEntry existing = m_aCart[i];
			if (entry.m_Garment && !entry.m_bOwnedParent && existing.m_sArea == entry.m_sArea)
			{
				m_aCart.Remove(i);
				continue;
			}
			if (existing.m_sArea != entry.m_sArea || existing.m_sParentPrefab != entry.m_sParentPrefab) continue;
			foreach (RL_BaseShopItem accessory : entry.m_aAccessories)
			{
				string accArea = GetArea(accessory.GetPrefab());
				for (int a = existing.m_aAccessories.Count() - 1; a >= 0; a--)
				{
					if (GetArea(existing.m_aAccessories[a].GetPrefab()) == accArea) existing.m_aAccessories.Remove(a);
				}
			}
			if (!existing.m_Garment && existing.m_aAccessories.IsEmpty()) m_aCart.Remove(i);
			else if (existing.m_Garment && existing.m_bOwnedParent && existing.m_aAccessories.IsEmpty()) m_aCart.Remove(i);
		}

		if (m_aCart.Count() >= MAX_CART_LINES)
		{
			RL_Utils.Notify("Your cart is full. Check out first.", "SHOP", 4, RL_NotificationType.ERROR);
			return false;
		}
		if (CountCartItems() + CountEntryItems(entry) > SCR_ChimeraCharacter.CLOTHING_MAX_CART_ITEMS)
		{
			RL_Utils.Notify("Your cart is full. Check out first.", "SHOP", 4, RL_NotificationType.ERROR);
			return false;
		}

		m_aCart.Insert(entry);
		RefreshCart();
		UpdateMannequin();
		PlayShopSound(SOUND_ADD_TO_CART);
		return true;
	}

	protected int CountEntryItems(RL_ClothingCartEntry entry)
	{
		int count = entry.m_aAccessories.Count();
		if (entry.m_Garment && !entry.m_bOwnedParent) count++;
		return count;
	}

	protected int CountCartItems()
	{
		int count;
		foreach (RL_ClothingCartEntry entry : m_aCart) count += CountEntryItems(entry);
		return count;
	}

	protected int GetCartTotal()
	{
		int total;
		foreach (RL_ClothingCartEntry entry : m_aCart) total += entry.GetTotal();
		return total;
	}

	protected void RefreshCart()
	{
		ClearCartWidgets();
		foreach (int i, RL_ClothingCartEntry entry : m_aCart)
		{
			if (!m_wCartList) break;
			Widget lineWidget = GetGame().GetWorkspace().CreateWidgets(CART_LINE_LAYOUT, m_wCartList);
			if (!lineWidget) break;
			RL_ItemShopCartLineComponent line = RL_ItemShopCartLineComponent.Cast(lineWidget.FindHandler(RL_ItemShopCartLineComponent));
			if (!line)
			{
				lineWidget.RemoveFromHierarchy();
				continue;
			}

			string name = GetCachedDisplayName(entry.m_sParentPrefab);
			if (entry.m_bOwnedParent) name = "Attachments for " + name;
			string detail;
			foreach (int a, RL_BaseShopItem accessory : entry.m_aAccessories)
			{
				if (a > 0) detail += ", ";
				detail += GetCachedDisplayName(accessory.GetPrefab());
			}
			line.SetData(i, name, detail, RL_Utils.FormatMoney(entry.GetTotal()));
			line.GetOnActivated().Insert(OnCartLineActivated);
			m_aCartLines.Insert(line);
		}

		int lines = m_aCart.Count();
		if (m_wCartEmpty) m_wCartEmpty.SetVisible(lines == 0);
		if (m_wCartCount)
		{
			if (lines == 1) m_wCartCount.SetText("1 LINE  -  SELECT TO REMOVE");
			else if (lines > 1) m_wCartCount.SetText(string.Format("%1 LINES  -  SELECT TO REMOVE", lines));
			else m_wCartCount.SetText(string.Empty);
		}
		if (m_wCartTotalValue) m_wCartTotalValue.SetText(RL_Utils.FormatMoney(GetCartTotal()));
		UpdateActionButtons();
	}

	protected void ClearCartWidgets()
	{
		m_aCartLines.Clear();
		RemoveAllChildren(m_wCartList);
	}

	protected void OnCartLineActivated(RL_ItemShopCartLineComponent line)
	{
		if (!line || m_bTxnPending) return;
		int index = line.GetIndex();
		if (index < 0 || index >= m_aCart.Count()) return;
		m_aCart.Remove(index);
		// Removing rebuilds the list; defer so the clicked widget isn't destroyed mid-event.
		GetGame().GetCallqueue().CallLater(RefreshCartAndFocus, 0, false, index);
	}

	protected void RefreshCartAndFocus(int index)
	{
		RefreshCart();
		UpdateMannequin();
		if (m_aCartLines.IsEmpty())
		{
			FocusCard(m_iSelectedCard);
			return;
		}
		Widget lineRoot = m_aCartLines[Math.ClampInt(index, 0, m_aCartLines.Count() - 1)].GetRootWidget();
		if (lineRoot) GetGame().GetWorkspace().SetFocusedWidget(lineRoot);
	}

	//------------------------------------------------------------------------------------------------
	// Checkout (client intent only; the server decides and dresses the real character)
	//------------------------------------------------------------------------------------------------
	override protected void OnPurchase(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_bCustomizing || m_character.IsSpamming()) return;
		if (m_aCart.IsEmpty())
		{
			RL_Utils.Notify("Your cart is empty.", "SHOP", 4, RL_NotificationType.ERROR);
			return;
		}
		if (GetCartTotal() > m_character.GetCash())
		{
			RL_Utils.Notify("You don't have enough cash.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		// Garments first, then accessories (they attach to garments).
		array<int> itemIds = {};
		foreach (RL_ClothingCartEntry entry : m_aCart)
		{
			if (entry.m_Garment && !entry.m_bOwnedParent) itemIds.Insert(entry.m_Garment.GetId());
		}
		foreach (RL_ClothingCartEntry entry : m_aCart)
		{
			foreach (RL_BaseShopItem accessory : entry.m_aAccessories) itemIds.Insert(accessory.GetId());
		}
		if (itemIds.IsEmpty()) return;

		m_bCartCheckoutPending = true;
		SetPending(true);
		m_character.PurchaseOutfit(m_iShopId, itemIds);
	}

	override protected void OnTxnResult(bool success, bool selling)
	{
		bool wasCheckout = m_bCartCheckoutPending;
		m_bCartCheckoutPending = false;
		SetPending(false);
		UpdatePlayerCash();
		if (!success || !wasCheckout) return;
		PlayShopSound(SOUND_CHECKOUT);
		// The server has dressed the real character; close so they see themselves.
		CloseMenu();
	}

	override protected void OnPendingTimeout()
	{
		if (!m_bTxnPending) return;
		m_bCartCheckoutPending = false;
		SetPending(false);
	}
}
