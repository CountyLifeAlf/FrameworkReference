sealed class RL_TextWidget : RL_AppBaseWidget {
	protected static const string MONTH_NAMES = "JanFebMarAprMayJunJulAugSepOctNovDec";

	protected TextWidget m_titleText;
	protected Widget m_conversationsListWidget;
	protected RL_TextListBoxComponent m_conversationsListBox;

	protected Widget m_textListWidget;
	protected RL_TextListBoxComponent m_textListBox;
	protected ScrollLayoutWidget m_textScrollLayout;

	protected SCR_EditBoxComponent m_editBox;
	protected SCR_InputButtonComponent m_sendButton;
	protected SCR_InputButtonComponent m_setContactButton;
	protected Widget m_setContactButtonRoot;
	protected Widget m_contactRequestBanner;
	protected TextWidget m_bannerText;
	protected int m_iBannerRequestId;

	protected string m_selectedPartyId = string.Empty;
	protected ref array<ref RL_TextData> m_conversationData;
	protected ref array<ref RL_TextData> m_lastTextsData;

	override protected void HandlerAttached(Widget w) {
		super.HandlerAttached(w);
		if (!m_character || !m_character.GetCharacterId()) return;

		m_titleText = TextWidget.Cast(m_wRoot.FindAnyWidget("titleText"));
		if (!m_titleText) return;

		m_conversationsListWidget = m_wRoot.FindAnyWidget("conversationsList");
		if (!m_conversationsListWidget) return;

		m_conversationsListBox = RL_TextListBoxComponent.Cast(m_conversationsListWidget.FindHandler(RL_TextListBoxComponent));
		if (!m_conversationsListBox) return;
		m_conversationsListBox.m_OnChanged.Insert(OnConversationChange);

		m_textListWidget = m_wRoot.FindAnyWidget("textList");
		if (!m_textListWidget) return;

		m_textListBox = RL_TextListBoxComponent.Cast(m_textListWidget.FindHandler(RL_TextListBoxComponent));

		m_textScrollLayout = ScrollLayoutWidget.Cast(m_textListWidget.FindAnyWidget("ScrollLayout0"));
		if (!m_textScrollLayout) return;
		Print(m_textScrollLayout);

		Widget editBox = m_wRoot.FindAnyWidget("EditBox");
		m_editBox = SCR_EditBoxComponent.Cast(editBox.FindHandler(SCR_EditBoxComponent));

		m_sendButton = SCR_InputButtonComponent.GetInputButtonComponent("SendButton", m_wRoot);
		if (m_sendButton) m_sendButton.m_OnActivated.Insert(OnSend);

		m_setContactButtonRoot = m_wRoot.FindAnyWidget("SetContactButtonRoot");
		m_setContactButton = RL_CoolButtonComponent.FindInputButton("SetContactButtonRoot", m_wRoot);
		if (m_setContactButton) m_setContactButton.m_OnActivated.Insert(OnSetContact);
		SetConversationControlsVisible(false);

		m_contactRequestBanner = m_wRoot.FindAnyWidget("contactRequestBanner");
		m_bannerText = TextWidget.Cast(m_wRoot.FindAnyWidget("bannerText"));
		SCR_InputButtonComponent acceptButton = RL_CoolButtonComponent.FindInputButton("AcceptContactButtonRoot", m_wRoot);
		if (acceptButton) acceptButton.m_OnActivated.Insert(OnAcceptContactRequest);
		SCR_InputButtonComponent denyButton = RL_CoolButtonComponent.FindInputButton("DenyContactButtonRoot", m_wRoot);
		if (denyButton) denyButton.m_OnActivated.Insert(OnDenyContactRequest);

		RL_ContactRequestsClient.Get().GetOnIncomingChanged().Insert(RefreshContactRequestBanner);
		RL_LocalContacts.Get().GetOnChanged().Insert(OnContactsChanged);
	}

	override void HandlerDeattached(Widget w) {
		RL_ContactRequestsClient.Get().GetOnIncomingChanged().Remove(RefreshContactRequestBanner);
		RL_LocalContacts.Get().GetOnChanged().Remove(OnContactsChanged);
		super.HandlerDeattached(w);
	}

	void GetLastTexts() {
		m_editBox.SetVisible(false);
		m_sendButton.SetVisible(false);
		SetConversationControlsVisible(false);
		m_character.GetLastTexts(this);
	}

	//! The other party in a text, shown by contact name or number (never the real name)
	protected string GetTextPartyId(RL_TextData text) {
		if (m_character.GetCharacterId() == text.GetSender()) return text.GetRecipient();
		return text.GetSender();
	}

	protected void SetConversationControlsVisible(bool visible) {
		if (m_setContactButtonRoot) m_setContactButtonRoot.SetVisible(visible);
		if (!visible && m_contactRequestBanner) m_contactRequestBanner.SetVisible(false);
	}

	void FillLastTexts(bool success, array<ref RL_TextData> results) {
		Print("FillLastTexts");
		m_titleText.SetText("TEXTS");

		if (!success || !results) return;

		m_lastTextsData = results;

		m_conversationsListBox.Clear();
		foreach (RL_TextData text : results) {
			m_conversationsListBox.AddConversation(RL_LocalContacts.GetDisplayName(GetTextPartyId(text)), text.GetContent());
		}
	}

	protected void OnConversationChange(SCR_ListBoxComponent listBox, int selectedRow, bool selected) {
		if (m_lastTextsData && selectedRow >= m_lastTextsData.Count()) return;
		RL_TextData lastText = m_lastTextsData[selectedRow];

		string textPartyId;
		if (m_character.GetCharacterId() == lastText.GetSender())
			textPartyId = lastText.GetRecipient();
		else
			textPartyId = lastText.GetSender();

		if (textPartyId == string.Empty) return;

		GetConversation(textPartyId);

		//Reset selection so they can click it again later
		//listBox.SetItemSelected(selectedRow, false);
	}

	void GetConversation(string textPartyId) {
		m_selectedPartyId = textPartyId;
		if (m_titleText) m_titleText.SetText(RL_LocalContacts.GetDisplayName(textPartyId));
		m_character.GetConversation(this, textPartyId);
	}

	void FillConversation(bool success, array<ref RL_TextData> results) {
		Print("FillConversation");
		if (!m_textListBox || !m_textScrollLayout) return;
		m_textListBox.Clear();

		m_conversationsListWidget.SetVisible(false);
		m_textListWidget.SetVisible(true);
		m_editBox.SetVisible(true);
		m_sendButton.SetVisible(true);
		SetConversationControlsVisible(true);
		RefreshContactRequestBanner();

		m_editBox.ActivateWriteMode(true);

		if (!success || !results) return;
		m_conversationData = results;

		if (m_titleText) m_titleText.SetText(RL_LocalContacts.GetDisplayName(m_selectedPartyId));
		string lastDate;
		foreach (RL_TextData text : results) {
			HorizontalFillOrigin fillOrgin = HorizontalFillOrigin.RIGHT;

			if (m_character.GetCharacterId() == text.GetSender()) fillOrgin = HorizontalFillOrigin.LEFT;
			string wrappedTextContent = WrapText(text.GetContent());
			m_textListBox.CreateTextEntry(wrappedTextContent, fillOrgin, FormatTimestamp(text.GetTimestamp(), lastDate));
		}
		GetGame().GetCallqueue().CallLater(m_textScrollLayout.SetSliderPos, 500, false, 0 , 1);

		//m_textScrollLayout.SetSliderPos(0, 0);
	}

	//! Backend timestamp "HH:MM YYYY/MM/DD" (server time) as "1:19 PM", or "Oct 15, 1:19 PM" when the date differs from lastDate,
	//! so the first text of each day carries its date. Anything that doesn't parse is shown as sent.
	protected string FormatTimestamp(string timestamp, inout string lastDate) {
		array<string> parts = {};
		timestamp.Split(" ", parts, true);
		if (parts.Count() != 2) return timestamp;

		array<string> timeParts = {};
		array<string> dateParts = {};
		parts[0].Split(":", timeParts, false);
		parts[1].Split("/", dateParts, false);
		if (timeParts.Count() != 2 || dateParts.Count() != 3) return timestamp;

		int hour = timeParts[0].ToInt();
		int month = dateParts[1].ToInt();
		if (hour < 0 || hour > 23 || month < 1 || month > 12) return timestamp;

		string suffix = "AM";
		if (hour >= 12) suffix = "PM";
		int displayHour = hour % 12;
		if (displayHour == 0) displayHour = 12;
		string time = string.Format("%1:%2 %3", displayHour, timeParts[1], suffix);

		if (parts[1] == lastDate) return time;
		lastDate = parts[1];
		return string.Format("%1 %2, %3", MONTH_NAMES.Substring((month - 1) * 3, 3), dateParts[2].ToInt(), time);
	}

	// IDK BRO SEEMS A LITTLE BROKE BUT SORTA WORKS
	protected string WrapText(string textContent) {
		const int maxCharactersPerLine = 25;
		array<string> lines = {};

		array<string> splitWords = {};
		textContent.Split(" ", splitWords, true); // Split by space

		string currentLine = "";

		foreach (string word : splitWords) {
			string remainingWord = word;

			// Handle long words by breaking them
			while (remainingWord.Length() > maxCharactersPerLine) {
				// If we have content on current line, finish it first
				if (currentLine != "") {
					lines.Insert(currentLine);
					currentLine = "";
				}

				// Add the chunk that fits on one line
				lines.Insert(remainingWord.Substring(0, maxCharactersPerLine));
				remainingWord = remainingWord.Substring(maxCharactersPerLine, remainingWord.Length() - maxCharactersPerLine);
			}

			// Now handle the remaining word (or original word if it wasn't too long)
			if (remainingWord != "") {
				// Check if adding this word would exceed the line limit
				int spaceNeeded;
				if (currentLine == "")
					spaceNeeded = 0;
				else
					spaceNeeded = 1;

				if ((currentLine.Length() + spaceNeeded + remainingWord.Length()) > maxCharactersPerLine) {
					// Start a new line
					if (currentLine != "") lines.Insert(currentLine);
					currentLine = remainingWord;
				} else {
					// Add word to current line
					if (currentLine == "")
						currentLine = remainingWord;
					else
						currentLine += " " + remainingWord;
				}
			}
		}

		// Add the last line if it has content
		if (currentLine != "") lines.Insert(currentLine);

		// Join all lines with single newlines
		string result = "";
		for (int i = 0; i < lines.Count(); i++) {
			if (i > 0) result += "\n";
			result += lines[i];
		}
		return result;
	}

	protected void OnSend(SCR_InputButtonComponent btn) {
		if (m_selectedPartyId == string.Empty) return;
		if (!m_character || m_character.IsSpamming()) return;
		string content = m_editBox.GetValue();
		if (content == "" || content == " ") return;

		if (content.Length() > 256) {
			RL_Utils.Notify("Message too long to send", "TEXT", 5, RL_NotificationType.ERROR);
			return;
		}

		m_character.SendText(this, m_selectedPartyId, content);
	}

	void OnSendCallback() {
		if (!m_character) return;
		if (m_selectedPartyId == string.Empty)  {
			m_character.GetLastTexts(this);
		} else {
			m_character.GetConversation(this, m_selectedPartyId);
		}

		m_editBox.SetValue(string.Empty);
	}

	protected void OnSetContact(SCR_InputButtonComponent btn) {
		if (m_selectedPartyId == string.Empty || !m_character || m_character.IsSpamming()) return;

		if (RL_LocalContacts.Get().HasContact(m_selectedPartyId))
			RL_ContactNameMenu.Open(m_selectedPartyId, RL_EContactSource.MANUAL, true);
		else
			RL_ContactNameMenu.Open(m_selectedPartyId, RL_EContactSource.TEXT);
	}

	protected void OnContactsChanged() {
		if (m_selectedPartyId != string.Empty && m_titleText && m_textListWidget && m_textListWidget.IsVisible())
			m_titleText.SetText(RL_LocalContacts.GetDisplayName(m_selectedPartyId));
	}

	//! Shows Yes/No when the person in this conversation asked for your number by text
	protected void RefreshContactRequestBanner() {
		if (!m_contactRequestBanner) return;

		RL_IncomingContactRequest request;
		if (m_selectedPartyId != string.Empty && m_textListWidget && m_textListWidget.IsVisible())
			request = RL_ContactRequestsClient.Get().FindIncomingFrom(m_selectedPartyId);

		m_iBannerRequestId = 0;
		if (request) m_iBannerRequestId = request.m_iRequestId;
		m_contactRequestBanner.SetVisible(request != null);

		if (request && m_bannerText)
			m_bannerText.SetText(string.Format("%1 asked for your number. Share it?", RL_LocalContacts.GetDisplayName(m_selectedPartyId)));
	}

	protected void OnAcceptContactRequest(SCR_InputButtonComponent btn) {
		RespondToBanner(true);
	}

	protected void OnDenyContactRequest(SCR_InputButtonComponent btn) {
		RespondToBanner(false);
	}

	protected void RespondToBanner(bool accept) {
		if (m_iBannerRequestId < 1 || !m_character || m_character.IsSpamming()) return;
		m_character.RespondContactRequest(m_iBannerRequestId, accept);
	}

	void RefreshTextIfVisible(string partyId) {
		if (partyId == m_selectedPartyId && m_textListWidget && m_textListWidget.IsVisible() && m_character) {
			m_character.GetConversation(this, m_selectedPartyId);
		}
	}
}
