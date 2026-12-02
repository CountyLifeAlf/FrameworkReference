modded class SCR_ChatPanel
{
	//! Vanilla HUD chat row, swapped for the copy with Chatter-Bait checkmark/emblem slots
	protected static const string VANILLA_LINE_LAYOUT_GUID = "{973C90F6B6135A50}";
	protected static const ResourceName CITY_FEED_LINE_LAYOUT = "{A3D5BFA989010251}UI/Layouts/HUD/Chat/RL_ChatMessageLine.layout";
	protected static const string READ_ONLY_HINT = "Sidechat is read-only. Post with Chatter-Bait on your phone.";

	protected static bool s_bShownReadOnlyHint;

	override void HandlerAttached(Widget w)
	{
		if (m_sChatMessageLineLayout.Contains(VANILLA_LINE_LAYOUT_GUID))
			m_sChatMessageLineLayout = CITY_FEED_LINE_LAYOUT;

		super.HandlerAttached(w);
	}

	//! Staff keep the editor for # admin commands and / chat commands; everyone else gets history only
	protected bool CanUseChatInput()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		return character && character.GetAdminLevel() > 0;
	}

	override void Internal_Open()
	{
		super.Internal_Open();
		if (!m_bOpen || CanUseChatInput() || !m_Widgets || !m_Widgets.m_MessageEditBox) return;

		// Read-only: keep the history visible but drop the editor and its focus
		m_Widgets.m_MessageEditBox.SetEnabled(false);
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (workspace && workspace.GetFocusedWidget() == m_Widgets.m_MessageEditBox)
			workspace.SetFocusedWidget(null);

		if (m_Widgets.m_EditOverlay)
		{
			AnimateWidget.StopAnimation(m_Widgets.m_EditOverlay, WidgetAnimationOpacity);
			m_Widgets.m_EditOverlay.SetOpacity(0);
		}

		if (!s_bShownReadOnlyHint)
		{
			s_bShownReadOnlyHint = true;
			SCR_ChatPanelManager mgr = SCR_ChatPanelManager.GetInstance();
			if (mgr) mgr.ShowHelpMessage(READ_ONLY_HINT);
		}
	}

	override protected void Callback_OnGamepadConfirmAction()
	{
		if (!CanUseChatInput()) return;
		super.Callback_OnGamepadConfirmAction();
	}

	protected override void SendMessage()
	{
		if (!m_Widgets || !m_Widgets.m_MessageEditBox) return;

		string message = m_Widgets.m_MessageEditBox.GetText();
		if (!CanUseChatInput() || !(message.StartsWith("#") || message.StartsWith("/")))
		{
			BlockMessage(READ_ONLY_HINT);
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && message.StartsWith("#"))
		{
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", character.GetOrigin().ToString());
			jsonData.WriteValue("content", message);
			int chatType = 0;
			if (m_ActiveChannel) chatType = GetChannelId(m_ActiveChannel);
			jsonData.WriteValue("type", chatType);
			character.PlayerLog("Side Chat", jsonData.SaveToString());
		}

		super.SendMessage();
	}

	void BlockMessage(string message)
	{
		if (m_Widgets.m_MessageEditBox)
		{
			m_Widgets.m_MessageEditBox.SetText("");
		}

		SCR_ChatPanelManager mgr = SCR_ChatPanelManager.GetInstance();
		if (mgr)
			mgr.ShowHelpMessage(message);
	}
}
