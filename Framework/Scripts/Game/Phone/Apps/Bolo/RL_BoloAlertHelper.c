// Only value identifiers cross the asynchronous boundary; never retain an entity.
class RL_BoloCreateContext : Managed
{
	string m_sIssuerId;
	int m_iIssuerCid;
	string m_sIssuerName;
	string m_sAlert;
}

// Server only, persistent. Receives the BOLO create result, alerts every officer (notification, radio sound and a
// dispatch row) once the BOLO is stored, even if the issuer has left, then tells the issuer how it went.
class RL_BoloAlertHelper : Managed
{
	static const string DISPATCH_CATEGORY = "BOLO";
	static const int DISPATCH_AUTO_RESOLVE_S = 1800;

	protected static ref RL_BoloAlertHelper s_Instance;

	static RL_BoloAlertHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_BoloAlertHelper();
		return s_Instance;
	}

	// Fields are already validated and length-bounded by the caller.
	void BeginCreate(notnull SCR_ChimeraCharacter issuer, string boloType, string vehicleName, string vehicleColor, string licensePlate, string suspectName, string suspectDescription, string lastKnownLocation, string directionOfTravel, string riskLevel, string reason)
	{
		if (!Replication.IsServer()) return;

		RL_BoloCreateContext context = new RL_BoloCreateContext();
		context.m_sIssuerId = issuer.GetCharacterId();
		context.m_iIssuerCid = context.m_sIssuerId.ToInt();
		context.m_sIssuerName = issuer.GetCharacterName();
		context.m_sAlert = BuildAlert(boloType, vehicleName, vehicleColor, licensePlate, suspectName, lastKnownLocation, directionOfTravel, riskLevel, reason);

		RL_BoloDbHelper.GetInstance().CreateBolo(boloType, vehicleName, vehicleColor, licensePlate, suspectName, suspectDescription, lastKnownLocation, directionOfTravel, riskLevel, reason, context.m_iIssuerCid, context.m_sIssuerName, this, "OnCreateResult", context);
	}

	void OnCreateResult(bool success, string data, Managed callbackContext)
	{
		RL_BoloCreateContext context = RL_BoloCreateContext.Cast(callbackContext);
		if (!context) return;

		if (success)
		{
			// The route answers {"success": true, "id": N}; anything else counts as not stored.
			JsonLoadContext loadContext = new JsonLoadContext();
			bool stored;
			success = loadContext.LoadFromString(data) && loadContext.ReadValue("success", stored) && stored;
		}

		if (success)
			RL_Utils.NotifyAllPolice(context.m_sAlert, "BOLO", DISPATCH_CATEGORY, vector.Zero, context.m_iIssuerCid, context.m_sIssuerName, DISPATCH_AUTO_RESOLVE_S, 0);
		else
			PrintFormat("[RL_BoloAlertHelper] BOLO create failed issuer=%1", context.m_sIssuerId);

		SCR_ChimeraCharacter issuer = RL_Utils.FindCharacterById(context.m_sIssuerId);
		if (issuer && !issuer.IsDeleted())
			issuer.SendBoloCreateResult(success);
	}

	// e.g. "HIGH RISK vehicle: Red Sultan, plate ABC123 / Last seen: Pier, heading north / Reason: armed robbery"
	protected static string BuildAlert(string boloType, string vehicleName, string vehicleColor, string licensePlate, string suspectName, string lastKnownLocation, string directionOfTravel, string riskLevel, string reason)
	{
		string subject;
		if (boloType == "vehicle")
		{
			subject = vehicleName;
			if (!vehicleColor.IsEmpty()) subject = vehicleColor + " " + vehicleName;
			if (!licensePlate.IsEmpty()) subject = subject + ", plate " + licensePlate;
		}
		else
		{
			subject = suspectName;
		}

		string lastSeen = lastKnownLocation;
		if (!directionOfTravel.IsEmpty()) lastSeen = lastSeen + ", heading " + directionOfTravel;

		return string.Format("%1 RISK %2: %3\nLast seen: %4\nReason: %5", riskLevel, boloType, subject, lastSeen, reason);
	}
}
