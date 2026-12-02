// Player-to-player vehicle sales through a Government title clerk at the courthouse.
//   Owner:  "Place for sale" on the vehicle (RL_VehicleSaleListAction) sets an asking price of at least 45% of
//           the purchase price, checked by the backend (no faction, donator, admin or starter vehicles).
//   Clerk:  the title office at the courthouse DMV NPC (RL_VehicleTitleOfficeAction, RL_VehicleTitleOfficeMenu) lists
//           the listed vehicles in its lot and sends the offer to one person at the counter, never the registered
//           owner (RL_VehicleSaleManager). The seller must be at the counter too.
//   Buyer:  accepts the offer (RL_VehicleSaleOfferMenu); one backend transaction moves the money and gives
//           the buyer a new garage row (new VID), which voids every key to the old one (RL_VehicleSaleHelper).
// The buyer pays the asking price; the 5% title fee comes out of the seller's proceeds and goes to the clerk.
// The seller's unpaid fines (tickets) are paid from what is left, once they accepted that when listing; a sale that
// doesn't cover them waits until they pay down at the DMV (Blake 2026-11-08; houses too).
// These rules must match NLR_Backend src/vehicle_sales.rs, which enforces them again inside the transaction.
class RL_VehicleSaleRules
{
	static const int FLOOR_PERCENT = 45;
	static const int FEE_PERCENT = 5;
	static const int MAX_PRICE = 10000000;
	//! Seconds the buyer has to answer an offer.
	static const int OFFER_SECONDS = 90;
	//! Seller and buyer must stand at the title office counter (this close to the clerk NPC) when the offer is sent and
	//! when it is accepted. The office also lists the people inside it as buyers.
	static const float COUNTER_RANGE = 10.0;
	//! Interaction distance to the clerk NPC plus tolerance for movement and replication delay.
	static const float CLERK_REACH = 6.0;
	//! Distance to the vehicle when listing it.
	static const float LIST_REACH = 7.0;
	//! Most vehicles and buyers the title office lists.
	static const int MAX_LOT_VEHICLES = 12;
	static const int MAX_BUYERS = 12;

	//! Lowest asking price: 45% of the purchase price, rounded up to the dollar. Split so it can't overflow.
	static int MinPrice(int originalPrice)
	{
		if (originalPrice <= 0) return 0;
		return (originalPrice / 100) * FLOOR_PERCENT + ((originalPrice % 100) * FLOOR_PERCENT + 99) / 100;
	}

	//! Title fee: 5% of the price, rounded up to the dollar.
	static int Fee(int price)
	{
		if (price <= 0 || price > MAX_PRICE) return 0;
		return (price * FEE_PERCENT + 99) / 100;
	}

	static int SellerNet(int price)
	{
		return price - Fee(price);
	}

	static bool IsPriceAllowed(int originalPrice, int price)
	{
		return originalPrice > 0 && price >= MinPrice(originalPrice) && price <= MAX_PRICE;
	}

	//! Reads a typed price ("25000", "$25,000", "25 000"); -1 when it isn't a whole number.
	static int ParsePrice(string text)
	{
		string digits;
		for (int i = 0; i < text.Length(); i++)
		{
			string c = text.Get(i);
			if (c == "$" || c == "," || c == " ") continue;
			if (c.ToAscii() < 48 || c.ToAscii() > 57) return -1;
			digits += c;
		}
		if (digits.IsEmpty() || digits.Length() > 9) return -1;
		return digits.ToInt();
	}

	//! Empty when the seller's unpaid fines allow the listing, otherwise why not (vehicle_sales.rs seller_after_fines).
	//! sellerNet: what the sale pays the seller after the title fee.
	static string FinesProblem(int fines, int sellerNet, bool accepted)
	{
		if (fines <= 0) return string.Empty;
		if (!accepted) return "You have " + RL_Utils.FormatMoney(fines) + " in unpaid fines. Accept that they're paid from the sale to list it.";
		if (fines > sellerNet) return "Your unpaid fines (" + RL_Utils.FormatMoney(fines) + ") are more than this sale pays you (" + RL_Utils.FormatMoney(sellerNet) + "). Pay at least " + RL_Utils.FormatMoney(fines - sellerNet) + " of them at the DMV (Plates and Tickets), or raise the price.";
		return string.Empty;
	}

	//! A vehicle showing a government plate can't be sold to another player (Blake 2026-11-08). The backend also refuses
	//! one whose registered plate is a government plate (vehicle_sales.rs has_government_plate), which covers a plate
	//! taken off with a kit. Server code: scans the plate slots, so not for per-frame action checks.
	static bool HasGovernmentPlate(IEntity vehicle)
	{
		return vehicle && RL_LicensePlateUtils.GetPlateTypeFromVehicle(vehicle) == RL_ELicensePlateType.GOV;
	}

	static string GovernmentPlateProblem() { return "Vehicles with a government plate can't be sold to other players."; }

	static string NotificationTitle() { return "TITLE OFFICE"; }

	//! Display name of a vehicle prefab, falling back to a generic word.
	static string VehicleName(string prefab)
	{
		string name = RL_ShopUtils.GetEntityDisplayName(prefab);
		if (name.IsEmpty()) return "vehicle";
		return name;
	}
}
