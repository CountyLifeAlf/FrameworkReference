// One cart line: a plain item (x quantity) or a weapon build (x1 with attachments).
// Client-side intent only; the server re-resolves every ID, price and fit at checkout.
class RL_ItemShopCartEntry
{
	ref RL_BaseShopItem m_Item;
	int m_iQuantity = 1;
	ref array<ref RL_BaseShopItem> m_aAttachments = {};

	bool IsBuild()
	{
		return !m_aAttachments.IsEmpty();
	}

	int GetTotal()
	{
		if (!m_Item) return 0;
		int total = m_Item.GetPrice() * m_iQuantity;
		foreach (RL_BaseShopItem attachment : m_aAttachments)
			total += attachment.GetPrice();
		return total;
	}
}

// Item shop on the shared shop shell (RL_ShopMenuBase): cart, quantity, selling,
// weapon customization, FOR THIS GUN gear and a rotatable item preview.
// Presentation only: the server re-validates shop proximity/access, prices,
// quantities, attachment fit, donator level and the payer on every request.
class RL_ItemShopUI : RL_ShopMenuBase
{
	protected static const ref array<string> ITEM_CATEGORIES = {
		"Unknown",                  // 0
		"Other",                    // 1
		"Rifles",                   // 2
		"Pistols",                  // 3
		"SMGs",                     // 4
		"Magazines",                // 5
		"Attachments",              // 6
		"Less Lethal",              // 7
		"Melee",                    // 8
		"Explosives & Utility",     // 9
		"Placeables",               // 10
		"Food & Drinks",            // 11
		"Medical",                  // 12
		"Tools",                    // 13
		"Resources"                 // 14
	};

	protected static const int CATEGORY_MAGAZINES = 5;
	protected static const int CATEGORY_ATTACHMENTS = 6;

	protected static const ResourceName CARD_LAYOUT = "{9675411B6ED75EA6}UI/Layouts/Shops/ItemShop_Card.layout";
	protected static const ResourceName CART_LINE_LAYOUT = "{7A3997CD7D2988A1}UI/Layouts/Shops/ItemShop_CartLine.layout";
	protected static const ResourceName SLOT_ROW_LAYOUT = "{DE51D69E3DCFED19}UI/Layouts/Shops/ItemShop_SlotRow.layout";

	protected static const vector PREVIEW_SPAWN_OFFSET = "0 -50 0";
	// Events in {C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp
	protected static const string SOUND_ADD_TO_CART = "SOUND_ATMBEEP";
	protected static const string SOUND_CHECKOUT = "SOUND_SHOP_CHECKOUT";

	// Widgets
	protected ItemPreviewWidget m_wItemPreview;
	protected ItemPreviewManagerEntity m_itemPreviewManager;
	protected SCR_EditBoxComponent m_wQuantityInput;
	protected SCR_InputButtonComponent m_wAddToCartButton;
	protected SCR_InputButtonComponent m_wCustomizeButton;
	protected SCR_InputButtonComponent m_wSellButton;
	protected SCR_InputButtonComponent m_wSellAllButton;
	protected SCR_InputButtonComponent m_wQuantityDownButton;
	protected SCR_InputButtonComponent m_wQuantityUpButton;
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

	// Item catalogue extras
	protected ref array<ref RL_BaseShopItem> m_aMagazineItems = {};
	protected ref array<ref RL_BaseShopItem> m_aAttachmentItems = {};
	protected ref map<ResourceName, typename> m_mMagazineWellTypes = new map<ResourceName, typename>();
	protected ref map<ResourceName, typename> m_mAttachmentTypes = new map<ResourceName, typename>();
	// Weapon the player picked in this shop; until then, the guns they're carrying are used.
	protected ref RL_BaseShopItem m_LastWeapon;
	protected ref array<ResourceName> m_aEquippedPrimaries = {};
	protected ref array<ResourceName> m_aEquippedSecondaries = {};
	// FOR THIS GUN gear and the card banner text per shop item ID (client-side display only).
	protected ref array<ref RL_BaseShopItem> m_aGunGear = {};
	protected ref map<int, string> m_mGunBanners = new map<int, string>();
	protected bool m_bHasWeapons;

	// Cart
	protected ref array<ref RL_ItemShopCartEntry> m_aCart = {};
	protected ref array<RL_ItemShopCartLineComponent> m_aCartLines = {};
	protected bool m_bCartCheckoutPending;

	// Customize
	protected bool m_bCustomizing;
	protected ref RL_BaseShopItem m_BuildWeapon;
	protected ref array<SCR_ComboBoxComponent> m_aSlotCombos = {};
	protected ref array<ref array<ref RL_BaseShopItem>> m_aSlotOptions = {};
	protected ref array<int> m_aSlotSelection = {};

	// Preview
	protected IEntity m_PreviewEntity;
	protected ref array<IEntity> m_aPreviewAttachments = {};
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

		Widget quantityWidget = m_wRoot.FindAnyWidget("QuantityEditBox");
		if (quantityWidget)
			m_wQuantityInput = SCR_EditBoxComponent.Cast(quantityWidget.FindHandler(SCR_EditBoxComponent));
		if (m_wQuantityInput)
		{
			m_wQuantityInput.m_OnChanged.Insert(OnQuantityTextChanged);
			WatchTextEdit(m_wQuantityInput, true);
		}

		m_wAddToCartButton = RL_CoolButtonComponent.FindInputButton("AddToCartButtonRoot", m_wRoot);
		if (m_wAddToCartButton) m_wAddToCartButton.m_OnActivated.Insert(OnAddToCart);
		m_wCustomizeButton = RL_CoolButtonComponent.FindInputButton("CustomizeButtonRoot", m_wRoot);
		if (m_wCustomizeButton) m_wCustomizeButton.m_OnActivated.Insert(OnCustomizeAction);
		m_wSellButton = RL_CoolButtonComponent.FindInputButton("SellButtonRoot", m_wRoot);
		if (m_wSellButton) m_wSellButton.m_OnActivated.Insert(OnSell);
		m_wSellAllButton = RL_CoolButtonComponent.FindInputButton("SellAllButtonRoot", m_wRoot);
		if (m_wSellAllButton) m_wSellAllButton.m_OnActivated.Insert(OnSellAll);
		m_wDoneButton = RL_CoolButtonComponent.FindInputButton("DoneButtonRoot", m_wRoot);
		if (m_wDoneButton) m_wDoneButton.m_OnActivated.Insert(OnDoneAction);

		m_wQuantityDownButton = SCR_InputButtonComponent.GetInputButtonComponent("QuantityDownButton", m_wRoot);
		if (m_wQuantityDownButton) m_wQuantityDownButton.m_OnActivated.Insert(OnQuantityDown);
		m_wQuantityUpButton = SCR_InputButtonComponent.GetInputButtonComponent("QuantityUpButton", m_wRoot);
		if (m_wQuantityUpButton) m_wQuantityUpButton.m_OnActivated.Insert(OnQuantityUp);
		m_wCancelHint = SCR_InputButtonComponent.GetInputButtonComponent("CustomizeCancelHint", m_wRoot);
		if (m_wCancelHint) m_wCancelHint.m_OnActivated.Insert(OnBackButton);

		ShowSelection(null);
		RefreshCart();
		SetPending(false);
		ApplyLayoutState();
	}

	override void OnMenuClose()
	{
		if (m_wQuantityInput)
		{
			m_wQuantityInput.m_OnChanged.Remove(OnQuantityTextChanged);
			WatchTextEdit(m_wQuantityInput, false);
		}
		if (m_wAddToCartButton) m_wAddToCartButton.m_OnActivated.Remove(OnAddToCart);
		if (m_wCustomizeButton) m_wCustomizeButton.m_OnActivated.Remove(OnCustomizeAction);
		if (m_wSellButton) m_wSellButton.m_OnActivated.Remove(OnSell);
		if (m_wSellAllButton) m_wSellAllButton.m_OnActivated.Remove(OnSellAll);
		if (m_wDoneButton) m_wDoneButton.m_OnActivated.Remove(OnDoneAction);
		if (m_wQuantityDownButton) m_wQuantityDownButton.m_OnActivated.Remove(OnQuantityDown);
		if (m_wQuantityUpButton) m_wQuantityUpButton.m_OnActivated.Remove(OnQuantityUp);
		if (m_wCancelHint) m_wCancelHint.m_OnActivated.Remove(OnBackButton);

		ResetPreviewCamera();
		ClearSlotRows();
		DeletePreviewEntities();
		ClearCartWidgets();

		super.OnMenuClose();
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
		if (m_bHasWeapons) return "WEAPON SHOP";
		return "SHOP";
	}

	override protected string GetSpecialTabLabel()
	{
		return "FOR THIS GUN";
	}

	override protected int NormalizeCategory(int categoryId)
	{
		if (categoryId < 1 || categoryId >= ITEM_CATEGORIES.Count()) return 1;
		return categoryId;
	}

	override protected string GetCategoryLabel(int categoryId)
	{
		string label = ITEM_CATEGORIES[NormalizeCategory(categoryId)];
		label.ToUpper();
		return label;
	}

	override protected void OnCatalogItemAdded(RL_BaseShopItem item, int categoryId)
	{
		ResourceName prefab = item.GetPrefab();
		if (RL_ItemShopWeaponBuild.IsWeaponCategory(categoryId)) m_bHasWeapons = true;

		if (categoryId == CATEGORY_MAGAZINES)
		{
			m_aMagazineItems.Insert(item);
			typename wellType;
			if (RL_ShopUtils.GetMagazineWellType(prefab, wellType)) m_mMagazineWellTypes.Set(prefab, wellType);
		}
		else if (categoryId == CATEGORY_ATTACHMENTS)
		{
			m_aAttachmentItems.Insert(item);
			typename attachType;
			if (RL_ShopUtils.GetAttachmentType(prefab, attachType)) m_mAttachmentTypes.Set(prefab, attachType);
		}
	}

	override protected void BuildCatalog()
	{
		m_aMagazineItems.Clear();
		m_aAttachmentItems.Clear();
		m_mMagazineWellTypes.Clear();
		m_mAttachmentTypes.Clear();
		m_bHasWeapons = false;
		super.BuildCatalog();
	}

	override protected void OnShopBuilt()
	{
		FindEquippedGuns();
		RefreshGunGear();
	}

	override protected void ShowSpecialTab()
	{
		if (m_aGunGear.IsEmpty()) return;
		string title = "FOR YOUR EQUIPPED GUNS";
		if (m_LastWeapon) title = "FOR " + GetCachedDisplayName(m_LastWeapon.GetPrefab());
		ShowSpecialRail(m_aGunGear, title);
	}

	override protected string GetGunBannerText(RL_BaseShopItem item)
	{
		if (!item) return string.Empty;
		return m_mGunBanners.Get(item.GetId());
	}

	override protected void OnRailItemPicked(RL_BaseShopItem item)
	{
		if (!item || item == m_LastWeapon || !RL_ItemShopWeaponBuild.IsWeaponCategory(item.GetCategory())) return;
		m_LastWeapon = item;
		RefreshGunGear();
		UpdateWeaponMeta(item);
	}

	//! Prefabs of the guns in the local character's weapon slots, split by slot type.
	protected void FindEquippedGuns()
	{
		m_aEquippedPrimaries.Clear();
		m_aEquippedSecondaries.Clear();
		if (!m_character) return;
		BaseWeaponManagerComponent weaponManager = BaseWeaponManagerComponent.Cast(m_character.FindComponent(BaseWeaponManagerComponent));
		if (!weaponManager) return;

		array<IEntity> weapons = {};
		weaponManager.GetWeaponsList(weapons);
		foreach (IEntity weapon : weapons)
		{
			if (!weapon) continue;
			WeaponComponent weaponComp = WeaponComponent.Cast(weapon.FindComponent(WeaponComponent));
			ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(weapon);
			if (!weaponComp || prefab.IsEmpty()) continue;
			string slotType = RL_ShopUtils.GetWeaponSlotType(weaponComp);
			if (slotType == "primary") m_aEquippedPrimaries.Insert(prefab);
			else if (slotType == "secondary") m_aEquippedSecondaries.Insert(prefab);
		}
	}

	//! Rebuilds FOR THIS GUN and the card banners: the picked gun if any, else the carried
	//! primary then secondary (gear that fits both is labelled for the primary).
	protected void RefreshGunGear()
	{
		m_aGunGear.Clear();
		m_mGunBanners.Clear();
		if (m_LastWeapon)
		{
			AddGunGear(m_LastWeapon.GetPrefab(), "FOR THE GUN");
		}
		else
		{
			foreach (ResourceName primary : m_aEquippedPrimaries) AddGunGear(primary, "FOR PRIMARY");
			foreach (ResourceName secondary : m_aEquippedSecondaries) AddGunGear(secondary, "FOR SECONDARY");
		}
		SetSpecialTabVisible(!m_aGunGear.IsEmpty());
		RefreshGunBanners();
	}

	protected void AddGunGear(ResourceName weaponPrefab, string banner)
	{
		foreach (RL_BaseShopItem gear : GetCompatibleGear(weaponPrefab))
		{
			if (m_mGunBanners.Contains(gear.GetId())) continue;
			m_mGunBanners.Insert(gear.GetId(), banner);
			m_aGunGear.Insert(gear);
		}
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
		return m_SelectedItem != null || m_bCustomizing;
	}

	override protected void FocusAfterInspect()
	{
		if (m_bCustomizing) FocusFirstSlot();
		else FocusCard(m_iSelectedCard);
	}

	override protected void OnPreviewInput(float timeSlice)
	{
		if (m_PreviewInput && m_PreviewAttributes && m_PreviewInput.Update(timeSlice, m_PreviewAttributes, m_bInspecting))
			RefreshPreviewWidget();
	}

	override protected void ApplyLayoutState()
	{
		super.ApplyLayoutState();
		if (m_wCustomizePanel) m_wCustomizePanel.SetVisible(!m_bInspecting && m_bCustomizing);
	}

	//------------------------------------------------------------------------------------------------
	// Selection, details and preview
	//------------------------------------------------------------------------------------------------
	override protected void ShowSelection(RL_BaseShopItem item)
	{
		super.ShowSelection(item);
		ShowPreview(item, null);

		if (!item)
		{
			SetText(m_wSelectedBuyValue, "-");
			SetText(m_wSelectedSellValue, "-");
			SetText(m_wSelectedItemDescription, "Browse the categories below or search to preview an item.");
			SetText(m_wUnitPriceValue, "-");
			return;
		}

		ResourceName prefab = item.GetPrefab();
		SetText(m_wSelectedBuyValue, FormatPrice(item.GetPrice()));
		SetText(m_wSelectedSellValue, FormatPrice(GetDisplaySellPrice(item)));
		SetText(m_wUnitPriceValue, FormatPrice(item.GetPrice()));

		string description = RL_ShopUtils.GetEntityDescription(prefab);
		if (description.IsEmpty()) description = "No description available.";
		SetText(m_wSelectedItemDescription, description);

		UpdateWeaponMeta(item);
		UpdateActionButtons();
	}

	protected void UpdateWeaponMeta(RL_BaseShopItem item)
	{
		string meta = string.Empty;
		if (item && RL_ItemShopWeaponBuild.IsWeaponCategory(item.GetCategory()))
		{
			if (item == m_LastWeapon)
			{
				if (!m_aGunGear.IsEmpty()) meta = string.Format("%1 compatible magazines/attachments in FOR THIS GUN", m_aGunGear.Count());
			}
			else
			{
				int gearCount = GetCompatibleGear(item.GetPrefab()).Count();
				if (gearCount > 0) meta = string.Format("%1 compatible magazines/attachments sold here", gearCount);
			}
			if (CanCustomize(item)) meta += "\nCustomize to fit attachments before you buy.";
		}
		SetText(m_wSelectedItemMeta, meta);
	}

	//! Shows an item in the spotlight. With attachments, a local (non-replicated) copy is
	//! built so the fitted parts render; otherwise the preview manager's prefab entity is used.
	protected void ShowPreview(RL_BaseShopItem item, array<ref RL_BaseShopItem> attachments)
	{
		ResetPreviewCamera();
		DeletePreviewEntities();
		m_PreviewAttributes = null;

		if (m_wItemPreview) m_wItemPreview.SetVisible(item != null);
		if (!item || !m_itemPreviewManager || !m_wItemPreview) return;

		ResourceName prefab = item.GetPrefab();
		if (prefab.IsEmpty()) return;

		if (attachments && !attachments.IsEmpty() && SpawnPreviewBuild(prefab, attachments))
		{
			m_PreviewAttributes = FindPreviewAttributes(m_PreviewEntity);
			m_itemPreviewManager.SetPreviewItem(m_wItemPreview, m_PreviewEntity, m_PreviewAttributes, true);
			return;
		}

		m_PreviewAttributes = FindPreviewAttributes(m_itemPreviewManager.ResolvePreviewEntityForPrefab(prefab));
		m_itemPreviewManager.SetPreviewItemFromPrefab(m_wItemPreview, prefab, m_PreviewAttributes);
	}

	protected void RefreshPreviewWidget()
	{
		if (!m_itemPreviewManager || !m_wItemPreview) return;
		if (m_PreviewEntity)
		{
			m_itemPreviewManager.SetPreviewItem(m_wItemPreview, m_PreviewEntity, m_PreviewAttributes, true);
			return;
		}
		RL_BaseShopItem item = m_SelectedItem;
		if (m_bCustomizing) item = m_BuildWeapon;
		if (item) m_itemPreviewManager.SetPreviewItemFromPrefab(m_wItemPreview, item.GetPrefab(), m_PreviewAttributes, true);
	}

	protected bool SpawnPreviewBuild(ResourceName weaponPrefab, array<ref RL_BaseShopItem> attachments)
	{
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		if (m_character) spawnParams.Transform[3] = m_character.GetOrigin() + PREVIEW_SPAWN_OFFSET;

		m_PreviewEntity = RL_Utils.SpawnEntityPrefabLocal(weaponPrefab, spawnParams);
		if (!m_PreviewEntity) return false;
		FreezePreviewEntity(m_PreviewEntity);

		foreach (RL_BaseShopItem attachment : attachments)
		{
			IEntity attachmentEntity = RL_Utils.SpawnEntityPrefabLocal(attachment.GetPrefab(), spawnParams);
			if (!attachmentEntity) continue;
			FreezePreviewEntity(attachmentEntity);
			m_aPreviewAttachments.Insert(attachmentEntity);
		}
		RL_ItemShopWeaponBuild.FitPreviewAttachments(m_PreviewEntity, m_aPreviewAttachments);
		return true;
	}

	protected void FreezePreviewEntity(IEntity entity)
	{
		Physics physics = entity.GetPhysics();
		if (!physics) return;
		physics.SetInteractionLayer(EPhysicsLayerDefs.CharNoCollide);
		physics.SetActive(ActiveState.INACTIVE);
	}

	protected void DeletePreviewEntities()
	{
		foreach (IEntity attachmentEntity : m_aPreviewAttachments)
		{
			// Fitted attachments are children of the weapon and go with it.
			if (attachmentEntity && !attachmentEntity.GetParent()) SCR_EntityHelper.DeleteEntityAndChildren(attachmentEntity);
		}
		m_aPreviewAttachments.Clear();
		if (m_PreviewEntity) SCR_EntityHelper.DeleteEntityAndChildren(m_PreviewEntity);
		m_PreviewEntity = null;
	}

	protected PreviewRenderAttributes FindPreviewAttributes(IEntity entity)
	{
		if (!entity) return null;
		InventoryItemComponent itemComp = InventoryItemComponent.Cast(entity.FindComponent(InventoryItemComponent));
		if (!itemComp) return null;
		ItemAttributeCollection collection = itemComp.GetAttributes();
		if (!collection) return null;
		return PreviewRenderAttributes.Cast(collection.FindAttribute(PreviewRenderAttributes));
	}

	protected void ResetPreviewCamera()
	{
		if (m_PreviewInput) m_PreviewInput.Reset(m_PreviewAttributes);
	}

	protected array<ref RL_BaseShopItem> GetCompatibleGear(ResourceName weaponPrefab)
	{
		array<ref RL_BaseShopItem> gear = {};
		if (weaponPrefab.IsEmpty()) return gear;

		array<typename> weaponMagWells = {};
		array<typename> weaponAttachSlots = {};
		RL_ShopUtils.GetWeaponCompatibilityData(weaponPrefab, weaponMagWells, weaponAttachSlots);

		if (!weaponMagWells.IsEmpty())
		{
			foreach (RL_BaseShopItem magazine : m_aMagazineItems)
			{
				typename wellType;
				if (m_mMagazineWellTypes.Find(magazine.GetPrefab(), wellType) && weaponMagWells.Contains(wellType))
					gear.Insert(magazine);
			}
		}

		if (!weaponAttachSlots.IsEmpty())
		{
			foreach (RL_BaseShopItem attachment : m_aAttachmentItems)
			{
				typename attachType;
				if (m_mAttachmentTypes.Find(attachment.GetPrefab(), attachType) && IsAttachmentCompatible(attachType, weaponAttachSlots))
					gear.Insert(attachment);
			}
		}

		return gear;
	}

	protected bool IsAttachmentCompatible(typename attachmentType, array<typename> weaponSlotTypes)
	{
		if (!attachmentType || !weaponSlotTypes) return false;
		foreach (typename slotType : weaponSlotTypes)
		{
			if (RL_ItemShopWeaponBuild.IsCompatible(attachmentType, slotType)) return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Customize
	//------------------------------------------------------------------------------------------------
	//! Slots on the weapon that at least one attachment sold here fits, with those options.
	protected int GetBuildSlots(RL_BaseShopItem weapon, out array<typename> outSlotTypes, out array<ref array<ref RL_BaseShopItem>> outOptions)
	{
		outSlotTypes = {};
		outOptions = {};
		if (!weapon || !RL_ItemShopWeaponBuild.IsWeaponCategory(weapon.GetCategory())) return 0;

		foreach (typename slotType : RL_ItemShopWeaponBuild.GetSlotTypes(weapon.GetPrefab()))
		{
			array<ref RL_BaseShopItem> options = {};
			foreach (RL_BaseShopItem attachment : m_aAttachmentItems)
			{
				typename attachType;
				if (m_mAttachmentTypes.Find(attachment.GetPrefab(), attachType) && RL_ItemShopWeaponBuild.IsCompatible(attachType, slotType))
					options.Insert(attachment);
			}
			if (options.IsEmpty()) continue;
			outSlotTypes.Insert(slotType);
			outOptions.Insert(options);
		}
		return outSlotTypes.Count();
	}

	protected bool CanCustomize(RL_BaseShopItem item)
	{
		array<typename> slotTypes;
		array<ref array<ref RL_BaseShopItem>> options;
		return GetBuildSlots(item, slotTypes, options) > 0;
	}

	protected void OnCustomizeAction(SCR_InputButtonComponent btn)
	{
		if (m_bCustomizing || m_bTxnPending || m_bInspecting || !AcceptAction("favourite")) return;
		if (RejectIfLocked(m_SelectedItem)) return;
		OpenCustomize(m_SelectedItem);
	}

	protected void OpenCustomize(RL_BaseShopItem weapon)
	{
		array<typename> slotTypes;
		array<ref array<ref RL_BaseShopItem>> options;
		if (GetBuildSlots(weapon, slotTypes, options) < 1)
		{
			RL_Utils.Notify("No attachments sold here fit this weapon.", "SHOP", 4, RL_NotificationType.WARNING);
			return;
		}

		ClearSlotRows();
		m_bCustomizing = true;
		m_BuildWeapon = weapon;
		SetText(m_wCustomizeWeaponName, GetCachedDisplayName(weapon.GetPrefab()));

		map<string, int> labelUses = new map<string, int>();
		foreach (int slotIndex, typename slotType : slotTypes)
		{
			Widget row = GetGame().GetWorkspace().CreateWidgets(SLOT_ROW_LAYOUT, m_wSlotList);
			if (!row)
			{
				Print("[RL_ItemShopUI] Failed to create slot row from " + SLOT_ROW_LAYOUT, LogLevel.ERROR);
				break;
			}

			string label = RL_ItemShopWeaponBuild.GetSlotLabel(slotType);
			int uses = labelUses.Get(label) + 1;
			labelUses.Set(label, uses);
			if (uses > 1) label = string.Format("%1 %2", label, uses);
			label.ToUpper();
			TextWidget labelWidget = TextWidget.Cast(row.FindAnyWidget("SlotLabel"));
			if (labelWidget) labelWidget.SetText(label);

			SCR_ComboBoxComponent combo = SCR_ComboBoxComponent.GetComboBoxComponent("SlotCombo", row);
			if (!combo)
			{
				row.RemoveFromHierarchy();
				continue;
			}
			combo.AddItem("None");
			foreach (RL_BaseShopItem option : options[slotIndex])
			{
				string optionLabel = string.Format("%1  (+%2)", GetCachedDisplayName(option.GetPrefab()), RL_Utils.FormatMoney(option.GetPrice()));
				if (IsLocked(option)) optionLabel = string.Format("%1  (Donator %2)", GetCachedDisplayName(option.GetPrefab()), option.GetDonatorLevel());
				combo.AddItem(optionLabel);
			}
			combo.SetCurrentItem(0, false, false, false);
			combo.m_OnChanged.Insert(OnSlotChanged);

			m_aSlotCombos.Insert(combo);
			m_aSlotOptions.Insert(options[slotIndex]);
			m_aSlotSelection.Insert(0);
		}

		if (m_wCustomizeEmpty) m_wCustomizeEmpty.SetVisible(m_aSlotCombos.IsEmpty());
		ApplyLayoutState();
		UpdateBuild(true);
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

		int previous = m_aSlotSelection[slot];
		if (index > 0 && index <= m_aSlotOptions[slot].Count() && RejectIfLocked(m_aSlotOptions[slot][index - 1]))
		{
			combo.SetCurrentItem(previous, false, false, false);
			return;
		}
		m_aSlotSelection[slot] = index;

		// Same rule the server applies: every chosen part needs its own compatible slot.
		if (!IsBuildFittable())
		{
			m_aSlotSelection[slot] = previous;
			combo.SetCurrentItem(previous, false, false, false);
			RL_Utils.Notify("That attachment conflicts with another part on this build.", "SHOP", 4, RL_NotificationType.WARNING);
			return;
		}
		UpdateBuild(true);
	}

	protected array<ref RL_BaseShopItem> GetBuildAttachments()
	{
		array<ref RL_BaseShopItem> attachments = {};
		foreach (int slot, int selection : m_aSlotSelection)
		{
			if (selection > 0 && selection <= m_aSlotOptions[slot].Count())
				attachments.Insert(m_aSlotOptions[slot][selection - 1]);
		}
		return attachments;
	}

	protected bool IsBuildFittable()
	{
		if (!m_BuildWeapon) return false;
		array<typename> attachmentTypes = {};
		foreach (RL_BaseShopItem attachment : GetBuildAttachments())
		{
			typename attachType;
			if (!m_mAttachmentTypes.Find(attachment.GetPrefab(), attachType)) return false;
			attachmentTypes.Insert(attachType);
		}
		if (attachmentTypes.IsEmpty()) return true;
		array<int> slotIndices;
		return RL_ItemShopWeaponBuild.AssignToSlots(RL_ItemShopWeaponBuild.GetSlotTypes(m_BuildWeapon.GetPrefab()), attachmentTypes, slotIndices);
	}

	protected void UpdateBuild(bool refreshPreview)
	{
		if (!m_BuildWeapon) return;
		array<ref RL_BaseShopItem> attachments = GetBuildAttachments();
		int total = m_BuildWeapon.GetPrice();
		foreach (RL_BaseShopItem attachment : attachments) total += attachment.GetPrice();
		SetText(m_wBuildPriceValue, RL_Utils.FormatMoney(total));
		if (refreshPreview) ShowPreview(m_BuildWeapon, attachments);
	}

	protected void OnDoneAction(SCR_InputButtonComponent btn)
	{
		if (!m_bCustomizing || !m_BuildWeapon || !AcceptAction("favourite")) return;
		if (!IsBuildFittable()) return;

		RL_ItemShopCartEntry entry = new RL_ItemShopCartEntry();
		entry.m_Item = m_BuildWeapon;
		entry.m_iQuantity = 1;
		foreach (RL_BaseShopItem attachment : GetBuildAttachments()) entry.m_aAttachments.Insert(attachment);

		if (AddCartEntry(entry))
			RL_Utils.Notify(string.Format("Added %1 build to your cart.", GetCachedDisplayName(m_BuildWeapon.GetPrefab())), "SHOP", 3);
		CloseCustomize();
	}

	protected void CloseCustomize()
	{
		if (!m_bCustomizing) return;
		m_bCustomizing = false;
		m_BuildWeapon = null;
		ClearSlotRows();
		ApplyLayoutState();
		ShowPreview(m_SelectedItem, null);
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
		m_aSlotOptions.Clear();
		m_aSlotSelection.Clear();
		RemoveAllChildren(m_wSlotList);
	}

	//------------------------------------------------------------------------------------------------
	// Quantity
	//------------------------------------------------------------------------------------------------
	protected void OnQuantityUp(SCR_InputButtonComponent btn)
	{
		SetQuantity(GetQuantitySafe() + 1);
	}

	protected void OnQuantityDown(SCR_InputButtonComponent btn)
	{
		SetQuantity(GetQuantitySafe() - 1);
	}

	// Signature of SCR_EditBoxComponent.m_OnChanged: (SCR_EditBoxComponent comp, string text)
	protected void OnQuantityTextChanged(SCR_EditBoxComponent editBox, string text)
	{
		UpdateActionButtons();
	}

	protected void SetQuantity(int quantity)
	{
		quantity = Math.ClampInt(quantity, 1, SCR_ChimeraCharacter.ITEM_SHOP_MAX_BUY_QUANTITY);
		if (m_wQuantityInput) m_wQuantityInput.SetValue(quantity.ToString());
	}

	protected int GetQuantitySafe()
	{
		if (!m_wQuantityInput) return 1;
		return Math.ClampInt(m_wQuantityInput.GetValue().ToInt(), 1, SCR_ChimeraCharacter.ITEM_SHOP_MAX_BUY_QUANTITY);
	}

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
		bool buyable = item && item.GetPrice() > 0 && !locked;
		bool sellable = item && item.GetSellPrice() > 0 && !locked;

		if (m_wAddToCartButton) m_wAddToCartButton.SetEnabled(idle && buyable);
		if (m_wCustomizeButton) m_wCustomizeButton.SetEnabled(idle && buyable && CanCustomize(item));
		if (m_wSellButton) m_wSellButton.SetEnabled(idle && sellable);
		if (m_wSellAllButton) m_wSellAllButton.SetEnabled(idle && sellable);
		if (m_wQuantityDownButton) m_wQuantityDownButton.SetEnabled(!m_bCustomizing);
		if (m_wQuantityUpButton) m_wQuantityUpButton.SetEnabled(!m_bCustomizing);
		if (m_buyButton) m_buyButton.SetEnabled(idle && !IsCheckoutCoolingDown() && (!m_aCart.IsEmpty() || buyable));
	}

	//------------------------------------------------------------------------------------------------
	// Cart
	//------------------------------------------------------------------------------------------------
	protected void OnAddToCart(SCR_InputButtonComponent btn)
	{
		if (m_bCustomizing || m_bTxnPending || !AcceptAction("addToCart")) return;
		RL_BaseShopItem item = m_SelectedItem;
		if (!item || item.GetPrice() < 1)
		{
			RL_Utils.Notify("Select an item first.", "SHOP", 4, RL_NotificationType.ERROR);
			return;
		}
		if (RejectIfLocked(item)) return;

		RL_ItemShopCartEntry entry = new RL_ItemShopCartEntry();
		entry.m_Item = item;
		entry.m_iQuantity = GetQuantitySafe();
		if (AddCartEntry(entry)) SetQuantity(1);
	}

	//! Plain items merge with an existing line of the same item; builds are always their own line.
	protected bool AddCartEntry(RL_ItemShopCartEntry entry)
	{
		if (!entry || !entry.m_Item) return false;

		if (!entry.IsBuild())
		{
			foreach (RL_ItemShopCartEntry existing : m_aCart)
			{
				if (existing.IsBuild() || existing.m_Item.GetId() != entry.m_Item.GetId()) continue;
				int merged = existing.m_iQuantity + entry.m_iQuantity;
				if (merged > SCR_ChimeraCharacter.ITEM_SHOP_MAX_BUY_QUANTITY)
				{
					RL_Utils.Notify(string.Format("You can't buy more than %1 of one item at a time.", SCR_ChimeraCharacter.ITEM_SHOP_MAX_BUY_QUANTITY), "SHOP", 4, RL_NotificationType.ERROR);
					return false;
				}
				existing.m_iQuantity = merged;
				RefreshCart();
				PlayShopSound(SOUND_ADD_TO_CART);
				return true;
			}
		}

		if (m_aCart.Count() >= SCR_ChimeraCharacter.ITEM_SHOP_MAX_CART_LINES)
		{
			RL_Utils.Notify(string.Format("Your cart is full (%1 lines). Check out first.", SCR_ChimeraCharacter.ITEM_SHOP_MAX_CART_LINES), "SHOP", 4, RL_NotificationType.ERROR);
			return false;
		}
		if (CountCartEntries() + 1 + entry.m_aAttachments.Count() > SCR_ChimeraCharacter.ITEM_SHOP_MAX_CART_ENTRIES)
		{
			RL_Utils.Notify("Your cart is full. Check out first.", "SHOP", 4, RL_NotificationType.ERROR);
			return false;
		}

		m_aCart.Insert(entry);
		RefreshCart();
		PlayShopSound(SOUND_ADD_TO_CART);
		return true;
	}

	protected int CountCartEntries()
	{
		int entries;
		foreach (RL_ItemShopCartEntry entry : m_aCart) entries += 1 + entry.m_aAttachments.Count();
		return entries;
	}

	protected int GetCartTotal()
	{
		int total;
		foreach (RL_ItemShopCartEntry entry : m_aCart) total += entry.GetTotal();
		return total;
	}

	protected void RefreshCart()
	{
		ClearCartWidgets();

		foreach (int i, RL_ItemShopCartEntry entry : m_aCart)
		{
			if (!m_wCartList) break;
			Widget lineWidget = GetGame().GetWorkspace().CreateWidgets(CART_LINE_LAYOUT, m_wCartList);
			if (!lineWidget)
			{
				Print("[RL_ItemShopUI] Failed to create cart line from " + CART_LINE_LAYOUT, LogLevel.ERROR);
				break;
			}
			RL_ItemShopCartLineComponent line = RL_ItemShopCartLineComponent.Cast(lineWidget.FindHandler(RL_ItemShopCartLineComponent));
			if (!line)
			{
				lineWidget.RemoveFromHierarchy();
				continue;
			}

			string name = GetCachedDisplayName(entry.m_Item.GetPrefab());
			if (entry.m_iQuantity > 1) name = string.Format("%1  x%2", name, entry.m_iQuantity);
			string detail;
			foreach (int a, RL_BaseShopItem attachment : entry.m_aAttachments)
			{
				if (a > 0) detail += ", ";
				detail += GetCachedDisplayName(attachment.GetPrefab());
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
		if (m_wCartTotalValue)
		{
			if (lines == 0) m_wCartTotalValue.SetText("$0");
			else m_wCartTotalValue.SetText(RL_Utils.FormatMoney(GetCartTotal()));
		}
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
		if (m_aCartLines.IsEmpty())
		{
			FocusCard(m_iSelectedCard);
			return;
		}
		Widget lineRoot = m_aCartLines[Math.ClampInt(index, 0, m_aCartLines.Count() - 1)].GetRootWidget();
		if (lineRoot) GetGame().GetWorkspace().SetFocusedWidget(lineRoot);
	}

	//------------------------------------------------------------------------------------------------
	// Transactions (client intent only; the server decides)
	//------------------------------------------------------------------------------------------------
	//! Checkout (hold). With an empty cart, buys the selected item at the chosen quantity.
	override protected void OnPurchase(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_bCustomizing || m_character.IsSpamming()) return;
		if (RejectIfCheckoutCooling()) return;

		if (m_aCart.IsEmpty())
		{
			RL_BaseShopItem item = m_SelectedItem;
			if (!item || item.GetPrice() < 1)
			{
				RL_Utils.Notify("Your cart is empty.", "SHOP", 4, RL_NotificationType.ERROR);
				return;
			}
			if (RejectIfLocked(item)) return;
			RL_ItemShopCartEntry entry = new RL_ItemShopCartEntry();
			entry.m_Item = item;
			entry.m_iQuantity = GetQuantitySafe();
			if (!AddCartEntry(entry)) return;
		}

		int total = GetCartTotal();
		if (total > m_character.GetCash())
		{
			RL_Utils.Notify("You don't have enough cash for this cart.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		array<int> itemIds = {};
		array<int> quantities = {};
		array<int> parents = {};
		foreach (RL_ItemShopCartEntry cartEntry : m_aCart)
		{
			int weaponIndex = itemIds.Count();
			itemIds.Insert(cartEntry.m_Item.GetId());
			quantities.Insert(cartEntry.m_iQuantity);
			parents.Insert(-1);
			foreach (RL_BaseShopItem attachment : cartEntry.m_aAttachments)
			{
				itemIds.Insert(attachment.GetId());
				quantities.Insert(1);
				parents.Insert(weaponIndex);
			}
		}

		m_bCartCheckoutPending = true;
		SetPending(true);
		m_character.PurchaseCart(m_iShopId, itemIds, quantities, parents);
	}

	protected void OnSell(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_bCustomizing || m_character.IsSpamming()) return;

		RL_BaseShopItem shopItem = m_SelectedItem;
		if (!shopItem || RejectIfLocked(shopItem)) return;
		if (shopItem.GetSellPrice() < 1)
		{
			RL_Utils.Notify("You can't sell this item here.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		int quantity = GetQuantitySafe();
		if (RL_InventoryUtils.GetAmount(m_character, shopItem.GetPrefab()) < quantity)
		{
			RL_Utils.Notify("You don't have this many items to sell.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		SetPending(true);
		m_character.SellItems(m_iShopId, shopItem.GetId(), shopItem.GetPrefab(), quantity);
	}

	protected void OnSellAll(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_bCustomizing || m_character.IsSpamming()) return;

		RL_BaseShopItem shopItem = m_SelectedItem;
		if (!shopItem || RejectIfLocked(shopItem)) return;
		if (shopItem.GetSellPrice() < 1)
		{
			RL_Utils.Notify("You can't sell this item here.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		if (RL_InventoryUtils.GetAmount(m_character, shopItem.GetPrefab()) < 1)
		{
			RL_Utils.Notify("You don't have any of these items to sell.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		SetPending(true);
		m_character.SellAllItems(m_iShopId, shopItem.GetId(), shopItem.GetPrefab());
	}

	override protected void OnTxnResult(bool success, bool selling)
	{
		bool wasCheckout = m_bCartCheckoutPending;
		m_bCartCheckoutPending = false;
		SetPending(false);
		UpdatePlayerCash();
		if (!success) return;
		if (wasCheckout && !selling)
		{
			m_aCart.Clear();
			RefreshCart();
			PlayShopSound(SOUND_CHECKOUT);
			StartCheckoutCooldown();
		}
		SetQuantity(1);
	}

	override protected void OnPendingTimeout()
	{
		if (!m_bTxnPending) return;
		m_bCartCheckoutPending = false;
		SetPending(false);
	}

	protected int GetDisplaySellPrice(RL_BaseShopItem item)
	{
		int sellPrice = RL_ShopUtils.CalculateDynamicSellPrice(item, RL_ShopUtils.GetCurrentPlayerCount(), RL_Utils.GetPoliceOnlineCount());
		if (sellPrice <= 0) sellPrice = item.GetSellPrice();
		return sellPrice;
	}
}
