sealed enum RL_GANG_ACTION_TYPE {
    PROMOTE = 0,
	DEMOTE = 1,
    KICK = 2,
    INVITE = 3
};

sealed class RL_GangWidget : RL_AppBaseWidget {
	protected SCR_ListBoxComponent m_memberListBox;
	protected SCR_ComboBoxComponent m_contactListCombo;
	protected SCR_ListBoxComponent m_recievedInviteList;
	protected SCR_InputButtonComponent m_kickButton;
	protected SCR_InputButtonComponent m_demoteButton;
	protected SCR_InputButtonComponent m_promoteButton;
	protected SCR_InputButtonComponent m_transferOwnerButton;

	protected ref array<int> m_playerList;
	protected ref array<string> m_nameList;
	protected ref RL_GangMember m_selectedGangMember;
	protected ref RL_GangData m_GangData;

	private const string m_sGangName = "gangName";
	private const string m_sGangCount = "gangCount";
	private const string m_sGangBankExp = "gangBankExp";
	private const string m_sMemberList = "gangList";
	private const string m_sLeaveButton = "LeaveButton";
	private const string m_sContactListHLayout = "inviteHLayout";
	private const string m_sCreateGangHLayout = "createHLayout";
	private const string m_sCreateGangButton = "createGangButton";
	private const string m_sContactListCombo = "invitePlayer";
	private const string m_sContactListInviteButton = "invitePlayerButton";
	private const string m_sGangNameEditBox = "GangNameEditBox";
	private const string m_sKickButton = "Kick";
	private const string m_sDemoteButton = "DemoteButton";
	private const string m_sPromoteButton = "PromoteButton";
	private const string m_sTransferOwnerButton = "TransferOwnerButton";
	private const string m_sRecievedInvitesList = "inviteList";
	// data could be stale for gang limit if you invite someone then someone else does without reopening their ui
 	protected static const int m_iGANG_MAX_MEMBERS = 30, m_iGANG_MAX_MEMBERS_MAFIA = 100, m_iGANG_MAFIA_ID = 2703;

	override protected void HandlerAttached(Widget w) {
		Print("GangWidget HandlerAttached");
		super.HandlerAttached(w);

		if (!InitializeUIComponents()) return;

		SetupEventHandlers();
		InitializeData();
	}

	protected bool InitializeUIComponents() {
		Widget memberListWidget = m_wRoot.FindAnyWidget(m_sMemberList);
		if (!memberListWidget) return false;
		m_memberListBox = SCR_ListBoxComponent.Cast(memberListWidget.FindHandler(SCR_ListBoxComponent));

		Widget contactListWidget = m_wRoot.FindAnyWidget(m_sContactListCombo);
		if (!contactListWidget) return false;
		m_contactListCombo = SCR_ComboBoxComponent.Cast(contactListWidget.FindHandler(SCR_ComboBoxComponent));

		Widget widgetRecievedInvitesList = m_wRoot.FindAnyWidget(m_sRecievedInvitesList);
		if (!widgetRecievedInvitesList) return false;
		m_recievedInviteList = SCR_ListBoxComponent.Cast(widgetRecievedInvitesList.FindHandler(SCR_ListBoxComponent));

		m_kickButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sKickButton, m_wRoot);
		m_demoteButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sDemoteButton, m_wRoot);
		m_promoteButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sPromoteButton, m_wRoot);
		m_transferOwnerButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sTransferOwnerButton, m_wRoot);

		return true;
	}

	protected void SetupEventHandlers() {
		if (m_memberListBox) m_memberListBox.m_OnChanged.Insert(OnMemberSelected);
		
		SCR_InputButtonComponent leaveButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sLeaveButton, m_wRoot);
		if (leaveButton) leaveButton.m_OnActivated.Insert(OnMemberLeave);
		
		SCR_InputButtonComponent contactListInviteButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sContactListInviteButton, m_wRoot);
		if (contactListInviteButton) contactListInviteButton.m_OnActivated.Insert(OnContactInvite);
		
		SCR_InputButtonComponent createGangButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sCreateGangButton, m_wRoot);
		if (createGangButton) createGangButton.m_OnActivated.Insert(OnCreateGang);
		
		if (m_kickButton) m_kickButton.m_OnActivated.Insert(OnKickMember);
		
		if (m_demoteButton) m_demoteButton.m_OnActivated.Insert(OnDemoteMember);
		
		if (m_promoteButton) m_promoteButton.m_OnActivated.Insert(OnPromoteMember);
		
		if (m_transferOwnerButton) m_transferOwnerButton.m_OnActivated.Insert(OnTransferOwnership);
	}

	protected void InitializeData() {
		UpdateMemberActionButtonsVisibility(false);

		if (m_character) {
			RefreshGangData();
			RefreshContactList();
			RefreshInvitesList();
		}
	}

	protected void RefreshGangData() {
		if (m_character) {
			int gangId = m_character.GetGangId();
			if (gangId > 0) {
				m_character.GetGang(this);
			} else {
				m_character.SetGangWidget(this);
				UpdateGangData(true, false, null);
			}
		}
	}

	protected void RefreshContactList() {
		if (!m_character) return;
		m_character.GetPlayerList(this, "FillContactList", false, false);
	}

	void RefreshInvitesList() {
		if (!m_recievedInviteList) return;

		m_recievedInviteList.Clear();

		if (!m_character) return;

		array<string> invites = m_character.GetInvites();
		foreach (string inviteData : invites) {
			//Print("[RL_GangWidget] RefreshInvitesList foreach loop");
			array<string> data = {};
			inviteData.Split("|", data, false);

			if (data.Count() < 3) continue;

			// data[0] is the sender's character ID, shown by contact name or number
			string senderName = RL_LocalContacts.GetDisplayName(data[0]);
			string gangName = data[1];
			string inviteText = string.Format("%1 has invited you to their gang", senderName);
			m_recievedInviteList.AddItem(inviteText, data);
		}
	}

	protected void RefreshAllUI() {
		RefreshGangData();
		RefreshContactList();
		RefreshInvitesList();
	}

	protected void OnCreateGang() {
		SCR_ChimeraCharacter localChar = RL_Utils.GetLocalCharacter();
		if (!localChar || localChar.IsSpamming()) return;

		Widget widgetGangNameEditBox = m_wRoot.FindAnyWidget(m_sGangNameEditBox);
		if (!widgetGangNameEditBox) return;

		SCR_EditBoxComponent gangNameEditBox = SCR_EditBoxComponent.Cast(widgetGangNameEditBox.FindHandler(SCR_EditBoxComponent));
		if (!gangNameEditBox) return;

		string gangName = gangNameEditBox.GetValue();

		if (gangName.IsEmpty()) {
			RL_Utils.Notify("Please enter a gang name.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		if (gangName.Length() < 3) {
			RL_Utils.Notify("Gang name must be at least 3 characters long.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		if (gangName.Length() > 24) {
			RL_Utils.Notify("Gang name must be 24 characters or less.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		if (SCR_ProfaneFilter.ReplaceProfanities(gangName, gangName))  {
			RL_Utils.Notify("Profanity detected in name, please pick something else.", "GANG", 5, RL_NotificationType.ERROR);
            return;
        }

		m_character.CreateGang(gangName);
		GetGame().GetCallqueue().CallLater(RefreshGangData, 500);
	}

	protected void OnMemberLeave(SCR_InputButtonComponent source) {
		if (m_character.IsSpamming()) return;

		if (m_GangData && m_character.GetCharacterId() == m_GangData.GetOwnerUid()) {
			if (m_GangData.GetCount() <= 1) {
				m_character.LeaveGang();
				GetGame().GetCallqueue().CallLater(RefreshAllUI, 500);
				return;
			}

			RL_Utils.Notify("Transfer ownership to another member before leaving.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		m_character.LeaveGang();
		GetGame().GetCallqueue().CallLater(RefreshAllUI, 500);
	}
	
	void AcceptInvite(SCR_InputButtonComponent source) {
		if (m_character.IsSpamming()) return;

		if (!m_recievedInviteList) return;

		if (m_character.GetGangId() > 0) {
			RL_Utils.Notify("You are already in a gang. Leave your current gang first.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		int selectedRow = m_recievedInviteList.GetSelectedItem();
		if (selectedRow < 0) {
			RL_Utils.Notify("Please select an invite first.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		array<string> data = array<string>.Cast(m_recievedInviteList.GetItemData(selectedRow));
		if (!data || data.Count() < 3) {
			RL_Utils.Notify("Invalid invite data.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		int gangId = data[2].ToInt();
		string gangName = data[1];

		if (!m_character) return;

		m_character.AcceptInvite(selectedRow);
		RL_Utils.Notify(string.Format("Joined gang"), "GANG", 5, RL_NotificationType.SUCCESS);

		RefreshInvitesList();
		GetGame().GetCallqueue().CallLater(RefreshAllUI, 300);
		GetGame().GetCallqueue().CallLater(RefreshAllUI, 1000);
	}

	void DeclineInvite(SCR_InputButtonComponent source) {
		if (!m_recievedInviteList) return;

		int selectedRow = m_recievedInviteList.GetSelectedItem();
		if (selectedRow < 0) {
			RL_Utils.Notify("Please select an invite first.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		m_character.RemoveInvite(selectedRow);
		RL_Utils.Notify("Invite declined.", "GANG", 5, RL_NotificationType.ERROR);
		RefreshInvitesList();
	}

	void OnInviteRemoved(bool success) {
		if (success) RefreshInvitesList();
	}

	protected void OnContactInvite(SCR_InputButtonComponent source) {
		if (!m_contactListCombo || !m_playerList) return;

		int selectedRow = m_contactListCombo.GetCurrentIndex();

		if (selectedRow < 0 || selectedRow >= m_playerList.Count()) {
			RL_Utils.Notify("Please select a player to invite.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		int gangId = m_character.GetGangId();
		if (gangId <= 0) {
			RL_Utils.Notify("You must be in a gang to invite players.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		if (m_GangData && ((gangId != m_iGANG_MAFIA_ID && m_GangData.GetCount() >= m_iGANG_MAX_MEMBERS) || (gangId == m_iGANG_MAFIA_ID && m_GangData.GetCount() >= m_iGANG_MAX_MEMBERS_MAFIA))) {
			RL_Utils.Notify(string.Format("Your gang already has the maximum of %1 members.", m_GangData.GetCount()), "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		int recipient = m_playerList[selectedRow];
		string recipientId = recipient.ToString();
		MemberAction(RL_GANG_ACTION_TYPE.INVITE, recipientId);
	}

	protected void OnMemberSelected(SCR_ListBoxComponent source, int item, bool selected) {
		if (!selected) {
			m_selectedGangMember = null;
			UpdateMemberActionButtonsVisibility(false);
			return;
		}

		RL_GangMember member = RL_GangMember.Cast(source.GetItemData(item));
		if (!member) {
			m_selectedGangMember = null;
			UpdateMemberActionButtonsVisibility(false);
			return;
		}

		m_selectedGangMember = member;
		UpdateMemberActionButtonsVisibility(true);
	}

	protected void UpdateMemberActionButtonsVisibility(bool visible) {
		if (m_kickButton && m_kickButton.GetRootWidget()) m_kickButton.GetRootWidget().SetVisible(visible);

		if (m_demoteButton && m_demoteButton.GetRootWidget()) m_demoteButton.GetRootWidget().SetVisible(visible);

		if (m_promoteButton && m_promoteButton.GetRootWidget()) m_promoteButton.GetRootWidget().SetVisible(visible);

		bool isOwner = visible && m_GangData && m_character && m_character.GetCharacterId() == m_GangData.GetOwnerUid();
		if (m_transferOwnerButton && m_transferOwnerButton.GetRootWidget()) m_transferOwnerButton.GetRootWidget().SetVisible(isOwner);
	}

	protected void OnKickMember() { MemberAction(RL_GANG_ACTION_TYPE.KICK); }

	protected void OnDemoteMember() { MemberAction(RL_GANG_ACTION_TYPE.DEMOTE); }

	protected void OnPromoteMember() { MemberAction(RL_GANG_ACTION_TYPE.PROMOTE); }

	protected void OnTransferOwnership() {
		if (!m_selectedGangMember || !m_character || m_character.IsSpamming()) return;

		if (!m_GangData || m_character.GetCharacterId() != m_GangData.GetOwnerUid()) {
			RL_Utils.Notify("Only the gang owner can transfer ownership.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		if (m_selectedGangMember.GetCharacterId().ToString() == m_character.GetCharacterId()) {
			RL_Utils.Notify("You cannot transfer ownership to yourself.", "GANG", 5, RL_NotificationType.ERROR);
			return;
		}

		string targetId = m_selectedGangMember.GetCharacterId().ToString();
		m_character.TransferGangOwnership(targetId);
	}

	protected void MemberAction(RL_GANG_ACTION_TYPE action, string targetId = "") {
		if (targetId == "") { 
			if(!m_selectedGangMember) {
				RL_Utils.Notify("Please select a member first.", "GANG", 5, RL_NotificationType.ERROR);
				return;
			}
			targetId = m_selectedGangMember.GetCharacterId().ToString();
		}

		if (!m_character || m_character.IsSpamming()) return;

		if (!ValidateMemberAction(action)) return;

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("targetId", targetId);
		jsonData.WriteValue("gangId", m_character.GetGangId());

		switch (action) {
			case RL_GANG_ACTION_TYPE.PROMOTE: {
				int newRank = m_selectedGangMember.GetGangRank() + 1;
				if (newRank >= 4) {
					RL_Utils.Notify("Member is already max rank.", "GANG", 5, RL_NotificationType.ERROR);
					return;
				}
				m_character.SetGangRank(targetId, newRank);

				jsonData.WriteValue("newRank", newRank);
				m_character.PlayerLog("Gang Promote", jsonData.SaveToString());
				break;
			}
			case RL_GANG_ACTION_TYPE.DEMOTE: {
				int newRank = m_selectedGangMember.GetGangRank() - 1;
				if (newRank < 0) {
					RL_Utils.Notify("Member is already lowest rank.", "GANG", 5, RL_NotificationType.ERROR);
					return;
				}
				m_character.SetGangRank(targetId, newRank);

				jsonData.WriteValue("newRank", newRank);
				m_character.PlayerLog("Gang Demote", jsonData.SaveToString());
				break;
			}
			case RL_GANG_ACTION_TYPE.KICK: {
				m_character.SetGangRank(targetId, 0);
				m_character.PlayerLog("Gang Kick", jsonData.SaveToString());
				
				break;
			}
			case RL_GANG_ACTION_TYPE.INVITE: {
				if(!m_GangData) {
					RL_Utils.Notify("Something went wrong.", "GANG", 5, RL_NotificationType.ERROR);
					return;
				}

				m_character.SendGangInvite(targetId.ToInt()); 
				RL_Utils.Notify("Invite sent!", "GANG", 5, RL_NotificationType.SUCCESS); 
				m_character.PlayerLog("Gang Invite", jsonData.SaveToString());
				break;
			}
		}

		GetGame().GetCallqueue().CallLater(RefreshGangData, 500);
	}

	protected bool ValidateMemberAction(RL_GANG_ACTION_TYPE action) {
		int myRank = m_character.GetGangRank();

		// Check permissions based on action
		if (action == RL_GANG_ACTION_TYPE.INVITE) {
			if (myRank > 2) return true;

			RL_Utils.Notify("You do not have permission to invite others.", "GANG", 5, RL_NotificationType.ERROR);
			return false;
		}

		// For promote/demote/kick, need rank 4+
		if (myRank < 4) {
			RL_Utils.Notify("You do not have permission to manage others.", "GANG", 5, RL_NotificationType.ERROR);
			return false;
		}

		// Additional checks for selected member
		if (!m_selectedGangMember) return false;

		if (m_GangData && m_selectedGangMember.GetCharacterId().ToString() == m_GangData.GetOwnerUid()) {
			RL_Utils.Notify("You cannot modify the gang owner.", "GANG", 5, RL_NotificationType.ERROR);
			return false;
		}

		if (m_character.GetCharacterId() == m_selectedGangMember.GetCharacterId().ToString()) {
			RL_Utils.Notify("You cannot modify yourself.", "GANG", 5, RL_NotificationType.ERROR);
			return false;
		}

		return true;
	}

	void UpdateGangData(bool success, bool hasGang, RL_GangData gangData) {
		if (!success) return;

		m_GangData = gangData;

		Widget contactListHLayout = m_wRoot.FindAnyWidget(m_sContactListHLayout);
		Widget createGangHLayout = m_wRoot.FindAnyWidget(m_sCreateGangHLayout);
		TextWidget gangNameWidget = TextWidget.Cast(m_wRoot.FindAnyWidget(m_sGangName));
		TextWidget gangCountWidget = TextWidget.Cast(m_wRoot.FindAnyWidget(m_sGangCount));
		TextWidget gangBankExpWidget = TextWidget.Cast(m_wRoot.FindAnyWidget(m_sGangBankExp));

		if (!hasGang || !gangData) {
			UpdateUIForNoGang(contactListHLayout, createGangHLayout, gangNameWidget, gangCountWidget, gangBankExpWidget);
			return;
		}

		UpdateUIForGang(contactListHLayout, createGangHLayout, gangNameWidget, gangCountWidget, gangBankExpWidget, gangData);
		UpdateMemberList(gangData);
	}

	protected void UpdateUIForNoGang(Widget contactListHLayout, Widget createGangHLayout, TextWidget gangNameWidget, TextWidget gangCountWidget, TextWidget gangBankExpWidget) {
		if (contactListHLayout) contactListHLayout.SetVisible(false);

		if (createGangHLayout) createGangHLayout.SetVisible(true);

		if (gangNameWidget) gangNameWidget.SetText("You are not in a gang.");

		if (gangBankExpWidget) gangBankExpWidget.SetText(string.Empty);

		if (gangCountWidget) gangCountWidget.SetText(string.Empty);

		if (m_memberListBox) m_memberListBox.Clear();

		SCR_InputButtonComponent leaveButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sLeaveButton, m_wRoot);
		if (leaveButton && leaveButton.GetRootWidget()) leaveButton.GetRootWidget().SetVisible(false);

		SCR_InputButtonComponent createGangButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sCreateGangButton, m_wRoot);
		if (createGangButton && createGangButton.GetRootWidget()) createGangButton.GetRootWidget().SetVisible(true);

		m_selectedGangMember = null;
		UpdateMemberActionButtonsVisibility(false);
	}

	protected void UpdateUIForGang(Widget contactListHLayout, Widget createGangHLayout, TextWidget gangNameWidget, TextWidget gangCountWidget, TextWidget gangBankExpWidget, RL_GangData gangData) {
		if (contactListHLayout) contactListHLayout.SetVisible(true);

		if (createGangHLayout) createGangHLayout.SetVisible(false);

		if (gangNameWidget) gangNameWidget.SetText(gangData.GetName());

		if (gangBankExpWidget) gangBankExpWidget.SetText(string.Format("$%1 | Exp: %2", gangData.GetBank(), gangData.GetGangExp()));

		if (gangCountWidget) gangCountWidget.SetText(string.Format("(%1 Members)", gangData.GetCount()));

		SCR_InputButtonComponent leaveButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sLeaveButton, m_wRoot);
		if (leaveButton && leaveButton.GetRootWidget()) leaveButton.GetRootWidget().SetVisible(true);

		SCR_InputButtonComponent createGangButton = SCR_InputButtonComponent.GetInputButtonComponent(m_sCreateGangButton, m_wRoot);
		if (createGangButton && createGangButton.GetRootWidget()) createGangButton.GetRootWidget().SetVisible(false);
	}

	protected void UpdateMemberList(RL_GangData gangData) {
		if (!m_memberListBox) return;

		m_memberListBox.Clear();
		m_selectedGangMember = null;
		UpdateMemberActionButtonsVisibility(false);

		if (!gangData.GetMembers() || gangData.GetMembers().Count() == 0) return;

		array<ref RL_GangMember> members = gangData.GetMembers();
		SortMembersByRank(members);

		foreach (RL_GangMember member : members) {
			int itemIndex = m_memberListBox.AddItem(RL_LocalContacts.GetDisplayName(member.GetCharacterId().ToString()), member);

			SCR_ListBoxElementComponent elementComp = m_memberListBox.GetElementComponent(itemIndex);
			if (!elementComp) continue;

			Widget elementWidget = elementComp.GetRootWidget();
			if (!elementWidget) continue;

			RL_GangMemberWidget memberWidget = RL_GangMemberWidget.Cast(elementWidget.FindHandler(RL_GangMemberWidget));
			if (memberWidget) memberWidget.SetData(member);
		}
	}

	protected void SortMembersByRank(inout array<ref RL_GangMember> members) {
		// Sort members by rank in descending order (bubble sort)
		for (int i = 0; i < members.Count() - 1; i++) {
			for (int j = 0; j < members.Count() - 1 - i; j++) {
				if (members[j].GetGangRank() < members[j + 1].GetGangRank()) {
					RL_GangMember temp = members[j];
					members[j] = members[j + 1];
					members[j + 1] = temp;
				}
			}
		}
	}

	void FillContactList(array<int> playerList, array<string> nameList) {
		if (!m_contactListCombo) return;

		m_contactListCombo.ClearAll();

		m_playerList = playerList;
		// Shown by contact name or number; m_nameList keeps the character IDs
		m_nameList = m_character.GetCharacterIdList();
		if (!m_nameList || m_nameList.Count() != playerList.Count()) {
			m_playerList = null;
			return;
		}

		foreach (string characterId : m_nameList) {
			m_contactListCombo.AddItem(RL_LocalContacts.GetDisplayName(characterId));
		}
	}
}
