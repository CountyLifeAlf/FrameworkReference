//! Sends a Chatter-Bait post through native Global chat. All checks run on the sender's game (by design: no server work);
//! the badge/department travel as a short tag that receivers strip in RL_ChatPanelManager.
class RL_CityFeedSender
{
	static const int MAX_LENGTH = 256;

	static bool Post(string text, out string reason)
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || !character.IsValidCharacter())
		{
			reason = "You must be spawned in to post";
			return false;
		}

		if (!RL_PhoneUtils.HasCarriedPhone(character))
		{
			reason = "You need a phone to post";
			return false;
		}

		bool isStaff = character.GetAdminLevel() > 0;
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!isStaff && (!controller || controller.IsUnconscious()))
		{
			reason = "You can't post while unconscious";
			return false;
		}

		if (!isStaff && character.IsCityFeedOnCooldown())
		{
			reason = "Slow down";
			return false;
		}

		string message = text.Trim();
		if (message.IsEmpty())
		{
			reason = "Write something first";
			return false;
		}

		if (message.Length() > MAX_LENGTH)
		{
			reason = string.Format("Posts are limited to %1 characters", MAX_LENGTH);
			return false;
		}

		if (message.StartsWith("#") || message.StartsWith("/"))
		{
			reason = "Commands can't be posted";
			return false;
		}

		if (RL_ChatModeration.IsMessageBlocked(message))
		{
			reason = "Message blocked";
			return false;
		}

		SCR_ChatPanelManager chatManager = SCR_ChatPanelManager.GetInstance();
		int channelId = -1;
		if (chatManager) channelId = chatManager.GetCityChannelId();

		SCR_ChatComponent chatComponent;
		PlayerController playerController = GetGame().GetPlayerController();
		if (playerController) chatComponent = SCR_ChatComponent.Cast(playerController.FindComponent(SCR_ChatComponent));

		if (!chatComponent || channelId < 0)
		{
			reason = "City feed is unavailable";
			return false;
		}

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("content", message);
		jsonData.WriteValue("type", channelId);
		character.PlayerLog("Side Chat", jsonData.SaveToString());

		message = RL_ChatModeration.ApplyWordReplacements(message);

		RL_EIdentityBadge badge = RL_IdentityBadgePolicy.ResolveLocal(character);
		RL_EDepartmentBadge department = RL_DepartmentBadgePolicy.ResolveLocal(character, RL_PhoneSettings.GetShowDepartmentBadge());
		chatComponent.SendMessage(RL_CityFeedTag.Build(badge, department) + message, channelId);

		character.MarkCityFeedPosted();
		return true;
	}
}
