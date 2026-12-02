//! Base of the seller's listing dialog (the government side uses the MDT-style menus). Presets are built in code on the vanilla configurable dialog and widget-library
//! layouts, so the feature needs no new .conf or .layout resources. Objects made with `new` don't get their
//! attribute defaults, so every preset field the dialog reads is set here.
//! Reforger 1.9.0.37 made SCR_ConfigurableDialogUiButtonPreset.m_sLabel protected with no setter; a subclass can still write it.
class RL_VehicleSaleDialogButtonPreset : SCR_ConfigurableDialogUiButtonPreset
{
	void SetLabel(string label)
	{
		m_sLabel = label;
	}
}

class RL_VehicleSaleDialog : SCR_ConfigurableDialogUi
{
	protected Widget m_wContentList;

	//------------------------------------------------------------------------------------------------
	protected static string DialogLayout() { return "{E6B607B27BCC1477}UI/layouts/Menus/Dialogs/ConfigurableDialog.layout"; }
	protected static string EditBoxLayout() { return "{0022F0B45ADBC5AC}UI/layouts/WidgetLibrary/EditBox/WLib_EditBox.layout"; }

	//------------------------------------------------------------------------------------------------
	protected static SCR_ConfigurableDialogUiPreset CreatePreset(string title, string message)
	{
		SCR_ConfigurableDialogUiPreset preset = new SCR_ConfigurableDialogUiPreset();
		preset.m_sLayout = DialogLayout();
		preset.m_sTitle = title;
		preset.m_sMessage = message;
		preset.m_bShowIcon = false;
		preset.m_aButtons = {};
		return preset;
	}

	//------------------------------------------------------------------------------------------------
	//! tag "confirm" and "cancel" are bound to OnConfirm/OnCancel by the base; other tags reach OnButtonPressed.
	protected static void AddButton(SCR_ConfigurableDialogUiPreset preset, string tag, string actionName, string label, EConfigurableDialogUiButtonAlign align)
	{
		RL_VehicleSaleDialogButtonPreset button = new RL_VehicleSaleDialogButtonPreset();
		button.m_sTag = tag;
		button.m_sActionName = actionName;
		button.SetLabel(label);
		button.m_eAlign = align;
		button.m_bShowButton = true;
		button.m_sSoundHovered = SCR_SoundEvent.SOUND_FE_BUTTON_HOVER;
		button.m_sSoundClicked = SCR_SoundEvent.CLICK;
		preset.m_aButtons.Insert(button);
	}

	//------------------------------------------------------------------------------------------------
	//! Hold A / hold Enter (MenuSelectHold), as in the vanilla password and save-name dialogs. DialogConfirm fired on a
	//! tap of A wherever the focus was, so a controller listed at the prefilled floor and could never reach the boxes.
	protected static void AddConfirmButton(SCR_ConfigurableDialogUiPreset preset, string label)
	{
		AddButton(preset, BUTTON_CONFIRM, "MenuSelectHold", label, EConfigurableDialogUiButtonAlign.RIGHT);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddCancelButton(SCR_ConfigurableDialogUiPreset preset, string label)
	{
		AddButton(preset, BUTTON_CANCEL, "MenuBack", label, EConfigurableDialogUiButtonAlign.LEFT);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Show(SCR_ConfigurableDialogUiPreset preset, RL_VehicleSaleDialog dialog)
	{
		return CreateByPreset(preset, dialog) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! A vertical list inside the dialog's content area for the controls.
	protected Widget GetContentList()
	{
		if (m_wContentList) return m_wContentList;

		Widget container = GetContentWidget(GetRootWidget());
		if (!container) return null;

		m_wContentList = GetGame().GetWorkspace().CreateWidget(WidgetType.VerticalLayoutWidgetTypeID, WidgetFlags.VISIBLE, Color.FromInt(Color.WHITE), 0, container);
		if (m_wContentList) AlignableSlot.SetHorizontalAlign(m_wContentList, LayoutHorizontalAlign.Stretch);
		return m_wContentList;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_EditBoxComponent AddEditBox(string label)
	{
		Widget list = GetContentList();
		if (!list) return null;

		Widget w = GetGame().GetWorkspace().CreateWidgets(EditBoxLayout(), list);
		if (!w)
		{
			Print("[RL_VehicleSaleDialog] Edit box layout did not load: " + EditBoxLayout(), LogLevel.ERROR);
			return null;
		}

		SCR_EditBoxComponent editBox = SCR_EditBoxComponent.Cast(w.FindHandler(SCR_EditBoxComponent));
		if (editBox) editBox.SetLabel(label);
		return editBox;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetButtonEnabled(string tag, bool enabled)
	{
		SCR_InputButtonComponent button = FindButton(tag);
		if (button) button.SetEnabled(enabled);
	}

	//------------------------------------------------------------------------------------------------
	//! Subclasses re-render their message when a box changes or the price is stepped.
	protected void OnFieldsChanged()
	{
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		if (m_PriceBox) m_PriceBox.m_OnTextChange.Remove(OnPriceTextChanged);
		RemoveAdBoxListeners();
		RemovePriceStepListeners();
		if (s_FinesDialog == this) s_FinesDialog = null;
		GetGame().GetCallqueue().Remove(RetryFines);
		super.OnMenuClose();
	}

	//------------------------------------------------------------------------------------------------
	// Unpaid fines (Blake 2026-11-08), shared by the vehicle and house listing dialogs: the seller's unpaid tickets are
	// paid from what the sale pays them, and a sale that doesn't cover them waits until they pay down at the DMV.
	// Feedback only: the listing check and the backend's transfer check the fines again.
	//------------------------------------------------------------------------------------------------
	protected static RL_VehicleSaleDialog s_FinesDialog;
	protected bool m_bFinesKnown;
	protected bool m_bFinesFailed;
	protected bool m_bFinesRetried;	// the server answers one fines check per second: an unknown answer is asked once more
	protected int m_iFines;

	//------------------------------------------------------------------------------------------------
	//! Asks the server for this player's unpaid fines; OnSaleFines answers.
	protected void RequestFines()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
		{
			m_bFinesFailed = true;
			return;
		}
		s_FinesDialog = this;
		character.RequestSaleFines();
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client, from RpcDo_SaleFines.
	static void OnSaleFines(bool known, int total)
	{
		RL_VehicleSaleDialog dialog = s_FinesDialog;
		if (!dialog) return;
		if (!known && !dialog.m_bFinesRetried)
		{
			dialog.m_bFinesRetried = true;
			GetGame().GetCallqueue().CallLater(dialog.RetryFines, 1500, false);
			return;
		}
		dialog.m_bFinesKnown = known;
		dialog.m_bFinesFailed = !known;
		dialog.m_iFines = total;
		dialog.OnFieldsChanged();
	}

	protected void RetryFines()
	{
		if (s_FinesDialog == this) RequestFines();
	}

	//------------------------------------------------------------------------------------------------
	//! sellerNet: what the sale pays the seller after the title fee. The fines are known and it covers them.
	protected bool FinesAllowListing(int sellerNet)
	{
		return m_bFinesKnown && m_iFines <= sellerNet;
	}

	//------------------------------------------------------------------------------------------------
	//! The fines part of the message. sellerNet: what the sale pays the seller after the title fee, or -1 while the
	//! typed price isn't valid.
	protected string GetFinesMessage(int sellerNet)
	{
		if (m_bFinesFailed) return "\nYour unpaid fines couldn't be checked. Close this and try again.";
		if (!m_bFinesKnown) return "\nChecking your unpaid fines...";
		if (m_iFines <= 0) return "\nUnpaid fines: none. Tickets you get before the transfer are paid from the sale first.";

		string text = "\nUnpaid fines: " + RL_Utils.FormatMoney(m_iFines) + ", paid from the sale when the title transfers (plus any new tickets).";
		if (sellerNet < 0) return text;
		if (m_iFines > sellerNet)
			return text + "\nThat's more than the sale pays you (" + RL_Utils.FormatMoney(sellerNet) + "). Pay " + RL_Utils.FormatMoney(m_iFines - sellerNet) + " of them at the DMV, or raise the price.";
		return text + "\nYou receive " + RL_Utils.FormatMoney(sellerNet - m_iFines) + " after the fee and fines. Listing means you accept this.";
	}

	//------------------------------------------------------------------------------------------------
	//! "Accept fines and list" while there are fines to accept.
	protected void UpdateConfirmLabel()
	{
		SCR_InputButtonComponent button = FindButton(BUTTON_CONFIRM);
		if (!button) return;
		if (m_bFinesKnown && m_iFines > 0)
			button.SetLabel("Accept fines and list");
		else
			button.SetLabel("List for sale");
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuFocusGained()
	{
		super.OnMenuFocusGained();
		if (m_PriceBox && !GetGame().GetWorkspace().GetFocusedWidget()) FocusPriceBox();
	}

	//------------------------------------------------------------------------------------------------
	// Asking price, shared by the vehicle and house listing dialogs. Controller: the boxes are focused and linked
	// for the D-pad, a tap of A types in the focused box (the system keyboard on console), D-pad left/right and
	// LB/RB step the price, and holding A lists. A controller on PC has no on-screen keyboard, so the steps are its
	// only way to set a price.
	//------------------------------------------------------------------------------------------------
	protected SCR_EditBoxComponent m_PriceBox;
	protected int m_iPriceFloor;
	protected int m_iPriceStepSmall;
	protected int m_iPriceStepLarge;

	protected static const int PRICE_STEP_SMALL_PERCENT = 1;
	protected static const int PRICE_STEP_LARGE_PERCENT = 10;
	protected static const string FIELD_NAME_PREFIX = "RL_SaleField";

	//------------------------------------------------------------------------------------------------
	//! The asking-price box, filled with the current listing price or else the floor. originalPrice is what the
	//! owner paid; the floor and the steps come from it.
	protected void AddPriceBox(int originalPrice, int currentPrice)
	{
		m_iPriceFloor = RL_VehicleSaleRules.MinPrice(originalPrice);
		m_iPriceStepSmall = PriceStep(originalPrice, PRICE_STEP_SMALL_PERCENT);
		m_iPriceStepLarge = PriceStep(originalPrice, PRICE_STEP_LARGE_PERCENT);

		m_PriceBox = AddEditBox("Asking price ($)");
		if (!m_PriceBox) return;

		if (currentPrice > 0)
			m_PriceBox.SetValue(currentPrice.ToString());
		else
			m_PriceBox.SetValue(m_iPriceFloor.ToString());
		m_PriceBox.m_OnTextChange.Insert(OnPriceTextChanged);
	}

	//------------------------------------------------------------------------------------------------
	//! percent of the original price, rounded up to $100.
	protected static int PriceStep(int originalPrice, int percent)
	{
		int step = (originalPrice / 100) * percent;
		step = ((step + 99) / 100) * 100;
		if (step < 100) step = 100;
		return step;
	}

	//------------------------------------------------------------------------------------------------
	protected int GetTypedPrice()
	{
		if (!m_PriceBox) return -1;
		return RL_VehicleSaleRules.ParsePrice(m_PriceBox.GetValue());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPriceTextChanged(string text)
	{
		OnFieldsChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Call after the last box is added: links the D-pad through the boxes, focuses the price box and starts the
	//! controller price steps.
	protected void FinishFields()
	{
		if (!m_PriceBox) return;

		array<SCR_EditBoxComponent> boxes = {m_PriceBox};
		if (m_AdTitleBox) boxes.Insert(m_AdTitleBox);
		if (m_AdDescriptionBox) boxes.Insert(m_AdDescriptionBox);
		if (m_AdLocationBox) boxes.Insert(m_AdLocationBox);

		// Every WLib edit box root is called "EditBoxRoot"; explicit navigation needs unique names.
		for (int i = 0; i < boxes.Count(); i++)
		{
			Widget root = boxes[i].GetRootWidget();
			if (root) root.SetName(FIELD_NAME_PREFIX + i);
		}

		int last = boxes.Count() - 1;
		for (int i = 0; i <= last; i++)
		{
			// Explicit initializers: Enforce doesn't reset a loop local that is declared without one.
			string up = string.Empty;
			if (i > 0) up = FIELD_NAME_PREFIX + (i - 1);
			string down = string.Empty;
			if (i < last) down = FIELD_NAME_PREFIX + (i + 1);

			// The root takes focus and hands it to its inner EditBox widget, which then holds it.
			SetFieldNavigation(boxes[i].GetRootWidget(), up, down);
			SetFieldNavigation(boxes[i].GetEditBoxWidget(), up, down);
		}

		FocusPriceBox();

		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("MenuLeft", EActionTrigger.DOWN, OnPriceStepDown);
		input.AddActionListener("MenuRight", EActionTrigger.DOWN, OnPriceStepUp);
		input.AddActionListener("MenuTabLeft", EActionTrigger.DOWN, OnPriceStepDownLarge);
		input.AddActionListener("MenuTabRight", EActionTrigger.DOWN, OnPriceStepUpLarge);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetFieldNavigation(Widget w, string upName, string downName)
	{
		if (!w) return;
		SetNavigationRule(w, WidgetNavigationDirection.UP, upName);
		SetNavigationRule(w, WidgetNavigationDirection.DOWN, downName);
		w.SetNavigation(WidgetNavigationDirection.LEFT, WidgetNavigationRuleType.STOP, "");
		w.SetNavigation(WidgetNavigationDirection.RIGHT, WidgetNavigationRuleType.STOP, "");
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetNavigationRule(notnull Widget w, WidgetNavigationDirection direction, string targetName)
	{
		if (targetName.IsEmpty())
			w.SetNavigation(direction, WidgetNavigationRuleType.STOP, "");
		else
			w.SetNavigation(direction, WidgetNavigationRuleType.EXPLICIT, targetName);
	}

	//------------------------------------------------------------------------------------------------
	protected void FocusPriceBox()
	{
		if (m_PriceBox && m_PriceBox.GetRootWidget()) GetGame().GetWorkspace().SetFocusedWidget(m_PriceBox.GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	protected void RemovePriceStepListeners()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input) return;
		input.RemoveActionListener("MenuLeft", EActionTrigger.DOWN, OnPriceStepDown);
		input.RemoveActionListener("MenuRight", EActionTrigger.DOWN, OnPriceStepUp);
		input.RemoveActionListener("MenuTabLeft", EActionTrigger.DOWN, OnPriceStepDownLarge);
		input.RemoveActionListener("MenuTabRight", EActionTrigger.DOWN, OnPriceStepUpLarge);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPriceStepDown()
	{
		StepPrice(-m_iPriceStepSmall);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPriceStepUp()
	{
		StepPrice(m_iPriceStepSmall);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPriceStepDownLarge()
	{
		StepPrice(-m_iPriceStepLarge);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPriceStepUpLarge()
	{
		StepPrice(m_iPriceStepLarge);
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the price by amount, kept between the floor and the highest asking price. An empty, unreadable or
	//! too-low price goes to the floor first.
	protected void StepPrice(int amount)
	{
		if (!CanStepPrice()) return;

		int price = GetTypedPrice();
		if (price < m_iPriceFloor)
			price = m_iPriceFloor;
		else
			price += amount;

		if (price < m_iPriceFloor) price = m_iPriceFloor;
		if (price > RL_VehicleSaleRules.MAX_PRICE) price = RL_VehicleSaleRules.MAX_PRICE;

		m_PriceBox.SetValue(price.ToString());
		OnFieldsChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Controller only (keyboard players type, and A/D and the arrows are typing keys), never while a box is typing
	//! or another menu is on top.
	protected bool CanStepPrice()
	{
		if (!m_PriceBox || m_iPriceFloor <= 0) return false;
		if (GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.GAMEPAD) return false;
		if (m_ProxyMenu && GetGame().GetMenuManager().GetTopMenu() != m_ProxyMenu) return false;
		return !IsAnyFieldTyping();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsAnyFieldTyping()
	{
		if (m_PriceBox && m_PriceBox.IsInWriteMode()) return true;
		if (m_AdTitleBox && m_AdTitleBox.IsInWriteMode()) return true;
		if (m_AdDescriptionBox && m_AdDescriptionBox.IsInWriteMode()) return true;
		if (m_AdLocationBox && m_AdLocationBox.IsInWriteMode()) return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The controller line of the message, empty on mouse and keyboard.
	protected string GetControllerHint()
	{
		if (!m_PriceBox) return string.Empty;
		if (GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.GAMEPAD) return string.Empty;
		string text = "\n\nController: D-pad left/right changes the price by " + RL_Utils.FormatMoney(m_iPriceStepSmall);
		text += ", LB/RB by " + RL_Utils.FormatMoney(m_iPriceStepLarge) + ". Tap A on a box to type in it. Hold A to list.";
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Marketplace ad (RL_MarketplaceRules), shared by the vehicle and house listing dialogs. Feedback only: the
	// listing RPC cleans and filters the text again.
	//------------------------------------------------------------------------------------------------
	protected string m_sAdKey;
	protected SCR_EditBoxComponent m_AdTitleBox;
	protected SCR_EditBoxComponent m_AdDescriptionBox;
	protected SCR_EditBoxComponent m_AdLocationBox;

	//------------------------------------------------------------------------------------------------
	//! Adds the ad boxes, filled with this player's current ad when the item is already listed. OnFieldsChanged runs as they type.
	protected void AddAdBoxes(string adKey, bool listed)
	{
		m_sAdKey = adKey;
		m_AdTitleBox = AddEditBox("Ad title");
		m_AdDescriptionBox = AddEditBox("Description");
		m_AdLocationBox = AddEditBox("General location");

		RL_MarketplaceAdText current;
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (listed && character) current = character.FindOwnMarketplaceAd(adKey);

		InitAdBox(m_AdTitleBox, "e.g. Clean daily driver, low miles", current, 0);
		InitAdBox(m_AdDescriptionBox, "A short description for buyers", current, 1);
		InitAdBox(m_AdLocationBox, "e.g. Near the Lakeside docks", current, 2);
	}

	//------------------------------------------------------------------------------------------------
	protected void InitAdBox(SCR_EditBoxComponent box, string placeholder, RL_MarketplaceAdText current, int field)
	{
		if (!box) return;
		box.SetPlaceholderText(placeholder);
		if (current)
		{
			if (field == 0) box.SetValue(current.m_sTitle);
			else if (field == 1) box.SetValue(current.m_sDescription);
			else box.SetValue(current.m_sLocation);
		}
		box.m_OnTextChange.Insert(OnAdTextChanged);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveAdBoxListeners()
	{
		if (m_AdTitleBox) m_AdTitleBox.m_OnTextChange.Remove(OnAdTextChanged);
		if (m_AdDescriptionBox) m_AdDescriptionBox.m_OnTextChange.Remove(OnAdTextChanged);
		if (m_AdLocationBox) m_AdLocationBox.m_OnTextChange.Remove(OnAdTextChanged);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAdTextChanged(string text)
	{
		OnFieldsChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetAdBoxValue(SCR_EditBoxComponent box)
	{
		if (!box) return string.Empty;
		return box.GetValue();
	}

	//------------------------------------------------------------------------------------------------
	//! The typed ad, cleaned to the limits.
	protected RL_MarketplaceAdText GetTypedAd()
	{
		return RL_MarketplaceAdText.Create(GetAdBoxValue(m_AdTitleBox), GetAdBoxValue(m_AdDescriptionBox), GetAdBoxValue(m_AdLocationBox));
	}

	//------------------------------------------------------------------------------------------------
	//! Empty when the typed ad can be sent, otherwise why not.
	protected string GetAdProblem()
	{
		string problem = LengthProblem("Ad title", GetAdBoxValue(m_AdTitleBox), RL_MarketplaceRules.MAX_TITLE);
		if (problem.IsEmpty()) problem = LengthProblem("Description", GetAdBoxValue(m_AdDescriptionBox), RL_MarketplaceRules.MAX_DESCRIPTION);
		if (problem.IsEmpty()) problem = LengthProblem("General location", GetAdBoxValue(m_AdLocationBox), RL_MarketplaceRules.MAX_LOCATION);
		if (problem.IsEmpty() && RL_MarketplaceRules.IsBlocked(GetTypedAd())) problem = "Your ad has words that aren't allowed.";
		return problem;
	}

	//------------------------------------------------------------------------------------------------
	protected string LengthProblem(string label, string value, int maxLength)
	{
		int length = RL_MarketplaceRules.Clean(value, 100000).Length();
		if (length <= maxLength) return string.Empty;
		return label + " is too long (" + length + "/" + maxLength + ").";
	}

	//------------------------------------------------------------------------------------------------
	//! The ad part of the dialog message.
	protected string GetAdMessage()
	{
		string problem = GetAdProblem();
		if (!problem.IsEmpty()) return "\n\nMarket-Bait ad: " + problem;
		return "\n\nYour ad shows on the Market-Bait phone app (Vehicles or Houses) while you're in the city. Buyers can text you from it.";
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client: remembers the ad just sent so the dialog shows it next time.
	protected void RememberTypedAd(notnull SCR_ChimeraCharacter character, notnull RL_MarketplaceAdText ad)
	{
		if (!m_sAdKey.IsEmpty()) character.RememberOwnMarketplaceAd(m_sAdKey, ad);
	}
}
