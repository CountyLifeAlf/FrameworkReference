class RL_DispatchData : JsonApiStruct
{
    protected int id;
    protected string type;
    protected string category;
    protected int callerCid;
    protected string callerName;
    protected string message;
    protected string title;
    protected string location;
    protected string status;
    protected int responderCid;
    protected string responderName;
    protected int markerId;
    protected int respondedAt;
    protected int createdAt;

    void RL_DispatchData()
    {
        RegV("id");
        RegV("type");
        RegV("category");
        RegV("callerCid");
        RegV("callerName");
        RegV("message");
        RegV("title");
        RegV("location");
        RegV("status");
        RegV("responderCid");
        RegV("responderName");
        RegV("markerId");
        RegV("respondedAt");
        RegV("createdAt");
    }

    int GetId()
    {
        return id;
    }

    string GetType()
    {
        return type;
    }

    string GetCategory()
    {
        return category;
    }

    int GetCallerCid()
    {
        return callerCid;
    }

    string GetCallerName()
    {
        return callerName;
    }

    string GetMessage()
    {
        return message;
    }

    string GetTitle()
    {
        return title;
    }

    string GetLocation()
    {
        return location;
    }

    string GetStatus()
    {
        return status;
    }

    int GetResponderCid()
    {
        return responderCid;
    }

    string GetResponderName()
    {
        return responderName;
    }

    int GetRespondedAt()
    {
        return respondedAt;
    }

    int GetMarkerId()
    {
        return markerId;
    }

    int GetCreatedAt()
    {
        return createdAt;
    }

    bool IsResponding()
    {
        return status == "responding";
    }

    bool IsActive()
    {
        return status == "active";
    }

    vector GetLocationVector()
    {
        if (location.IsEmpty())
            return vector.Zero;

        JsonLoadContext loadContext = new JsonLoadContext();
        if (!loadContext.LoadFromString(location))
            return vector.Zero;

        float x, y, z;
        loadContext.ReadValue("x", x);
        loadContext.ReadValue("y", y);
        loadContext.ReadValue("z", z);

        return Vector(x, y, z);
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
