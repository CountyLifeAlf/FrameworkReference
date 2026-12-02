class RL_BoloData : JsonApiStruct
{
    protected int id;
    protected string boloType;
    protected string vehicleName;
    protected string vehicleColor;
    protected string licensePlate;
    protected string suspectName;
    protected string suspectDescription;
    protected string lastKnownLocation;
    protected string directionOfTravel;
    protected string riskLevel;
    protected string reason;
    protected int issuerCid;
    protected string issuerName;
    protected int createdAt;

    void RL_BoloData()
    {
        RegV("id");
        RegV("boloType");
        RegV("vehicleName");
        RegV("vehicleColor");
        RegV("licensePlate");
        RegV("suspectName");
        RegV("suspectDescription");
        RegV("lastKnownLocation");
        RegV("directionOfTravel");
        RegV("riskLevel");
        RegV("reason");
        RegV("issuerCid");
        RegV("issuerName");
        RegV("createdAt");
    }

    int GetId()
    {
        return id;
    }

    string GetBoloType()
    {
        return boloType;
    }

    string GetVehicleName()
    {
        return vehicleName;
    }

    string GetVehicleColor()
    {
        return vehicleColor;
    }

    string GetLicensePlate()
    {
        return licensePlate;
    }

    string GetSuspectName()
    {
        return suspectName;
    }

    string GetSuspectDescription()
    {
        return suspectDescription;
    }

    string GetLastKnownLocation()
    {
        return lastKnownLocation;
    }

    string GetDirectionOfTravel()
    {
        return directionOfTravel;
    }

    string GetRiskLevel()
    {
        return riskLevel;
    }

    string GetReason()
    {
        return reason;
    }

    int GetIssuerCid()
    {
        return issuerCid;
    }

    string GetIssuerName()
    {
        return issuerName;
    }

    int GetCreatedAt()
    {
        return createdAt;
    }

    bool IsVehicle()
    {
        return boloType == "vehicle";
    }

    bool IsPerson()
    {
        return boloType == "person";
    }

    string GetDisplayTitle()
    {
        if (IsVehicle())
        {
            if (!vehicleName.IsEmpty())
                return vehicleName;
            return "Unknown Vehicle";
        }
        else
        {
            if (!suspectName.IsEmpty())
                return suspectName;
            return "Unknown Suspect";
        }
    }

    string GetDisplaySubtitle()
    {
        string subtitle = "";
        if (!lastKnownLocation.IsEmpty())
            subtitle = string.Format("Location: %1", lastKnownLocation);
        if (!directionOfTravel.IsEmpty())
        {
            if (!subtitle.IsEmpty())
                subtitle = string.Format("%1 | %2", subtitle, directionOfTravel);
            else
                subtitle = directionOfTravel;
        }
        return subtitle;
    }

    string GetTimeAgo()
    {
        if (createdAt <= 0)
            return "Unknown";

        int currentTime = RL_Utils.GetSyncedUnixTime();
        int deltaSeconds = currentTime - createdAt;

        if (deltaSeconds < 60)
            return "Just now";

        int deltaMinutes = deltaSeconds / 60;
        if (deltaMinutes < 60)
            return string.Format("%1m ago", deltaMinutes);

        int deltaHours = deltaMinutes / 60;
        if (deltaHours < 24)
            return string.Format("%1h ago", deltaHours);

        int deltaDays = deltaHours / 24;
        return string.Format("%1d ago", deltaDays);
    }
}
