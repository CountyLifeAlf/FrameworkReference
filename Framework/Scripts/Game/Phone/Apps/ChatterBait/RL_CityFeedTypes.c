//! Status checkmark shown on Chatter-Bait cards and beside sidechat names. Cosmetic only; never use for authorization.
enum RL_EIdentityBadge
{
	NONE = 0,
	GREEN = 1,
	BLUE = 2,
	PLATINUM = 3,
	GOLD = 4,
	STAFF = 5
}

//! Optional department emblem beside the author name. Cosmetic only.
enum RL_EDepartmentBadge
{
	NONE = 0,
	LVSO = 1,
	LVFR = 2,
	DPW = 3,
	GOVERNMENT = 4
}

//! City-feed posts travel through native Global chat with a fixed 7-character prefix: "[cb:" + badge digit + department digit + "]".
//! The sender's game sets it; every receiver strips it before the profanity filter and history.
class RL_CityFeedTag
{
	static const string PREFIX = "[cb:";
	static const int LENGTH = 7;

	static string Build(RL_EIdentityBadge badge, RL_EDepartmentBadge department)
	{
		return string.Format("%1%2%3]", PREFIX, badge, department);
	}

	//! Returns false for anything that isn't exactly a well-formed tag; the message is then treated as untagged.
	static bool TryParse(string message, out RL_EIdentityBadge badge, out RL_EDepartmentBadge department, out string body)
	{
		badge = RL_EIdentityBadge.NONE;
		department = RL_EDepartmentBadge.NONE;
		body = message;

		if (message.Length() < LENGTH || !message.StartsWith(PREFIX) || message.Get(LENGTH - 1) != "]") return false;

		int badgeValue = DigitValue(message.ToAscii(4));
		int departmentValue = DigitValue(message.ToAscii(5));
		if (badgeValue < RL_EIdentityBadge.NONE || badgeValue > RL_EIdentityBadge.STAFF) return false;
		if (departmentValue < RL_EDepartmentBadge.NONE || departmentValue > RL_EDepartmentBadge.GOVERNMENT) return false;

		badge = badgeValue;
		department = departmentValue;
		body = message.Substring(LENGTH, message.Length() - LENGTH);
		return true;
	}

	//! ASCII digit to value, -1 for anything else (ToInt would turn letters into 0)
	protected static int DigitValue(int code)
	{
		if (code < 48 || code > 57) return -1;
		return code - 48;
	}
}

//! Texture lookups for the badge/emblem and the matching card frame. Standalone textures loaded with LoadImageTexture.
class RL_CityFeedVisuals
{
	static ResourceName GetBadgeTexture(RL_EIdentityBadge badge)
	{
		switch (badge)
		{
			case RL_EIdentityBadge.GREEN: return "{38A72E170250E657}UI/Textures/Phone/ChatterBait/Badges/badge_green.edds";
			case RL_EIdentityBadge.BLUE: return "{2924D7A5392503ED}UI/Textures/Phone/ChatterBait/Badges/badge_blue.edds";
			case RL_EIdentityBadge.PLATINUM: return "{CFF6B5851F2C3DEE}UI/Textures/Phone/ChatterBait/Badges/badge_platinum.edds";
			case RL_EIdentityBadge.GOLD: return "{EF3F0CFE6892975B}UI/Textures/Phone/ChatterBait/Badges/badge_gold.edds";
			case RL_EIdentityBadge.STAFF: return "{38CA397BBBFC328C}UI/Textures/Phone/ChatterBait/Badges/badge_staff.edds";
		}
		return ResourceName.Empty;
	}

	static ResourceName GetDepartmentTexture(RL_EDepartmentBadge department)
	{
		switch (department)
		{
			case RL_EDepartmentBadge.LVSO: return "{3DD83DC60D8E858D}UI/Textures/Phone/ChatterBait/Badges/department_lvso.edds";
			case RL_EDepartmentBadge.LVFR: return "{14339C0EFF321BEA}UI/Textures/Phone/ChatterBait/Badges/department_lvfr.edds";
			case RL_EDepartmentBadge.DPW: return "{54694BA2B6E1C617}UI/Textures/Phone/ChatterBait/Badges/department_dpw.edds";
			case RL_EDepartmentBadge.GOVERNMENT: return "{CCAEE8B18ADCA5FF}UI/Textures/Phone/ChatterBait/Badges/department_government.edds";
		}
		return ResourceName.Empty;
	}

	//! Card frames are three vertical slices (top cap, stretched middle, bottom cap) so corners don't distort with wrapped text
	static void GetCardTextures(RL_EIdentityBadge badge, out ResourceName top, out ResourceName middle, out ResourceName bottom)
	{
		switch (badge)
		{
			case RL_EIdentityBadge.GREEN:
				top = "{784BEE8A28CCB3E5}UI/Textures/Phone/ChatterBait/Cards/card_green_top.edds";
				middle = "{D5C52D93D351EF1E}UI/Textures/Phone/ChatterBait/Cards/card_green_mid.edds";
				bottom = "{6024F6EAF8A1715A}UI/Textures/Phone/ChatterBait/Cards/card_green_bot.edds";
				return;
			case RL_EIdentityBadge.BLUE:
				top = "{036D1C74F53A9494}UI/Textures/Phone/ChatterBait/Cards/card_blue_top.edds";
				middle = "{AEE3DF6D0EA7C86F}UI/Textures/Phone/ChatterBait/Cards/card_blue_mid.edds";
				bottom = "{1B0204142557562B}UI/Textures/Phone/ChatterBait/Cards/card_blue_bot.edds";
				return;
			case RL_EIdentityBadge.PLATINUM:
				top = "{F3E984BD4DF6491A}UI/Textures/Phone/ChatterBait/Cards/card_platinum_top.edds";
				middle = "{5E6747A4B66B15E1}UI/Textures/Phone/ChatterBait/Cards/card_platinum_mid.edds";
				bottom = "{EB869CDD9D9B8BA5}UI/Textures/Phone/ChatterBait/Cards/card_platinum_bot.edds";
				return;
			case RL_EIdentityBadge.GOLD:
				top = "{08C84843E538B5E8}UI/Textures/Phone/ChatterBait/Cards/card_gold_top.edds";
				middle = "{A5468B5A1EA5E913}UI/Textures/Phone/ChatterBait/Cards/card_gold_mid.edds";
				bottom = "{10A7502335557757}UI/Textures/Phone/ChatterBait/Cards/card_gold_bot.edds";
				return;
			case RL_EIdentityBadge.STAFF:
				top = "{CDF6F5A795B539C6}UI/Textures/Phone/ChatterBait/Cards/card_staff_top.edds";
				middle = "{607836BE6E28653D}UI/Textures/Phone/ChatterBait/Cards/card_staff_mid.edds";
				bottom = "{D599EDC745D8FB79}UI/Textures/Phone/ChatterBait/Cards/card_staff_bot.edds";
				return;
		}
		top = "{85349104DC049F99}UI/Textures/Phone/ChatterBait/Cards/card_none_top.edds";
		middle = "{28BA521D2799C362}UI/Textures/Phone/ChatterBait/Cards/card_none_mid.edds";
		bottom = "{9D5B89640C695D26}UI/Textures/Phone/ChatterBait/Cards/card_none_bot.edds";
	}

	//! Loads a texture into an image and shows it; hides the image for an empty resource
	static void ApplyTexture(ImageWidget image, ResourceName texture)
	{
		if (!image) return;
		if (texture.IsEmpty())
		{
			image.SetVisible(false);
			return;
		}
		image.LoadImageTexture(0, texture);
		image.SetColor(Color.FromInt(Color.WHITE));
		image.SetVisible(true);
	}
}
