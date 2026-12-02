sealed class RL_ContactsWidget : RL_AppBaseWidget {
	protected static const int REQUEST_REFRESH_MS = 1000;

	protected SCR_ListBoxComponent m_contactsListBox;
	protected SCR_ListBoxComponent m_requestsListBox;
	protected Widget m_requestsSection;
	protected Widget m_emptyText;
	protected SCR_EditBoxComponent m_numberEditBox;

	protected ref array<string> m_aContactIds = {};
	protected ref array<int> m_aRequestIds = {};

	override protected void HandlerAttached(Widget w) {
		super.HandlerAttached(w);
		if (!m_wRoot) return;

		m_contactsListBox = FindListBox("contactsList");
		m_requestsListBox = FindListBox("requestsList");
		m_requestsSection = m_wRoot.FindAnyWidget("requestsSection");
		m_emptyText = m_wRoot.FindAnyWidget("emptyText");

		Widget numberEditBox = m_wRoot.FindAnyWidget("NumberEditBox");
		if (numberEditBox) m_numberEditBox = SCR_EditBoxComponent.Cast(numberEditBox.FindHandler(SCR_EditBoxComponent));

		SCR_InputButtonComponent button = RL_CoolButtonComponent.FindInputButton("CallButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnCall);
		button = RL_CoolButtonComponent.FindInputButton("TextButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnText);
		button = RL_CoolButtonComponent.FindInputButton("RenameButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnRename);
		button = RL_CoolButtonComponent.FindInputButton("DeleteButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnDelete);
		button = RL_CoolButtonComponent.FindInputButton("AcceptRequestButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnAcceptRequest);
		button = RL_CoolButtonComponent.FindInputButton("DenyRequestButtonRoot", m_wRoot);
		if (button) button.m_OnActivated.Insert(OnDenyRequest);

		RL_LocalContacts.Get().GetOnChanged().Insert(RefreshContacts);
		RL_ContactRequestsClient.Get().GetOnIncomingChanged().Insert(RefreshRequests);

		RefreshAll();
		GetGame().GetCallqueue().Remove(RefreshRequests);
		GetGame().GetCallqueue().CallLater(RefreshRequests, REQUEST_REFRESH_MS, true);
	}

	override void HandlerDeattached(Widget w) {
		GetGame().GetCallqueue().Remove(RefreshRequests);
		RL_LocalContacts.Get().GetOnChanged().Remove(RefreshContacts);
		RL_ContactRequestsClient.Get().GetOnIncomingChanged().Remove(RefreshRequests);
		super.HandlerDeattached(w);
	}

	void RefreshAll() {
		RefreshContacts();
		RefreshRequests();
	}

	protected SCR_ListBoxComponent FindListBox(string name) {
		Widget listWidget = m_wRoot.FindAnyWidget(name);
		if (!listWidget) return null;
		return SCR_ListBoxComponent.Cast(listWidget.FindHandler(SCR_ListBoxComponent));
	}

	protected void RefreshContacts() {
		if (!m_contactsListBox) return;

		string selectedId = GetSelectedContactId();
		m_contactsListBox.Clear();
		m_aContactIds.Clear();

		array<RL_LocalContact> contacts = {};
		RL_LocalContacts.Get().GetAll(contacts);
		int selectIndex = 0;
		foreach (RL_LocalContact contact : contacts) {
			if (contact.m_sId == selectedId) selectIndex = m_aContactIds.Count();
			m_aContactIds.Insert(contact.m_sId);
			m_contactsListBox.AddItem(string.Format("%1   #%2", contact.m_sName, contact.m_sId));
		}

		if (m_emptyText) m_emptyText.SetVisible(m_aContactIds.IsEmpty());
		if (!m_aContactIds.IsEmpty()) m_contactsListBox.SetItemSelected(selectIndex, true, false);
	}

	protected void RefreshRequests() {
		if (!m_requestsListBox) return;

		int selectedRequestId = GetSelectedRequestId();
		array<RL_IncomingContactRequest> requests = {};
		RL_ContactRequestsClient.Get().GetIncoming(requests);

		if (m_requestsSection) m_requestsSection.SetVisible(!requests.IsEmpty());

		int now = System.GetUnixTime();
		bool sameRows = requests.Count() == m_aRequestIds.Count();
		for (int i = 0; sameRows && i < requests.Count(); i++) {
			if (requests[i].m_iRequestId != m_aRequestIds[i]) sameRows = false;
		}

		if (!sameRows) {
			m_requestsListBox.Clear();
			m_aRequestIds.Clear();
		}

		int selectIndex = 0;
		for (int i = 0; i < requests.Count(); i++) {
			RL_IncomingContactRequest request = requests[i];
			string how = "in person";
			if (request.m_iType == RL_EContactSource.TEXT) how = "by text";
			int secondsLeft = request.m_iExpiresAt - now;
			if (secondsLeft < 0) secondsLeft = 0;
			string rowText = string.Format("%1   %2   %3s", RL_LocalContacts.GetDisplayName(request.m_sRequesterId), how, secondsLeft);

			if (sameRows) {
				m_requestsListBox.SetItemText(i, rowText);
				continue;
			}

			if (request.m_iRequestId == selectedRequestId) selectIndex = i;
			m_aRequestIds.Insert(request.m_iRequestId);
			m_requestsListBox.AddItem(rowText);
		}

		if (!sameRows && !m_aRequestIds.IsEmpty()) m_requestsListBox.SetItemSelected(selectIndex, true, false);
	}

	protected string GetSelectedContactId() {
		if (!m_contactsListBox) return string.Empty;
		int row = m_contactsListBox.GetSelectedItem();
		if (row < 0 || row >= m_aContactIds.Count()) return string.Empty;
		return m_aContactIds[row];
	}

	protected int GetSelectedRequestId() {
		if (!m_requestsListBox) return 0;
		int row = m_requestsListBox.GetSelectedItem();
		if (row < 0 || row >= m_aRequestIds.Count()) return 0;
		return m_aRequestIds[row];
	}

	//! A typed number takes priority over the selected contact
	protected string GetTargetId() {
		if (m_numberEditBox) {
			string typed = m_numberEditBox.GetValue();
			typed = typed.Trim();
			if (!typed.IsEmpty()) {
				if (!RL_ContactNameUtils.IsValidCharacterId(typed)) {
					RL_Utils.Notify("Enter a valid number", "PHONE", 5, RL_NotificationType.ERROR);
					return string.Empty;
				}
				return typed;
			}
		}

		string selectedId = GetSelectedContactId();
		if (selectedId.IsEmpty()) RL_Utils.Notify("Select a contact or dial a number", "PHONE", 5, RL_NotificationType.ERROR);
		return selectedId;
	}

	protected void OnCall(SCR_InputButtonComponent btn) {
		if (!m_character || m_character.IsSpamming()) return;

		string targetId = GetTargetId();
		if (targetId.IsEmpty()) return;

		m_character.DialCharacter(targetId);
	}

	protected void OnText(SCR_InputButtonComponent btn) {
		if (!m_character || m_character.IsSpamming()) return;

		string targetId = GetTargetId();
		if (targetId.IsEmpty() || targetId == m_character.GetCharacterId()) return;

		BaseRadioComponent radioComp = RL_RadioUtils.GetRadioComponent(m_character);
		if (!radioComp) {
			RL_Utils.Notify("You need a radio to text", "PHONE", 5, RL_NotificationType.ERROR);
			return;
		}

		Widget appWidget = m_phoneMenu.SwitchApp("Messages", true);
		if (!appWidget) return;
		RL_TextWidget textWidget = RL_TextWidget.Cast(appWidget.FindHandler(RL_TextWidget));
		if (!textWidget) return;
		textWidget.GetConversation(targetId);
	}

	protected void OnRename(SCR_InputButtonComponent btn) {
		if (!m_character || m_character.IsSpamming(true)) return;

		string selectedId = GetSelectedContactId();
		if (selectedId.IsEmpty()) {
			RL_Utils.Notify("Select a contact to rename", "CONTACTS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_ContactNameMenu.Open(selectedId, RL_EContactSource.MANUAL, true);
	}

	protected void OnDelete(SCR_InputButtonComponent btn) {
		if (!m_character || m_character.IsSpamming()) return;

		string selectedId = GetSelectedContactId();
		if (selectedId.IsEmpty()) {
			RL_Utils.Notify("Select a contact to delete", "CONTACTS", 5, RL_NotificationType.ERROR);
			return;
		}

		string name = RL_LocalContacts.GetDisplayName(selectedId);
		if (RL_LocalContacts.Get().RemoveContact(selectedId))
			RL_Utils.Notify(string.Format("Deleted %1", name), "CONTACTS", 3, RL_NotificationType.WARNING);
	}

	protected void OnAcceptRequest(SCR_InputButtonComponent btn) {
		RespondToSelected(true);
	}

	protected void OnDenyRequest(SCR_InputButtonComponent btn) {
		RespondToSelected(false);
	}

	protected void RespondToSelected(bool accept) {
		if (!m_character || m_character.IsSpamming()) return;

		int requestId = GetSelectedRequestId();
		if (requestId < 1) return;

		m_character.RespondContactRequest(requestId, accept);
	}
}
