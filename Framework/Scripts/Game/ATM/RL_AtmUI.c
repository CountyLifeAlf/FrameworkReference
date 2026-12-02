class RL_AtmUI : ChimeraMenuBase {
	protected const int STEP_INCREMENT = 100;
	protected const int CHIP_INCREMENT = 1000;
	protected const float DISABLED_OPACITY = 0.35;
	// Button states also refresh on a short timer: the edit box change event is not guaranteed to fire on
	// every keystroke, which left the chips/steppers greyed out while an amount was being typed
	protected const float BUTTON_STATE_REFRESH_INTERVAL = 0.2;
	protected float m_fButtonStateTimer;
	protected int m_iButtonState = -1;

	protected SCR_ChimeraCharacter m_character;
	protected IEntity m_eAtmEnt;
	protected Widget m_wRoot;
	protected TextWidget m_bankBalanceValue;
	protected TextWidget m_cashBalanceValue;
	// Bare EditBoxWidget sitting inside the amount bar of the machine art (no edit-box chrome)
	protected EditBoxWidget m_amountInput;
	protected string m_sLastAmountText;
	protected SCR_InputButtonComponent m_withdrawButton;
	protected SCR_InputButtonComponent m_depositButton;
	protected SCR_InputButtonComponent m_depositAllButton;
	protected SCR_InputButtonComponent m_transferButton;
	protected SCR_InputButtonComponent m_amountDownButton;
	protected SCR_InputButtonComponent m_amountUpButton;
	protected Widget m_chipMinus1000Widget;
	protected Widget m_chipPlus1000Widget;
	protected Widget m_chipMaxWidget;
	protected SCR_ModularButtonComponent m_chipMinus1000;
	protected SCR_ModularButtonComponent m_chipPlus1000;
	protected SCR_ModularButtonComponent m_chipMax;
	protected bool m_bUpdatingAmount;
	protected SCR_ComboBoxComponent m_playerListCombo;
	protected int m_iCachedBankBalance;
	protected ref array<int> m_playerList;
	protected ref array<string> m_nameList;

	override void OnMenuOpen() {
		if (RL_Utils.IsDedicatedServer()) return;
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		m_wRoot = GetRootWidget();
		m_bankBalanceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("bankBalanceValue"));
		m_cashBalanceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("cashBalanceValue"));

		// ATM.layout has a bare EditBoxWidget; GangATM.layout still wraps it in the WLib_EditBox prefab
		m_amountInput = FindEditBoxWidget(m_wRoot.FindAnyWidget("AmountEditBox"));
		if (m_amountInput) m_sLastAmountText = m_amountInput.GetText();

		m_withdrawButton = RL_CoolButtonComponent.FindInputButton("WithdrawButtonRoot", m_wRoot);
		if (m_withdrawButton) m_withdrawButton.m_OnActivated.Insert(OnTransaction);

		m_depositButton = RL_CoolButtonComponent.FindInputButton("DepositButtonRoot", m_wRoot);
		if (m_depositButton) m_depositButton.m_OnActivated.Insert(OnTransaction);

		m_depositAllButton = RL_CoolButtonComponent.FindInputButton("DepositAllButtonRoot", m_wRoot);
		if (m_depositAllButton) m_depositAllButton.m_OnActivated.Insert(OnTransaction);

		m_transferButton = RL_CoolButtonComponent.FindInputButton("TransferButtonRoot", m_wRoot);
		if (m_transferButton) m_transferButton.m_OnActivated.Insert(OnTransaction);

		m_amountDownButton = SCR_InputButtonComponent.GetInputButtonComponent("AmountDownButton", m_wRoot);
		if (m_amountDownButton) m_amountDownButton.m_OnActivated.Insert(OnStepperPressed);

		m_amountUpButton = SCR_InputButtonComponent.GetInputButtonComponent("AmountUpButton", m_wRoot);
		if (m_amountUpButton) m_amountUpButton.m_OnActivated.Insert(OnStepperPressed);

		m_chipMinus1000Widget = m_wRoot.FindAnyWidget("ChipMinus1000");
		m_chipPlus1000Widget = m_wRoot.FindAnyWidget("ChipPlus1000");
		m_chipMaxWidget = m_wRoot.FindAnyWidget("ChipMax");
		m_chipMinus1000 = HookChipCard(m_chipMinus1000Widget);
		m_chipPlus1000 = HookChipCard(m_chipPlus1000Widget);
		m_chipMax = HookChipCard(m_chipMaxWidget);

		Widget playerListWidget = m_wRoot.FindAnyWidget("playerList");
		if (playerListWidget) m_playerListCombo = SCR_ComboBoxComponent.Cast(playerListWidget.FindHandler(SCR_ComboBoxComponent));

		m_character = RL_Utils.GetLocalCharacter();
		if (!m_character) return;

		m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);
		m_character.LocalTransactMoney();

		TextWidget welcomeContent = TextWidget.Cast(m_wRoot.FindAnyWidget("welcomeContent"));
		if (welcomeContent) welcomeContent.SetText(m_character.GetCharacterName());

		UpdateCashBalance(m_character.GetCash());
		UpdateBankBalance(m_character.GetBank());
		ClampAmount();
		RefreshButtonStates();

		m_character.GetPlayerList(this, "FillPlayerList");

		Widget amountWidget = m_wRoot.FindAnyWidget("AmountEditBox");
		if (amountWidget) GetGame().GetWorkspace().SetFocusedWidget(amountWidget);
	}

	override void OnMenuUpdate(float tDelta) {
		super.OnMenuUpdate(tDelta);

		// Typing is picked up here (a bare EditBoxWidget has no change invoker)
		if (m_amountInput && !m_bUpdatingAmount) {
			string amountText = m_amountInput.GetText();
			if (amountText != m_sLastAmountText) {
				m_sLastAmountText = amountText;
				OnAmountChanged();
			}
		}

		m_fButtonStateTimer += tDelta;
		if (m_fButtonStateTimer < BUTTON_STATE_REFRESH_INTERVAL) return;
		m_fButtonStateTimer = 0;
		RefreshButtonStates();
	}

	//! Returns w itself if it is an EditBoxWidget, otherwise the first EditBoxWidget below it
	protected EditBoxWidget FindEditBoxWidget(Widget w) {
		if (!w) return null;
		EditBoxWidget editBox = EditBoxWidget.Cast(w);
		if (editBox) return editBox;
		Widget child = w.GetChildren();
		while (child) {
			editBox = FindEditBoxWidget(child);
			if (editBox) return editBox;
			child = child.GetSibling();
		}
		return null;
	}

	void FillPlayerList(array<int> playerList, array<string> nameList) {
		if (!m_playerListCombo) return;

		m_playerList = playerList;
		// Shown by contact name or number; m_nameList keeps the character IDs
		m_nameList = m_character.GetCharacterIdList();
		if (!m_nameList || m_nameList.Count() != playerList.Count()) {
			m_playerList = null;
			return;
		}

		m_playerListCombo.ClearAll();

		foreach(string characterId : m_nameList) {
			m_playerListCombo.AddItem(RL_LocalContacts.GetDisplayName(characterId), false);
		}
	}

	void OnAccountUpdated() {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_character) return;
		UpdateBankBalance(m_character.GetBank());
		UpdateCashBalance(m_character.GetCash());
		ClampAmount();
		RefreshButtonStates();
	}

	protected void UpdateBankBalance(int bankBalance) {
		if (m_bankBalanceValue) m_bankBalanceValue.SetText(RL_Utils.FormatMoney(bankBalance));
	}

	protected void UpdateCashBalance(int cashBalance) {
		if (m_cashBalanceValue) m_cashBalanceValue.SetText(RL_Utils.FormatMoney(cashBalance));
	}

	int GetMaxAmount() {
		if (!m_character) return 0;
		int cash = m_character.GetCash();
		int bank = m_character.GetBank();
		if (cash > bank) return cash;
		return bank;
	}

	protected void OnAmountChanged() {
		if (m_bUpdatingAmount) return;
		ClampAmount();
		RefreshButtonStates();
	}

	protected void ClampAmount() {
		if (!m_amountInput || !m_character) return;
		int current = RL_AmountText.Parse(m_amountInput.GetText());
		int max = GetMaxAmount();
		int clamped = current;
		if (clamped > max) clamped = max;
		if (clamped < 0) clamped = 0;
		if (clamped != current) {
			m_bUpdatingAmount = true;
			m_amountInput.SetText(clamped.ToString());
			m_bUpdatingAmount = false;
		}
	}

	protected void RefreshButtonStates() {
		if (!m_amountInput || !m_character) return;
		int current = RL_AmountText.Parse(m_amountInput.GetText());
		int max = GetMaxAmount();
		bool canIncrease = current < max;
		bool canDecrease = current > 0;

		int state = 0;
		if (canIncrease) state |= 1;
		if (canDecrease) state |= 2;
		if (state == m_iButtonState) return;
		m_iButtonState = state;

		SetInputButtonEnabled(m_amountUpButton, canIncrease);
		SetInputButtonEnabled(m_amountDownButton, canDecrease);
		SetWidgetEnabled(m_chipPlus1000Widget,canIncrease);
		SetWidgetEnabled(m_chipMaxWidget,	 canIncrease);
		SetWidgetEnabled(m_chipMinus1000Widget, canDecrease);
	}

	protected void SetInputButtonEnabled(SCR_InputButtonComponent comp, bool enabled) {
		if (!comp) return;
		comp.SetEnabled(enabled);
		Widget w = comp.GetRootWidget();
		if (w) {
			float op = DISABLED_OPACITY;
			if (enabled) op = 1.0;
			w.SetOpacity(op);
			w.SetEnabled(enabled);
		}
	}

	protected void SetWidgetEnabled(Widget w, bool enabled) {
		if (!w) return;
		float op = DISABLED_OPACITY;
		if (enabled) op = 1.0;
		w.SetOpacity(op);
		w.SetEnabled(enabled);
	}

	void OnStepperPressed(SCR_InputButtonComponent w) {
		if (!m_amountInput || !m_character) return;

		int current = RL_AmountText.Parse(m_amountInput.GetText());
		int max = GetMaxAmount();
		int next = current;

		if (w == m_amountDownButton) next = current - STEP_INCREMENT;
		else if (w == m_amountUpButton) next = current + STEP_INCREMENT;

		if (next < 0) next = 0;
		if (next > max) next = max;

		m_amountInput.SetText(next.ToString());
	}

	protected SCR_ModularButtonComponent HookChipCard(Widget btnWidget) {
		if (!btnWidget) return null;
		ButtonWidget btn = ButtonWidget.Cast(btnWidget);
		if (!btn) return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(btn);
		if (comp) comp.m_OnClicked.Insert(OnChipClicked);
		return comp;
	}

	void OnChipClicked(SCR_ModularButtonComponent button) {
		if (!m_amountInput || !m_character) return;

		int current = RL_AmountText.Parse(m_amountInput.GetText());
		int max = GetMaxAmount();
		int next = current;

		if (button == m_chipMinus1000) next = current - CHIP_INCREMENT;
		else if (button == m_chipPlus1000) next = current + CHIP_INCREMENT;
		else if (button == m_chipMax) next = max;

		if (next < 0) next = 0;
		if (next > max) next = max;

		m_amountInput.SetText(next.ToString());
	}

	void OnTransaction(SCR_InputButtonComponent w) {
		if (!m_character || m_character.IsSpamming()) return;
		
		RplId atmRplId = EPF_NetworkUtils.GetRplId(m_eAtmEnt);
		int currentCash = m_character.GetCash();
		int currentBank = m_character.GetBank();
		int inputAmount = RL_AmountText.Parse(m_amountInput.GetText());
		if ((!inputAmount || inputAmount < 1) && (w == m_withdrawButton || w == m_depositButton || w == m_transferButton)) {
			RL_Utils.Notify("Transaction amount must be greater than $0.", "ATM", 5, RL_NotificationType.ERROR);
			return;
		}
		if ( w == m_withdrawButton ) {
			if (inputAmount > currentBank) {
				RL_Utils.Notify("You dont have enough in your bank, get a job!", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}
			m_character.LocalTransactMoney( inputAmount, -inputAmount , "AtmWithdraw", atmRplId);
		}
		if (w == m_depositButton) {
			if (inputAmount > currentCash) {
				RL_Utils.Notify("You don't have enough cash to deposit.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}
			m_character.LocalTransactMoney( -inputAmount, inputAmount, "AtmDeposit", atmRplId);
		}
		if (w == m_depositAllButton) {
			if (currentCash < 1) {
				RL_Utils.Notify("You don't have any cash to deposit.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}
			m_character.LocalTransactMoney( -currentCash, currentCash, "AtmDeposit", atmRplId);
		}
		if (w == m_transferButton) {
			if (!m_playerListCombo || !m_playerList || !m_nameList) {
				RL_Utils.Notify("Player list not loaded. Please try again.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}

			int selectedIndex = m_playerListCombo.GetCurrentIndex();
			if (selectedIndex < 0 || selectedIndex >= m_playerList.Count()) {
				RL_Utils.Notify("Please select a player to transfer to.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}

			if (inputAmount > currentBank) {
				RL_Utils.Notify("You don't have enough in your bank to transfer.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}

			if (inputAmount < 10) {
				RL_Utils.Notify("Transfer transaction amount must be greater than $9.", "ATM", 5, RL_NotificationType.ERROR);
				return;
			}

			int arrayIndex = selectedIndex;
			int targetPlayerId = m_playerList[arrayIndex];
			string targetPlayerName = m_nameList[arrayIndex];

			OnTransferMoney(targetPlayerId, targetPlayerName, inputAmount, atmRplId);
		}
		m_character.PlayCommonSoundLocally("SOUND_ATMBEEP");
	}

	protected void OnTransferMoney(int targetPlayerId, string targetPlayerName, int amount, RplId atmRplId) {
		if (m_character) m_character.AtmTransferMoney(targetPlayerId, targetPlayerName, amount, atmRplId);
	}

	void SetEntities(IEntity owner, IEntity player) {
		m_character = SCR_ChimeraCharacter.Cast(player);
		m_eAtmEnt = owner;
	}

	void ~RL_AtmUI() {
		// Unsubscribe from event
		if (m_character) m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
	}

	void CloseMenu() {
		Print("DEBUDISABLE");
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		RL_Utils.CloseMenu(this);
	}
}
