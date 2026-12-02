// How many vehicles of one make (RL_EVehicleMake, read from the prefab) a player may own. Admin level 3 and above
// are exempt; Other (unclassified) vehicles are never limited. Garage rows only grow through dealership purchases,
// so a count loaded once and raised on each paid purchase stays correct for the character's lifetime.
class RL_VehicleOwnershipLimit
{
	static const int MAX_PER_MAKE = 10;
	static const int EXEMPT_ADMIN_LEVEL = 3;

	//! True when this character buying a vehicle of this make is limited.
	static bool Applies(SCR_ChimeraCharacter character, int make)
	{
		if (!character || character.GetAdminLevel() >= EXEMPT_ADMIN_LEVEL) return false;
		return RL_VehicleClassification.IsKnownMake(make);
	}

	static string LimitMessage(int make)
	{
		string text = "You already own " + MAX_PER_MAKE + " " + RL_VehicleClassification.MakeName(make) + " vehicles.";
		text += " The limit is " + MAX_PER_MAKE + " per make.";
		return text;
	}

	//! make -> vehicles owned, from a fetchgarage response; null when it can't be read. Every row counts, whatever
	//! its status (stored, out, impounded, chopped).
	static map<int, int> CountGarage(string garageJson)
	{
		if (garageJson.IsEmpty()) return null;
		RL_GarageArray garage = new RL_GarageArray();
		garage.ExpandFromRAW(garageJson);
		if (!garage.data) return null;

		map<int, int> counts = new map<int, int>();
		foreach (RL_GarageItem item : garage.data)
		{
			if (!item) continue;
			int make = RL_VehicleClassification.GetMake(item.GetPrefab());
			if (!RL_VehicleClassification.IsKnownMake(make)) continue;
			int count;
			counts.Find(make, count);
			counts.Set(make, count + 1);
		}
		return counts;
	}

	//! "make:count,make:count" for the owner RPC (at most one pair per make).
	static string Encode(map<int, int> counts)
	{
		string text;
		if (!counts) return text;
		for (int i = 0; i < counts.Count(); i++)
		{
			if (!text.IsEmpty()) text += ",";
			text += counts.GetKey(i).ToString() + ":" + counts.GetElement(i).ToString();
		}
		return text;
	}

	static map<int, int> Decode(string text)
	{
		map<int, int> counts = new map<int, int>();
		array<string> pairs = {};
		text.Split(",", pairs, true);
		foreach (string pair : pairs)
		{
			array<string> parts = {};
			pair.Split(":", parts, true);
			if (parts.Count() != 2) continue;
			int make = parts[0].ToInt();
			if (RL_VehicleClassification.IsKnownMake(make)) counts.Set(make, parts[1].ToInt());
		}
		return counts;
	}
}
