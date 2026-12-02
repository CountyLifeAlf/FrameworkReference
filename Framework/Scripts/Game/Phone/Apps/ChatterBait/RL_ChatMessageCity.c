//! A Chatter-Bait post received through Global chat, with the tag stripped. Shared by the HUD sidechat and the phone feed.
class RL_ChatMessageCity : SCR_ChatMessageGeneral
{
	RL_EIdentityBadge m_eBadge;
	RL_EDepartmentBadge m_eDepartment;
	//! Local receive time (System.GetTickCount); posts arrive live, so this is within a second of send time
	int m_iReceivedTick;

	void RL_ChatMessageCity(string message, BaseChatChannel channel, int senderId, string senderName, RL_EIdentityBadge badge, RL_EDepartmentBadge department)
	{
		m_eBadge = badge;
		m_eDepartment = department;
		m_iReceivedTick = System.GetTickCount();
	}
}
