class RL_GiveMoneyUI : ChimeraMenuBase {
	protected const int STEP_INCREMENT = 100;
	protected const float DISABLED_OPACITY = 0.35;

	protected string m_sOtherCharacter;
	protected SCR_ChimeraCharacter m_character;
	protected SCR_ChimeraCharacter m_otherCharacter;
	protected Widget m_wRoot;
	protected TextWidget m_cashBalanceValue;
	protected TextWidget m_remainingValue;
	protected SCR_EditBoxComponent m_amountInput;
	protected SCR_InputButtonComponent m_giveMoneyButton;
	protected SCR_InputButtonComponent m_amountDownButton;
	protected SCR_InputButtonComponent m_amountUpButton;
	protected Widget m_chipMinus1000Widget;
	protected Widget m_chipPlus1000Widget;
	protected Widget m_chipMaxWidget;
	protected SCR_ModularButtonComponent m_chipMinus1000;
	protected SCR_ModularButtonComponent m_chipPlus1000;
	protected SCR_ModularButtonComponent m_chipMax;
	protected bool m_bUpdatingAmount;

	override void OnMenuOpen() {
		if (RL_Utils.IsDedicatedServer()) return;
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		m_wRoot = GetRootWidget();
		m_cashBalanceValue = TextWidget.Cast(m_wRoot.FindAnyWidget("cashBalanceValue"));
		m_remainingValue = TextWidget.Cast(m_wRoot.FindAnyWidget("remainingValue"));
		m_amountInput = SCR_EditBoxComponent.Cast(m_wRoot.FindAnyWidget("AmountEditBox").FindHandler(SCR_EditBoxComponent));
		if (m_amountInput) m_amountInput.m_OnChanged.Insert(OnAmountChanged);

		m_giveMoneyButton = RL_CoolButtonComponent.FindInputButton("GiveMoneyButtonRoot", m_wRoot);
		if (m_giveMoneyButton) m_giveMoneyButton.m_OnActivated.Insert(OnTransaction);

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

		m_character = RL_Utils.GetLocalCharacter();
		if (!m_character) return;

		m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);
		m_character.LocalTransactMoney();

		UpdateCashBalance(m_character.GetCash());
	}

	void OnAccountUpdated() {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!m_character) return;
		UpdateCashBalance(m_character.GetCash());
	}

	protected void UpdateCashBalance(int cashBalance) {
		if (!m_cashBalanceValue) return;
		m_cashBalanceValue.SetText(RL_Utils.FormatMoney(cashBalance));
		ClampAmount();
		UpdateRemaining();
		RefreshButtonStates();
	}

	void OnAmountChanged(SCR_EditBoxComponent editBox) {
		if (m_bUpdatingAmount) return;
		ClampAmount();
		UpdateRemaining();
		RefreshButtonStates();
	}

	protected void ClampAmount() {
		if (!m_amountInput || !m_character) return;
		int current = m_amountInput.GetValue().ToInt();
		int max = m_character.GetCash();
		int clamped = current;
		if (clamped > max) clamped = max;
		if (clamped < 0) clamped = 0;
		if (clamped != current) {
			m_bUpdatingAmount = true;
			m_amountInput.SetValue(clamped.ToString());
			m_bUpdatingAmount = false;
		}
	}

	protected void RefreshButtonStates() {
		if (!m_amountInput || !m_character) return;
		int current = m_amountInput.GetValue().ToInt();
		int max = m_character.GetCash();
		bool canIncrease = current < max;
		bool canDecrease = current > 0;

		SetInputButtonEnabled(m_amountUpButton, canIncrease);
		SetInputButtonEnabled(m_amountDownButton, canDecrease);
		SetWidgetEnabled(m_chipPlus1000Widget, canIncrease);
		SetWidgetEnabled(m_chipMaxWidget, canIncrease);
		SetWidgetEnabled(m_chipMinus1000Widget, canDecrease);
	}

	void SetInputButtonEnabled(SCR_InputButtonComponent comp, bool enabled) {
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

	protected void UpdateRemaining() {
		if (!m_remainingValue || !m_character || !m_amountInput) return;

		int currentCash = m_character.GetCash();
		int amount = m_amountInput.GetValue().ToInt();
		int remaining = currentCash - amount;

		m_remainingValue.SetText(RL_Utils.FormatMoney(remaining));
		if (remaining < 0)
			m_remainingValue.SetColor(Color.FromRGBA(255, 115, 102, 255));
		else
			m_remainingValue.SetColor(Color.FromRGBA(0, 217, 255, 255));
	}

	void OnStepperPressed(SCR_InputButtonComponent w) {
		if (!m_amountInput || !m_character) return;

		int current = m_amountInput.GetValue().ToInt();
		int max = m_character.GetCash();
		int next = current;

		if (w == m_amountDownButton)
			next = current - STEP_INCREMENT;
		else if (w == m_amountUpButton)
			next = current + STEP_INCREMENT;

		if (next < 0) next = 0;
		if (next > max) next = max;

		m_amountInput.SetValue(next.ToString());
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

		int current = m_amountInput.GetValue().ToInt();
		int max = m_character.GetCash();
		int next = current;

		if (button == m_chipMinus1000) next = current - 1000;
		else if (button == m_chipPlus1000) next = current + 1000;
		else if (button == m_chipMax) next = max;

		if (next < 0) next = 0;
		if (next > max) next = max;

		m_amountInput.SetValue(next.ToString());
	}

	void OnTransaction(SCR_InputButtonComponent w) {
		if (!m_otherCharacter || !m_sOtherCharacter || m_sOtherCharacter == string.Empty) {
			RL_Utils.Notify("Somethings broken, Contact developers: GMOT", "Give Money", 5, RL_NotificationType.ERROR);
			CloseMenu();
			return;
		}

		if (m_character.IsSpamming()) return;

		int currentCash = m_character.GetCash();
		int inputAmount = m_amountInput.GetValue().ToInt();
		if ((!inputAmount || inputAmount < 1) && (w == m_giveMoneyButton)) {
			RL_Utils.Notify("Transaction amount must be greater than $0.", "Give Money", 5, RL_NotificationType.ERROR);
			return;
		}

		if (w == m_giveMoneyButton) {
			if (inputAmount > currentCash) {
				RL_Utils.Notify("You dont have that much cash!", "Give Money", 5, RL_NotificationType.ERROR);
				return;
			}

			if (!RL_Utils.WithinDistance(m_character, m_otherCharacter, 3)) {
				RL_Utils.Notify("Canceled, they walked too far away.", "Give Money", 5, RL_NotificationType.ERROR);
				CloseMenu();
				return;
			}

			m_character.GaveMoneySvr(m_otherCharacter.GetCharacterId(), inputAmount);

			CloseMenu();
			//m_character.PlayCommonSoundLocally("SOUND_ATMBEEP"); // todo find a sound
			return;
		}

		return;
	}

	void SetReceivingCharacter(SCR_ChimeraCharacter otherCharacter) {
		m_sOtherCharacter = otherCharacter.GetCharacterId();
		m_otherCharacter = otherCharacter;
		if (!m_otherCharacter || m_sOtherCharacter == string.Empty) RL_Utils.Notify("Somethings broken, Contact developers: SRCID-" + m_sOtherCharacter, "Give Money", 10, RL_NotificationType.ERROR);
	}

	void ~RL_GiveMoneyUI() {
		// Unsubscribe from event
		if (m_character) m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
	}

	void CloseMenu() {
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		RL_Utils.CloseMenu(this);
	}
}
