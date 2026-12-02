//! Chatter-Bait City Feed: live view of city sidechat and the only place players post.
//! Cards are built from the chat manager's session history and updated from its city-feed event; nothing is fetched or polled.
sealed class RL_ChatterBaitWidget : RL_AppBaseWidget {
	protected static const ResourceName CARD_LAYOUT = "{72EF2753F8B39ED8}UI/Layouts/Phone/Apps/ChatterBait/ChatterBaitCard.layout";
	protected static const int MAX_CARDS = 50;
	protected static const int TIME_REFRESH_MS = 30000;
	protected static const int STATUS_CLEAR_MS = 4000;

	protected SCR_EditBoxComponent m_editBox;
	protected SCR_InputButtonComponent m_postButton;
	//! Y button prompt inside the painted POST button; shown only on a controller (mouse users click the button)
	protected Widget m_postPrompt;
	protected TextWidget m_statusText;
	protected TextWidget m_emptyText;
	protected Widget m_feedList;
	protected ScrollLayoutWidget m_feedScroll;

	//! Strong refs: the manager may evict a message from its history while its card is still shown
	protected ref array<ref RL_ChatMessageCity> m_aMessages = {};
	protected ref array<RL_ChatterBaitCardComponent> m_aCards = {};

	override protected void HandlerAttached(Widget w) {
		super.HandlerAttached(w);
		if (!m_wRoot) return;

		Widget editBoxWidget = m_wRoot.FindAnyWidget("EditBox");
		if (editBoxWidget) {
			HideEditBoxChrome(editBoxWidget);
			m_editBox = SCR_EditBoxComponent.Cast(editBoxWidget.FindHandler(SCR_EditBoxComponent));
			if (m_editBox) {
				m_editBox.SetPlaceholderText("What's happening in the city?");
				m_editBox.ActivateWriteMode(true);
			}
		}

		m_postButton = SCR_InputButtonComponent.GetInputButtonComponent("PostButton", w);
		if (m_postButton) {
			m_postButton.m_OnActivated.Insert(OnPost);
			Widget postRoot = m_postButton.GetRootWidget();
			if (postRoot) m_postPrompt = postRoot.FindAnyWidget("InputButtonDisplayRoot");
		}
		OnInputDeviceIsGamepad(GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD);
		GetGame().OnInputDeviceIsGamepadInvoker().Insert(OnInputDeviceIsGamepad);

		m_statusText = TextWidget.Cast(m_wRoot.FindAnyWidget("statusText"));
		m_emptyText = TextWidget.Cast(m_wRoot.FindAnyWidget("emptyText"));
		m_feedList = m_wRoot.FindAnyWidget("feedList");
		m_feedScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("feedScroll"));

		LoadHistory();

		SCR_ChatPanelManager chatManager = SCR_ChatPanelManager.GetInstance();
		if (chatManager) chatManager.GetOnCityFeedMessage().Insert(OnCityFeedMessage);

		GetGame().GetCallqueue().CallLater(UpdateTimes, TIME_REFRESH_MS, true);
	}

	override void HandlerDeattached(Widget w) {
		super.HandlerDeattached(w);

		if (m_postButton) m_postButton.m_OnActivated.Remove(OnPost);
		GetGame().OnInputDeviceIsGamepadInvoker().Remove(OnInputDeviceIsGamepad);

		SCR_ChatPanelManager chatManager = SCR_ChatPanelManager.GetInstance();
		if (chatManager) chatManager.GetOnCityFeedMessage().Remove(OnCityFeedMessage);

		GetGame().GetCallqueue().Remove(UpdateTimes);
		GetGame().GetCallqueue().Remove(ClearStatus);
	}

	protected void OnInputDeviceIsGamepad(bool isGamepad) {
		if (m_postPrompt) m_postPrompt.SetVisible(isGamepad);
	}

	//! The edit box prefab draws its own background, border and pencil; hide them so the painted composer shows through.
	//! Opacity (not colour) so hover/focus tints can't bring them back.
	protected void HideEditBoxChrome(Widget w) {
		Widget child = w.GetChildren();
		while (child) {
			if (ImageWidget.Cast(child)) child.SetOpacity(0);
			HideEditBoxChrome(child);
			child = child.GetSibling();
		}
	}

	//! Already-received city posts, oldest to newest, keeping the newest MAX_CARDS. Reads the manager's live array without changing it.
	protected void LoadHistory() {
		m_aMessages.Clear();
		SCR_ChatPanelManager chatManager = SCR_ChatPanelManager.GetInstance();
		if (chatManager) {
			array<ref SCR_ChatMessage> history = chatManager.GetMessages();
			if (history) {
				foreach (SCR_ChatMessage message : history) {
					RL_ChatMessageCity cityMessage = RL_ChatMessageCity.Cast(message);
					if (cityMessage) m_aMessages.Insert(cityMessage);
				}
			}
		}
		while (m_aMessages.Count() > MAX_CARDS) m_aMessages.RemoveOrdered(0);
		RefreshCards();
	}

	protected void OnCityFeedMessage(RL_ChatMessageCity message) {
		if (!message) return;
		m_aMessages.Insert(message);
		while (m_aMessages.Count() > MAX_CARDS) m_aMessages.RemoveOrdered(0);
		RefreshCards();
		if (m_feedScroll) m_feedScroll.SetSliderPos(0, 0);
	}

	//! Newest first. Card widgets are created once and rebound, never rebuilt.
	protected void RefreshCards() {
		if (!m_feedList) return;

		int count = m_aMessages.Count();
		while (m_aCards.Count() < count) {
			Widget cardWidget = GetGame().GetWorkspace().CreateWidgets(CARD_LAYOUT, m_feedList);
			if (!cardWidget) break;
			RL_ChatterBaitCardComponent newCard = RL_ChatterBaitCardComponent.Cast(cardWidget.FindHandler(RL_ChatterBaitCardComponent));
			if (!newCard) {
				cardWidget.RemoveFromHierarchy();
				break;
			}
			m_aCards.Insert(newCard);
		}

		for (int i = 0; i < m_aCards.Count(); i++) {
			RL_ChatterBaitCardComponent card = m_aCards[i];
			if (!card) continue;
			if (i < count) {
				card.SetMessage(m_aMessages[count - 1 - i]);
			} else {
				Widget cardRoot = card.GetRootWidget();
				if (cardRoot) cardRoot.SetVisible(false);
			}
		}

		if (m_emptyText) m_emptyText.SetVisible(count == 0);
	}

	protected void UpdateTimes() {
		foreach (RL_ChatterBaitCardComponent card : m_aCards) {
			if (card) card.UpdateTime();
		}
	}

	protected void OnPost(SCR_InputButtonComponent source) {
		if (!m_editBox) return;

		string reason;
		if (RL_CityFeedSender.Post(m_editBox.GetValue(), reason)) {
			// The post shows up when native chat delivers it back, like everyone else's
			m_editBox.SetValue("");
			ShowStatus("Posted", Color.FromSRGBA(120, 230, 140, 255));
		} else {
			// Keep the draft so the player can fix it
			ShowStatus(reason, Color.FromSRGBA(255, 120, 110, 255));
		}
	}

	protected void ShowStatus(string text, Color color) {
		if (!m_statusText) return;
		m_statusText.SetText(text);
		m_statusText.SetColor(color);
		GetGame().GetCallqueue().Remove(ClearStatus);
		GetGame().GetCallqueue().CallLater(ClearStatus, STATUS_CLEAR_MS, false);
	}

	protected void ClearStatus() {
		if (m_statusText) m_statusText.SetText("");
	}
}
