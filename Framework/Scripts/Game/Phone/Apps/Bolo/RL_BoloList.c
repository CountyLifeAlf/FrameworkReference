// Server: the BOLO list a phone receives. The backend returns every active BOLO, most urgent first; a phone gets
// the first LIST_MAX of them, so a pile-up of BOLOs can't turn one refresh into a huge reliable RPC. The full list
// still feeds the MDT's BOLO counts (RL_MdtService.CountBolos reads the backend reply, not this one).
class RL_BoloList
{
	static const int LIST_MAX = 25;

	//! The backend reply unchanged when it already fits, otherwise its first LIST_MAX BOLOs with the same keys.
	static string TrimForPhone(string data)
	{
		array<ref RL_BoloData> bolos = {};
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(data) || !load.ReadValue("data", bolos) || bolos.Count() <= LIST_MAX)
			return data;

		array<ref RL_BoloListEntry> entries = {};
		foreach (RL_BoloData bolo : bolos)
		{
			if (!bolo)
				continue;
			if (entries.Count() >= LIST_MAX)
				break;

			RL_BoloListEntry entry = new RL_BoloListEntry();
			entry.id = bolo.GetId();
			entry.boloType = bolo.GetBoloType();
			entry.vehicleName = bolo.GetVehicleName();
			entry.vehicleColor = bolo.GetVehicleColor();
			entry.licensePlate = bolo.GetLicensePlate();
			entry.suspectName = bolo.GetSuspectName();
			entry.suspectDescription = bolo.GetSuspectDescription();
			entry.lastKnownLocation = bolo.GetLastKnownLocation();
			entry.directionOfTravel = bolo.GetDirectionOfTravel();
			entry.riskLevel = bolo.GetRiskLevel();
			entry.reason = bolo.GetReason();
			entry.issuerCid = bolo.GetIssuerCid();
			entry.issuerName = bolo.GetIssuerName();
			entry.createdAt = bolo.GetCreatedAt();
			entries.Insert(entry);
		}

		JsonSaveContext save = new JsonSaveContext();
		save.WriteValue("data", entries);
		return save.SaveToString();
	}
}

//! One BOLO as the phone receives it. Member names are the backend's JSON keys (RL_BoloData reads them).
class RL_BoloListEntry
{
	int id;
	string boloType;
	string vehicleName;
	string vehicleColor;
	string licensePlate;
	string suspectName;
	string suspectDescription;
	string lastKnownLocation;
	string directionOfTravel;
	string riskLevel;
	string reason;
	int issuerCid;
	string issuerName;
	int createdAt;
}
