sealed class RL_BankWidget : RL_AppBaseWidget {
	protected Widget m_contentLayout;

	protected TextWidget m_bankValueText;
	protected TextWidget m_gangTitleText;
	protected TextWidget m_gangValueText;

	// Bare EditBoxWidget inside the amount field of the BOFA art
	protected EditBoxWidget m_amountInput;
	protected SCR_InputButtonComponent m_transferButton;
	protected SCR_ComboBoxComponent m_playerListCombo;
	protected ref array<int> m_playerList;
	protected ref array<string> m_nameList;

	override protected void HandlerAttached(Widget w) {
		super.HandlerAttached(w);
		if (!m_wRoot || !m_character) return;

		m_bankValueText = TextWidget.Cast(m_wRoot.FindAnyWidget("bankBalanceValue"));
		if (!m_bankValueText) return;

		m_gangTitleText = TextWidget.Cast(m_wRoot.FindAnyWidget("gangTitle"));
		if (!m_gangTitleText) return;

		m_gangValueText = TextWidget.Cast(m_wRoot.FindAnyWidget("gangBalanceValue"));
		if (!m_gangValueText) return;

		if (m_character.GetGangId() != -1) m_character.GetGangBalance(this);

		m_bankValueText.SetText(RL_Utils.FormatMoney(m_character.GetBank()));

		m_amountInput = EditBoxWidget.Cast(m_wRoot.FindAnyWidget("AmountEditBox"));

		m_transferButton = SCR_InputButtonComponent.GetInputButtonComponent("TransferButton", m_wRoot);
		if (m_transferButton) m_transferButton.m_OnActivated.Insert(OnTransfer);

		Widget playerListWidget = m_wRoot.FindAnyWidget("playerList");
		if (playerListWidget) m_playerListCombo = SCR_ComboBoxComponent.Cast(playerListWidget.FindHandler(SCR_ComboBoxComponent));
		RL_HideComboChrome(playerListWidget);

		m_character.GetOnAccountUpdated().Insert(OnAccountUpdated);
	}

	void OnGangBalanceReceived(int balance) {
		Print("OnGangBalanceReceived");
		m_gangValueText.SetText(RL_Utils.FormatMoney(balance));
		m_gangTitleText.SetVisible(true);
		Widget gangCard = m_wRoot.FindAnyWidget("gangCard");
		if (gangCard) gangCard.SetVisible(true);
		m_gangValueText.SetVisible(true);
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
		RL_HideComboChrome(m_playerListCombo.GetRootWidget());

		foreach (string characterId : m_nameList) {
			m_playerListCombo.AddItem(RL_LocalContacts.GetDisplayName(characterId), false);
		}
	}

	//! The combo's own background, accent bar and arrow images are hidden so the dark field and white arrow
	//! of the BOFA art show through; only its text is drawn. Opacity (not colour) so hover tints can't bring them back.
	protected void RL_HideComboChrome(Widget w) {
		if (!w) return;
		Widget child = w.GetChildren();
		while (child) {
			if (ImageWidget.Cast(child)) child.SetOpacity(0);
			RL_HideComboChrome(child);
			child = child.GetSibling();
		}
	}

	void OnAccountUpdated() {
		if (!m_character || !m_bankValueText) return;
		m_bankValueText.SetText(RL_Utils.FormatMoney(m_character.GetBank()));
	}

	void OnTransfer(SCR_InputButtonComponent w) {
		if (!m_character || m_character.IsSpamming() || !m_amountInput) return;

		int inputAmount = RL_AmountText.Parse(m_amountInput.GetText());
		int currentBank = m_character.GetBank();

		if (!inputAmount || inputAmount < 10) {
			RL_Utils.Notify("Transaction amount must be greater than $9.", "Bank", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!m_playerListCombo || !m_playerList || !m_nameList) {
			RL_Utils.Notify("Player list not loaded. Please try again.", "Bank", 5, RL_NotificationType.ERROR);
			return;
		}

		int selectedIndex = m_playerListCombo.GetCurrentIndex();
		if (selectedIndex < 0 || selectedIndex >= m_playerList.Count()) {
			RL_Utils.Notify("Please select a player to transfer to.", "Bank", 5, RL_NotificationType.ERROR);
			return;
		}

		if (inputAmount > currentBank) {
			RL_Utils.Notify("You don't have enough in your bank to transfer.", "Bank", 5, RL_NotificationType.ERROR);
			return;
		}

		int targetPlayerId = m_playerList[selectedIndex];
		// The server echoes this back in the sender's confirmation, so send the number rather than a contact name
		string targetPlayerName = m_nameList[selectedIndex];

		m_character.AtmTransferMoney(targetPlayerId, targetPlayerName, inputAmount, RplId.Invalid(), true);
		m_character.PlayCommonSoundLocally("SOUND_ATMBEEP");
	}

	void ~RL_BankWidget() {
		if (m_character) m_character.GetOnAccountUpdated().Remove(OnAccountUpdated);
	}
}
