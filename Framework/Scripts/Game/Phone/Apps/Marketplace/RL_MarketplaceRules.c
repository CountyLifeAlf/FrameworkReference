//! Marketplace phone app: houses and vehicles their owners placed for sale (posted with the sale listing) and
//! free-text posts in the other categories. Limits and text rules shared by the dialogs and the app (feedback) and
//! the server (authority). Everything lives in server memory: it ends with the listing, on delete, and at every restart.
class RL_MarketplaceRules
{
	// Category IDs: sent over RPC and used as array indexes. Append only.
	static const int CATEGORY_HOUSES = 0;
	static const int CATEGORY_VEHICLES = 1;
	static const int CATEGORY_GUNS = 2;
	static const int CATEGORY_HOUSING_ITEMS = 3;
	static const int CATEGORY_MATERIALS = 4;
	static const int CATEGORY_RARITIES = 5;
	static const int CATEGORY_CLOTHING = 6;
	static const int CATEGORY_FOOD = 7;
	static const int CATEGORY_SERVICES = 8;
	static const int CATEGORY_SECURITY = 9;
	static const int CATEGORY_COUNT = 10;

	//! List request: only the counts / the requester's own ads.
	static const int LIST_COUNTS_ONLY = -1;
	static const int LIST_MINE = -2;

	static const int MAX_TITLE = 40;
	static const int MIN_TITLE = 3;
	static const int MAX_DESCRIPTION = 200;
	static const int MAX_LOCATION = 40;
	static const int MAX_KEY = 24;
	static const int MAX_PRICE = 99999999;

	//! Free-text posts per player (house and vehicle ads don't count).
	static const int MAX_POSTS_PER_PLAYER = 3;

	//! Server store: one ad per listed house or vehicle plus the posts; past this the oldest ad is dropped.
	static const int MAX_ADS = 256;
	//! Ads in one reply to the phone, newest first. ~20 KB at the text limits.
	static const int MAX_LIST = 50;
	static const int LIST_COOLDOWN_MS = 250;
	static const int POST_COOLDOWN_MS = 5000;

	//! Reply layout per ad. ints: category, price (0 = make an offer), 1 when it's a free-text post.
	//! texts: key, title, description, location, item name, seller character ID (their phone number).
	static const int INTS_PER_AD = 3;
	static const int TEXTS_PER_AD = 6;

	protected static const ref array<string> CATEGORY_NAMES = {
		"Houses", "Vehicles", "Guns", "Housing Items", "Materials", "Rarities", "Clothing", "Food", "Services", "Security"
	};
	// sRGB, one hue per category
	protected static const ref array<int> CATEGORY_COLORS = {
		0xFF2EE59D, 0xFFFF8A3D, 0xFFEF4444, 0xFFA78BFA, 0xFF94A3B8, 0xFFFACC15, 0xFFF472B6, 0xFFA3E635, 0xFF22D3EE, 0xFF3B82F6
	};
	protected static const ref array<ResourceName> CATEGORY_GLYPHS = {
		"{B2D797F71ADEFAB8}UI/Textures/Phone/Marketplace/glyph_houses.edds",
		"{DA2B37FD782B1DD9}UI/Textures/Phone/Marketplace/glyph_vehicles.edds",
		"{C49B34BD45B4388B}UI/Textures/Phone/Marketplace/glyph_guns.edds",
		"{559903E3679AF9E3}UI/Textures/Phone/Marketplace/glyph_housing.edds",
		"{9FDDA8EF18D9700F}UI/Textures/Phone/Marketplace/glyph_materials.edds",
		"{C08B0B66A1F03FCE}UI/Textures/Phone/Marketplace/glyph_rarities.edds",
		"{976611270B0C1BE2}UI/Textures/Phone/Marketplace/glyph_clothing.edds",
		"{52596FCD2C238753}UI/Textures/Phone/Marketplace/glyph_food.edds",
		"{DFDE82AD6FF6015E}UI/Textures/Phone/Marketplace/glyph_services.edds",
		"{A9DD66B6747761CC}UI/Textures/Phone/Marketplace/glyph_security.edds"
	};
	static const ResourceName GLYPH_MINE = "{67738682A56627E2}UI/Textures/Phone/Marketplace/glyph_mine.edds";
	static const int MINE_COLOR = 0xFFE6ECF6;

	//------------------------------------------------------------------------------------------------
	static bool IsCategory(int category)
	{
		return category >= 0 && category < CATEGORY_COUNT;
	}

	//------------------------------------------------------------------------------------------------
	//! Players post free text here; houses and vehicles come from their sale listings.
	static bool IsPostCategory(int category)
	{
		return category >= CATEGORY_GUNS && category < CATEGORY_COUNT;
	}

	//------------------------------------------------------------------------------------------------
	static string CategoryName(int category)
	{
		if (!IsCategory(category)) return "Marketplace";
		return CATEGORY_NAMES[category];
	}

	//------------------------------------------------------------------------------------------------
	static Color CategoryColor(int category)
	{
		if (!IsCategory(category)) return Color.FromIntSRGB(MINE_COLOR);
		return Color.FromIntSRGB(CATEGORY_COLORS[category]);
	}

	//------------------------------------------------------------------------------------------------
	static ResourceName CategoryGlyph(int category)
	{
		if (!IsCategory(category)) return GLYPH_MINE;
		return CATEGORY_GLYPHS[category];
	}

	//------------------------------------------------------------------------------------------------
	static string HouseKey(string houseId)
	{
		return "H" + houseId;
	}

	//------------------------------------------------------------------------------------------------
	static string VehicleKey(int vehicleId)
	{
		return "V" + vehicleId;
	}

	//------------------------------------------------------------------------------------------------
	static string PostKey(int postId)
	{
		return "P" + postId;
	}

	//------------------------------------------------------------------------------------------------
	//! "$4,500", or "Make an offer" for 0.
	static string PriceText(int price)
	{
		if (price <= 0) return "Make an offer";
		return RL_Utils.FormatMoney(price);
	}

	//------------------------------------------------------------------------------------------------
	//! Digits only (commas, spaces and $ allowed); 0 for blank, -1 when it isn't a price.
	static int ParsePrice(string text)
	{
		text.Replace(",", "");
		text.Replace("$", "");
		text.Replace(" ", "");
		if (text.IsEmpty()) return 0;
		if (text.Length() > 9) return -1;
		for (int i = 0; i < text.Length(); i++)
		{
			int c = text.ToAscii(i);
			if (c < 48 || c > 57) return -1;
		}
		return text.ToInt();
	}

	//------------------------------------------------------------------------------------------------
	//! One line without rich-text tags, single spaces, trimmed, at most maxLength characters.
	static string Clean(string text, int maxLength)
	{
		text.Replace("\r", " ");
		text.Replace("\n", " ");
		text.Replace("\t", " ");
		text.Replace("<", "");
		text.Replace(">", "");
		while (text.Contains("  "))
			text.Replace("  ", " ");
		text.TrimInPlace();
		if (text.Length() > maxLength)
		{
			text = text.Substring(0, maxLength);
			text.TrimInPlace();
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! True when any part has a blocked word or profanity (the chat rules).
	static bool IsBlocked(notnull RL_MarketplaceAdText text)
	{
		return HasBadWords(text.m_sTitle) || HasBadWords(text.m_sDescription) || HasBadWords(text.m_sLocation);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasBadWords(string text)
	{
		if (text.IsEmpty()) return false;
		return RL_ChatModeration.IsMessageBlocked(text);
	}
}

//! The seller's words for one ad, already cleaned to the limits.
class RL_MarketplaceAdText
{
	string m_sTitle;
	string m_sDescription;
	string m_sLocation;

	//------------------------------------------------------------------------------------------------
	static RL_MarketplaceAdText Create(string title, string description, string location)
	{
		RL_MarketplaceAdText text = new RL_MarketplaceAdText();
		text.m_sTitle = RL_MarketplaceRules.Clean(title, RL_MarketplaceRules.MAX_TITLE);
		text.m_sDescription = RL_MarketplaceRules.Clean(description, RL_MarketplaceRules.MAX_DESCRIPTION);
		text.m_sLocation = RL_MarketplaceRules.Clean(location, RL_MarketplaceRules.MAX_LOCATION);
		return text;
	}
}
