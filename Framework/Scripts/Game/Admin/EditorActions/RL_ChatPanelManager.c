void RL_OnCityFeedMessage(RL_ChatMessageCity message);
typedef func RL_OnCityFeedMessage;

[BaseContainerProps(configRoot: true)]
modded class SCR_ChatPanelManager
{
	protected ref ScriptInvokerBase<RL_OnCityFeedMessage> m_OnCityFeedMessage;
	protected int m_iCityChannelId = -1;

    // Side chat name tags
    override void OnNewMessageGeneral(string msg, int channelId, int senderId)
	{
        string roleplayName = "";

        IEntity entity = SCR_PossessingManagerComponent.GetPlayerMainEntity(senderId);
        if(entity) {
            SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
            if(character)
            {
                roleplayName = character.GetCharacterName();
            }
        }
        if(roleplayName == "")
            roleplayName = SCR_PlayerNamesFilterCache.GetInstance().GetPlayerDisplayName(senderId);

		// Chatter-Bait posts: strip the tag before the profanity filter and history so it never shows
		RL_EIdentityBadge badge;
		RL_EDepartmentBadge department;
		string body;
		if (channelId == GetCityChannelId() && RL_CityFeedTag.TryParse(msg, badge, department, body))
		{
			this.OnNewMessage(new RL_ChatMessageCity(body, m_ChatEntity.GetChannel(channelId), senderId, roleplayName, badge, department));
			return;
		}

		SCR_ChatMessageGeneral m = new SCR_ChatMessageGeneral(
			msg,
			m_ChatEntity.GetChannel(channelId),
			senderId,
			roleplayName
        );

		this.OnNewMessage(m);
	}

	//! Fires once per city-feed post after platform filtering, when it has been added to the shared history
	ScriptInvokerBase<RL_OnCityFeedMessage> GetOnCityFeedMessage()
	{
		if (!m_OnCityFeedMessage) m_OnCityFeedMessage = new ScriptInvokerBase<RL_OnCityFeedMessage>();
		return m_OnCityFeedMessage;
	}

	//! Global (default) chat channel id, resolved once from the chat entity; -1 when chat isn't available
	int GetCityChannelId()
	{
		if (m_iCityChannelId >= 0 || !m_ChatEntity) return m_iCityChannelId;

		BaseChatChannel defaultChannel = m_ChatEntity.GetDefaultChannel();
		if (defaultChannel) m_iCityChannelId = m_ChatEntity.GetChannelId(defaultChannel);
		return m_iCityChannelId;
	}

	override protected void OnMessageFiltered(SCR_ProfanityFilterRequestCallback callback, array<string> filteredTexts, SCR_ChatMessage originalMessage)
	{
		super.OnMessageFiltered(callback, filteredTexts, originalMessage);

		RL_ChatMessageCity cityMessage = RL_ChatMessageCity.Cast(originalMessage);
		if (cityMessage && m_OnCityFeedMessage) m_OnCityFeedMessage.Invoke(cityMessage);
	}

	override void OnGameStart()
	{
		super.OnGameStart();
		m_iCityChannelId = -1;
	}
}
