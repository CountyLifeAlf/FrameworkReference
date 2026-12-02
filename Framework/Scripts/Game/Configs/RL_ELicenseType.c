enum ELicenseType {
	LICENSE_DRIVING = 1,
	LICENSE_GUNS = 2,
	LICENSE_IRON_PROCESSING = 3,
	LICENSE_COPPER_PROCESSING = 4,
	LICENSE_DIAMOND_PROCESSING = 5,
	LICENSE_SAND_PROCESSING = 6,
	LICENSE_FISHING = 8,
	LICENSE_COTTON = 9,
	LICENSE_TRUCK = 10,
	LICENSE_SECURITY = 11,
	LICENSE_HUNTING = 12,
	LICENSE_WEAPONS_MANUFACTURING = 13,
	LICENSE_HAZARDOUS_MATERIALS = 14,
	LICENSE_PILOT = 15,
	LICENSE_BOATING = 16
};


string GetLicenseName(ELicenseType licenseType, bool shortName = false) {
	if (shortName) return GetLicenseShortName(licenseType);

	switch (licenseType) {
		case ELicenseType.LICENSE_DRIVING:
			return "Driving License (D)";
		case ELicenseType.LICENSE_GUNS:
			return "Gun License (G)";
		case ELicenseType.LICENSE_IRON_PROCESSING:
			return "Iron Processing (IP)";
		case ELicenseType.LICENSE_COPPER_PROCESSING:
			return "Copper Processing (CP)";
		case ELicenseType.LICENSE_DIAMOND_PROCESSING:
			return "Diamond Processing (DP)";
		case ELicenseType.LICENSE_SAND_PROCESSING:
			return "Sand Processing (SP)";
		case ELicenseType.LICENSE_FISHING:
			return "Fishing License (F)";
		case ELicenseType.LICENSE_COTTON:
			return "Cotton License (C)";
		case ELicenseType.LICENSE_TRUCK:
			return "Truck License (CDL)";
		case ELicenseType.LICENSE_SECURITY:
			return "Security License (S)";
		case ELicenseType.LICENSE_HUNTING:
			return "Hunting License (H)";
		case ELicenseType.LICENSE_WEAPONS_MANUFACTURING:
			return "Weapons Manufacturing License (WM)";
		case ELicenseType.LICENSE_HAZARDOUS_MATERIALS:
			return "Hazardous Materials Endorsement (HME)";
		case ELicenseType.LICENSE_PILOT:
			return "Pilot License (P)";
		case ELicenseType.LICENSE_BOATING:
			return "Boaters License (B)";
	}

	return "Unknown";
}

string GetLicenseShortName(ELicenseType licenseType) {
	switch (licenseType) {
		case ELicenseType.LICENSE_DRIVING:
			return "D";
		case ELicenseType.LICENSE_GUNS:
			return "G";
		case ELicenseType.LICENSE_IRON_PROCESSING:
			return "IP";
		case ELicenseType.LICENSE_COPPER_PROCESSING:
			return "CP";
		case ELicenseType.LICENSE_DIAMOND_PROCESSING:
			return "DP";
		case ELicenseType.LICENSE_SAND_PROCESSING:
			return "SP";
		case ELicenseType.LICENSE_FISHING:
			return "F";
		case ELicenseType.LICENSE_COTTON:
			return "C";
		case ELicenseType.LICENSE_TRUCK:
			return "CDL";
		case ELicenseType.LICENSE_SECURITY:
			return "S";
		case ELicenseType.LICENSE_HUNTING:
			return "H";
		case ELicenseType.LICENSE_WEAPONS_MANUFACTURING:
			return "WM";
		case ELicenseType.LICENSE_HAZARDOUS_MATERIALS:
			return "HME";
		case ELicenseType.LICENSE_PILOT:
			return "P";
		case ELicenseType.LICENSE_BOATING:
			return "B";
	}

	return "U";
}

bool IsLicenseRevokable(int licenseType)
{
	switch (licenseType)
	{
		case ELicenseType.LICENSE_DRIVING:
		case ELicenseType.LICENSE_GUNS:
		case ELicenseType.LICENSE_FISHING:
		case ELicenseType.LICENSE_TRUCK:
		case ELicenseType.LICENSE_SECURITY:
		case ELicenseType.LICENSE_HUNTING:
		case ELicenseType.LICENSE_WEAPONS_MANUFACTURING:
		case ELicenseType.LICENSE_HAZARDOUS_MATERIALS:
		case ELicenseType.LICENSE_PILOT:
		case ELicenseType.LICENSE_BOATING:
			return true;
	}

	return false;
}
