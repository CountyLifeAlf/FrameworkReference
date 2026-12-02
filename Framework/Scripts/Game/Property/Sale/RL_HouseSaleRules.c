// Player-to-player house sales through the Government title clerk at the courthouse, the same method as vehicle sales:
// the 45% floor, the price cap, the offer window and the counter are RL_VehicleSaleRules. The title fee to the clerk is
// 2% on a house (Blake, 2026-11-01), against 5% on a car.
//   Owner:  "Place for sale" on the house's key rack (RL_HouseSaleListAction) sets an asking price of at least 45% of the
//           house's purchase price, checked by the backend (houses priced at a placeholder above the cap are refused).
//   Clerk:  the title office (RL_VehicleTitleOfficeMenu) lists the listed houses of the people at the counter and sends
//           the offer to someone else at the counter who owns no house (RL_HouseSaleManager).
//   Buyer:  accepts the offer (RL_VehicleSaleOfferMenu); one backend transaction moves the money and registers the house
//           to the buyer (RL_HouseSaleHelper). Bought upgrades stay with the house. Placed furniture is removed and the
//           storage box contents stay with the seller's character, as when a house is sold to the bank.
// These rules must match NLR_Backend src/house_sales.rs, which enforces them again inside the transaction.
// Files here compile after Phone/ and Police/ (IsGovernment, IsRestrained) and before Vehicle/Sale/, so they reach the
// vehicle sale layer's methods only through normal-class statics (RL_VehicleTitleOfficeAction.NotifyClerk).
class RL_HouseSaleRules
{
	//! Distance to the house's key rack when listing it.
	static const float LIST_REACH = 5.0;
	//! Most houses the title office lists: one per person at the counter (RL_VehicleSaleRules.MAX_BUYERS).
	static const int MAX_OFFICE_HOUSES = 12;

	static const int FEE_PERCENT = 2;

	//! Title fee on a house: 2% of the price, rounded up to the dollar.
	static int Fee(int price)
	{
		if (price <= 0 || price > RL_VehicleSaleRules.MAX_PRICE) return 0;
		return (price * FEE_PERCENT + 99) / 100;
	}

	static int SellerNet(int price)
	{
		return price - Fee(price);
	}

	//! A listed price the house's own purchase price allows. Placeholder prices (staff and special houses) allow none.
	static bool IsPriceAllowed(int buyPrice, int price)
	{
		return IsResellable(buyPrice) && RL_VehicleSaleRules.IsPriceAllowed(buyPrice, price);
	}

	static bool IsResellable(int buyPrice)
	{
		return buyPrice > 0 && RL_VehicleSaleRules.MinPrice(buyPrice) <= RL_VehicleSaleRules.MAX_PRICE;
	}

	//! The house a key rack (the house's management prefab) belongs to.
	static RL_HouseComponent FindHouse(IEntity rack)
	{
		if (!rack || rack.IsDeleted()) return null;

		IEntity parent = rack.GetParent();
		RL_HouseComponent house;
		if (parent) house = RL_Comp<RL_HouseComponent>.Find(parent);
		if (!house)
		{
			IEntity root = rack.GetRootParent();
			if (root) house = RL_Comp<RL_HouseComponent>.Find(root);
		}
		return house;
	}

	//! "House 01 Blue Basement" from ".../House_01_Blue_Basement.et", "Beach House" from ".../Beach_House_Base.et".
	static string HouseName(string prefab)
	{
		string name = FilePath.StripExtension(FilePath.StripPath(prefab));
		if (name.Length() > 5 && name.Substring(name.Length() - 5, 5) == "_Base") name = name.Substring(0, name.Length() - 5);
		name.Replace("_", " ");
		name.TrimInPlace();
		if (name.IsEmpty()) return "House";
		return name;
	}

	//! Map grid of a house ID ("x_y_z", the house's rounded position), e.g. "012-034"; empty when it isn't one.
	static string GridText(string houseId)
	{
		array<string> parts = {};
		houseId.Split("_", parts, true);
		if (parts.Count() != 3) return string.Empty;

		int x = parts[0].ToInt() / 100;
		int z = parts[2].ToInt() / 100;
		if (x < 0 || z < 0) return string.Empty;
		return x.ToString(3) + "-" + z.ToString(3);
	}

	//! "Deed no. 1203_45_3388   Grid 012-033" for the office and the offer.
	static string DeedText(string houseId)
	{
		string text = "Deed no. " + houseId;
		string grid = GridText(houseId);
		if (!grid.IsEmpty()) text += "   Grid " + grid;
		return text;
	}
}
