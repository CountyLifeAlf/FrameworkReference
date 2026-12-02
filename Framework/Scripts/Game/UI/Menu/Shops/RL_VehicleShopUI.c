// Vehicle dealership on the shared shop shell (RL_ShopMenuBase): brand tabs, search,
// card rail, spotlight preview (the real prefab spawned into our own preview world,
// lit by BI's inventory studio environment, camera placed above/front-side and fitted
// to the vehicle; rotate/zoom, inspect), specs and hold-to-buy from the bank. One
// vehicle at a time. Presentation only: the server derives the buyer and the shop,
// re-checks the price, donator level and bank balance (see RpcAsk_PurchaseVehicle /
// RL_VehiclePurchaseHelper).
class RL_VehicleShopUI : RL_ShopMenuBase
{

	protected static const ResourceName CARD_LAYOUT = "{AF8C34F167616786}UI/Layouts/Shops/VehicleShop_Card.layout";
	// Vehicle studio with a soft, neutral-cool key light and restrained reflections.
	protected static const ResourceName STUDIO_WORLD = "{B4249C4A648430E4}Prefabs/UI/Shops/RL_VehicleStudioWorld.et";
	// Camera sits above and to the front-right, looking down at the vehicle's centre.
	protected static const vector STUDIO_VIEW_DIRECTION = "0.72 0.42 0.55";
	// Distance in multiples of the vehicle's bounding-box diagonal.
	protected static const float STUDIO_DISTANCE_MULTIPLIER = 0.95;
	// The shared zoom input is FOV-style (negative = in); the preview zooms by distance.
	protected static const float ZOOM_INPUT_SCALE = 1.0;

	protected TextWidget m_wSelectedBuyValue;
	protected TextWidget m_wUnitPriceValue;
	protected TextWidget m_wBankValue;
	protected TextWidget m_wAfterValue;
	protected TextWidget m_wStatClass;
	protected TextWidget m_wStatSeats;
	protected TextWidget m_wStatHorsepower;
	protected TextWidget m_wStatTorque;
	protected TextWidget m_wStatRedline;
	protected TextWidget m_wStatGears;
	protected TextWidget m_wStatFuelTank;

	override void OnMenuOpen()
	{
		// This shop drives the preview camera itself (shared rotate/zoom input).
		m_bPreviewBuiltInInput = false;
		super.OnMenuOpen();
		if (m_previewManager) m_previewManager.SetStudioMode(STUDIO_WORLD, STUDIO_VIEW_DIRECTION, STUDIO_DISTANCE_MULTIPLIER);

		m_wSelectedBuyValue = TextWidget.Cast(m_wRoot.FindAnyWidget("selectedBuyValue"));
		m_wUnitPriceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("unitPriceValue"));
		m_wBankValue = TextWidget.Cast(m_wRoot.FindAnyWidget("bankValue"));
		m_wAfterValue = TextWidget.Cast(m_wRoot.FindAnyWidget("cartTotalValue"));
		m_wStatClass = TextWidget.Cast(m_wRoot.FindAnyWidget("statClass"));
		m_wStatSeats = TextWidget.Cast(m_wRoot.FindAnyWidget("statSeats"));
		m_wStatHorsepower = TextWidget.Cast(m_wRoot.FindAnyWidget("statHorsepower"));
		m_wStatTorque = TextWidget.Cast(m_wRoot.FindAnyWidget("statTorque"));
		m_wStatRedline = TextWidget.Cast(m_wRoot.FindAnyWidget("statRedline"));
		m_wStatGears = TextWidget.Cast(m_wRoot.FindAnyWidget("statGears"));
		m_wStatFuelTank = TextWidget.Cast(m_wRoot.FindAnyWidget("statFuelTank"));

		ShowSelection(null);
		SetPending(false);
		ApplyLayoutState();
		UpdatePlayerCash();
	}

	override void SetEntities(IEntity owner, IEntity player)
	{
		super.SetEntities(owner, player);
		m_spawnComponent = RL_Comp<RL_VehicleSystemComponent>.Find(owner);
		if (m_character)
		{
			m_character.GetOnVehicleMakeCounts().Insert(OnVehicleMakeCounts);
			m_character.RequestVehicleMakeCounts();
		}
	}

	override void OnMenuClose()
	{
		if (m_character) m_character.GetOnVehicleMakeCounts().Remove(OnVehicleMakeCounts);
		super.OnMenuClose();
	}

	//------------------------------------------------------------------------------------------------
	// Owned-vehicle limit per make (RL_VehicleOwnershipLimit). The server sends the counts when the dealership
	// opens; the menu shows them and refuses at the limit. The server checks again on purchase.
	//------------------------------------------------------------------------------------------------
	protected bool AppliesLimit(RL_BaseShopItem item)
	{
		if (!item || !m_character || !m_character.HasVehicleMakeCounts()) return false;
		return RL_VehicleOwnershipLimit.Applies(m_character, RL_VehicleClassification.GetMake(item.GetPrefab()));
	}

	protected bool IsAtOwnLimit(RL_BaseShopItem item)
	{
		if (!AppliesLimit(item)) return false;
		return m_character.GetVehicleMakeCount(RL_VehicleClassification.GetMake(item.GetPrefab())) >= RL_VehicleOwnershipLimit.MAX_PER_MAKE;
	}

	protected string ClassText(RL_BaseShopItem item)
	{
		string text = RL_VehicleClassification.CategoryLabel(RL_VehicleClassification.GetCategory(item.GetPrefab()));
		if (!AppliesLimit(item)) return text;
		int ownedCount = m_character.GetVehicleMakeCount(RL_VehicleClassification.GetMake(item.GetPrefab()));
		return text + "  -  " + ownedCount + "/" + RL_VehicleOwnershipLimit.MAX_PER_MAKE + " owned";
	}

	protected void OnVehicleMakeCounts()
	{
		if (!m_SelectedItem) return;
		SetText(m_wStatClass, ClassText(m_SelectedItem));
		UpdateActionButtons();
	}

	// The shared shell builds everything from OnShopLoaded; the legacy list isn't used.
	override void FillShop()
	{
	}

	override protected void BuildCatalog()
	{
		super.BuildCatalog();

		// Prefer a non-donator vehicle when opening a category. Keep the inherited
		// alphabetical order within each group, including donor-only categories.
		for (int i = 0; i < m_mItemsByCategory.Count(); i++)
		{
			array<ref RL_BaseShopItem> items = m_mItemsByCategory.GetElement(i);
			array<ref RL_BaseShopItem> ordered = {};
			array<ref RL_BaseShopItem> donatorItems = {};
			foreach (RL_BaseShopItem item : items)
			{
				if (item.IsDonatorItem()) donatorItems.Insert(item);
				else ordered.Insert(item);
			}
			foreach (RL_BaseShopItem donatorItem : donatorItems)
				ordered.Insert(donatorItem);
			for (int j = 0; j < ordered.Count(); j++)
				items[j] = ordered[j];
		}
	}

	//------------------------------------------------------------------------------------------------
	// Shop hooks
	//------------------------------------------------------------------------------------------------
	override protected ResourceName GetCardLayout()
	{
		return CARD_LAYOUT;
	}

	override protected string GetShopTitle()
	{
		return "VEHICLE DEALERSHIP";
	}

	// Tabs are the vehicle's make, read from its prefab (RL_VehicleClassification), not the listing's category.
	override protected int GetItemCategory(RL_BaseShopItem item)
	{
		return RL_VehicleClassification.GetMake(item.GetPrefab());
	}

	override protected int NormalizeCategory(int categoryId)
	{
		return RL_VehicleClassification.MakeGroup(categoryId);
	}

	override protected string GetCategoryLabel(int categoryId)
	{
		return RL_VehicleClassification.MakeLabel(categoryId);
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
	// Selection, specs and preview
	//------------------------------------------------------------------------------------------------
	override protected void ShowSelection(RL_BaseShopItem item)
	{
		super.ShowSelection(item);

		if (!item)
		{
			if (m_previewManager) m_previewManager.SetPreviewVisible(false);
			SetText(m_wSelectedBuyValue, "-");
			SetText(m_wUnitPriceValue, "-");
			ResetStats();
			UpdatePlayerCash();
			return;
		}

		SetText(m_wSelectedBuyValue, FormatPrice(item.GetPrice()));
		SetText(m_wUnitPriceValue, FormatPrice(item.GetPrice()));
		PreviewVehicle(item);
		SetText(m_wStatClass, ClassText(item));
		UpdatePlayerCash();
		UpdateActionButtons();
	}

	//! Spawns the real prefab (slot parts like wheels, doors and glass included) straight
	//! into the preview world; nothing is spawned in the game world. Specs are read from it.
	protected void PreviewVehicle(RL_BaseShopItem item)
	{
		ResourceName prefab = item.GetPrefab();
		IEntity previewEntity;
		if (m_previewManager && !prefab.IsEmpty())
		{
			m_previewManager.ConfigurePreviewFromPrefab(RL_PreviewDisplayMode.ITEM_VIEW, prefab);
			previewEntity = m_previewManager.GetPreviewEntity();
		}
		if (!previewEntity)
		{
			// Prefabs the engine refuses to create (e.g. duplicate components) end up here.
			PrintFormat("[RL_VehicleShopUI] No preview entity for %1", prefab);
			ResetStats();
			if (m_previewManager) m_previewManager.SetPreviewVisible(false);
			return;
		}

		ReadStats(previewEntity);
		m_previewManager.SetPreviewVisible(true);
	}

	protected void ReadStats(IEntity vehicle)
	{
		int seats = 0;
		BaseCompartmentManagerComponent compartmentManager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (compartmentManager)
		{
			array<BaseCompartmentSlot> compartments = {};
			compartmentManager.GetCompartments(compartments);
			seats = compartments.Count();
		}
		SetStat(m_wStatSeats, seats, seats.ToString());

		VehicleWheeledSimulation simulation = VehicleWheeledSimulation.Cast(vehicle.FindComponent(VehicleWheeledSimulation));
		if (simulation)
		{
			int horsepower = Math.Round(simulation.EngineGetPeakPower() / 0.7457);
			int torque = Math.Round(simulation.EngineGetPeakTorque());
			int rpm = Math.Round(simulation.EngineGetRPMMax());
			int gears = simulation.GearboxForwardGearsCount();
			// Engine values read 0 until the simulation has run; show "-" rather than 0.
			SetStat(m_wStatHorsepower, horsepower, string.Format("%1 hp", horsepower));
			SetStat(m_wStatTorque, torque, string.Format("%1 Nm", torque));
			SetStat(m_wStatRedline, rpm, string.Format("%1 rpm", FormatThousands(rpm)));
			SetStat(m_wStatGears, gears, string.Format("%1 forward", gears));
		}
		else
		{
			SetText(m_wStatHorsepower, "-");
			SetText(m_wStatTorque, "-");
			SetText(m_wStatRedline, "-");
			SetText(m_wStatGears, "-");
		}

		SCR_FuelManagerComponent fuel = SCR_FuelManagerComponent.Cast(vehicle.FindComponent(SCR_FuelManagerComponent));
		if (fuel)
		{
			int liters = Math.Round(fuel.GetTotalMaxFuel());
			SetStat(m_wStatFuelTank, liters, string.Format("%1 L", liters));
		}
		else SetText(m_wStatFuelTank, "-");
	}

	protected void SetStat(TextWidget widget, int value, string text)
	{
		if (value > 0) SetText(widget, text);
		else SetText(widget, "-");
	}

	protected void ResetStats()
	{
		SetText(m_wStatClass, "-");
		SetText(m_wStatSeats, "-");
		SetText(m_wStatHorsepower, "-");
		SetText(m_wStatTorque, "-");
		SetText(m_wStatRedline, "-");
		SetText(m_wStatGears, "-");
		SetText(m_wStatFuelTank, "-");
	}

	protected string FormatThousands(int value)
	{
		bool isNegative = value < 0;
		if (isNegative) value = Math.AbsInt(value);

		string raw = value.ToString();
		string result = "";
		int len = raw.Length();
		for (int i = 0; i < len; i++)
		{
			result = raw.Get(len - i - 1) + result;
			if ((i + 1) % 3 == 0 && i + 1 < len) result = "," + result;
		}

		if (isNegative) return "-" + result;
		return result;
	}

	//------------------------------------------------------------------------------------------------
	// Purchase (bank)
	//------------------------------------------------------------------------------------------------
	override protected void UpdatePlayerCash()
	{
		if (!m_character) return;
		int bank = m_character.GetBank();
		SetText(m_wPlayerCashValue, RL_Utils.FormatMoney(bank));
		SetText(m_wBankValue, RL_Utils.FormatMoney(bank));

		if (!m_SelectedItem || m_SelectedItem.GetPrice() < 1)
		{
			SetText(m_wAfterValue, "-");
			return;
		}
		int after = bank - m_SelectedItem.GetPrice();
		if (after < 0) SetText(m_wAfterValue, "Not enough");
		else SetText(m_wAfterValue, RL_Utils.FormatMoney(after));
	}

	override protected void UpdateActionButtons()
	{
		RL_BaseShopItem item = m_SelectedItem;
		bool buyable = item && item.GetPrice() > 0 && !IsLocked(item) && !IsAtOwnLimit(item);
		if (m_buyButton) m_buyButton.SetEnabled(!m_bTxnPending && buyable);
	}

	override protected void OnPurchase(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_bTxnPending || m_character.IsSpamming()) return;

		RL_BaseShopItem item = m_SelectedItem;
		if (!item || item.GetPrice() < 1)
		{
			RL_Utils.Notify("Select a vehicle first.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		if (RejectIfLocked(item)) return;
		if (IsAtOwnLimit(item))
		{
			RL_Utils.Notify(RL_VehicleOwnershipLimit.LimitMessage(RL_VehicleClassification.GetMake(item.GetPrefab())), "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		if (item.GetPrice() > m_character.GetBank())
		{
			RL_Utils.Notify("You don't have enough money in the bank.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}
		if (!m_spawnComponent)
		{
			RL_Utils.Notify("This dealership can't deliver vehicles right now, please make a bug report.", "SHOP", 5, RL_NotificationType.ERROR);
			return;
		}

		SetPending(true);
		m_character.PurchaseVehicle(m_iShopId, item.GetId());
	}

	override protected void OnTxnResult(bool success, bool selling)
	{
		SetPending(false);
		UpdatePlayerCash();
		// The server confirmed payment; the vehicle is garaged and spawning in the lot.
		if (success) CloseMenu();
	}
}
