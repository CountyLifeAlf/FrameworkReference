modded class SCR_ChimeraCharacter
{
    // Server-side limits for a BOLO (text from the client is never trusted).
    protected static const int BOLO_NAME_MAX = 64;
    protected static const int BOLO_SHORT_MAX = 32;
    protected static const int BOLO_PLATE_MAX = 16;
    protected static const int BOLO_LOCATION_MAX = 128;
    protected static const int BOLO_TEXT_MAX = 256;
    protected static const int BOLO_CREATE_COOLDOWN_MS = 10000;
    protected static const int BOLO_REMOVE_COOLDOWN_MS = 2000;
    protected int m_iLastBoloCreateTick;   // server
    protected int m_iLastBoloRemoveTick;   // server

    // Server: true (and the time recorded) when the officer may act; otherwise tells them how long to wait.
    protected bool BoloCooldownOk(inout int lastTick, int cooldownMs, string what)
    {
        int now = System.GetTickCount();
        if (lastTick != 0 && now - lastTick >= 0 && now - lastTick < cooldownMs)
        {
            Notify(string.Format("Wait %1 s before %2.", Math.Ceil((cooldownMs - (now - lastTick)) / 1000.0), what), "BOLO", 5, RL_NotificationType.ERROR);
            return false;
        }
        lastTick = now;
        return true;
    }

    protected RL_BoloMenu m_BoloMenu;   // client, owner only

    void ReleaseBoloMenu(RL_BoloMenu menu)
    {
        if (m_BoloMenu == menu)
            m_BoloMenu = null;
    }

    void GetActiveBolos(RL_BoloMenu menu)
    {
        m_BoloMenu = menu;
        Rpc(RpcAsk_GetActiveBolos, RL_ListCache.KnownHash("bolos"));
    }

    protected static string BoundBoloText(string text, int maxLength)
    {
        string cleaned = text;
        cleaned.Replace("\n", " ");
        cleaned = cleaned.Trim();
        if (cleaned.Length() > maxLength)
            cleaned = cleaned.Substring(0, maxLength);
        return cleaned;
    }

    //! knownHash: hash of the BOLO list this client already holds (0 = none); see RL_ListCache.
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetActiveBolos(int knownHash)
    {
        RL_Utils.LogRpcAsk("RpcAsk_GetActiveBolos", this);
        if (!Replication.IsServer() || IsDeleted())
            return;
        if (!IsPolice())
            return;
        RL_ListCache.ServerSetKnown(this, "bolos", knownHash);
        if (!RL_ListThrottle.Allow(this, RL_EListKind.BOLOS))
            return;

        RL_BoloDbHelper boloHelper = RL_BoloDbHelper.GetInstance();
        boloHelper.GetActiveBolos(this, "GetActiveBolosCallback");
    }

    void GetActiveBolosCallback(bool success, string results)
    {
        if (IsDeleted()) return;
        RplComponent rpl = RplComponent.Cast(FindComponent(RplComponent));
        if (!rpl) return;
        if (!success)
        {
            RL_ListCache.ServerSetKnown(this, "bolos", 0);
            Rpc(RpcDo_GetActiveBolosCallback, false, string.Empty);
            return;
        }
        string payload = RL_BoloList.TrimForPhone(results);
        if (RL_ListCache.ServerUnchanged(this, "bolos", payload))
        {
            Rpc(RpcDo_BolosUnchanged);
            return;
        }
        Rpc(RpcDo_GetActiveBolosCallback, true, payload);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_GetActiveBolosCallback(bool success, string results)
    {
        if (RL_Utils.IsDedicatedServer()) return;
        if (success)
            RL_ListCache.Store("bolos", results);
        else
            RL_ListCache.Forget("bolos");
        ShowBolos(success, results);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_BolosUnchanged()
    {
        if (RL_Utils.IsDedicatedServer()) return;
        ShowBolos(true, RL_ListCache.Get("bolos"));
    }

    protected void ShowBolos(bool success, string results)
    {
        if (IsDeleted()) return;

        array<ref RL_BoloData> castedResults = {};
        if (success)
        {
            JsonLoadContext loadContext = new JsonLoadContext();
            success = loadContext.LoadFromString(results) && loadContext.ReadValue("data", castedResults);
        }

        if (m_BoloMenu)
            m_BoloMenu.FillBoloList(success, castedResults);
    }

    void CreateBolo(RL_BoloMenu menu, string boloJson)
    {
        m_BoloMenu = menu;
        Rpc(RpcAsk_CreateBolo, boloJson, RL_Utils.GetPlayerId());
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_CreateBolo(string boloJson, int issuerPlayerId)
    {
        RL_Utils.LogRpcAsk("RpcAsk_CreateBolo", this);
        if (!Replication.IsServer() || IsDeleted())
            return;
        if (!IsPolice())
            return;
        if (!BoloCooldownOk(m_iLastBoloCreateTick, BOLO_CREATE_COOLDOWN_MS, "issuing another BOLO"))
            return;

        // The issuer is always the caller; the client-sent player id is ignored.
        SCR_ChimeraCharacter issuerCharacter = this;

        JsonLoadContext loadCtx = new JsonLoadContext();
        if (!loadCtx.LoadFromString(boloJson))
            return;

        string boloType, vehicleName, vehicleColor, licensePlate, suspectName, suspectDescription;
        string lastKnownLocation, directionOfTravel, riskLevel, reason;

        loadCtx.ReadValue("boloType", boloType);
        loadCtx.ReadValue("vehicleName", vehicleName);
        loadCtx.ReadValue("vehicleColor", vehicleColor);
        loadCtx.ReadValue("licensePlate", licensePlate);
        loadCtx.ReadValue("suspectName", suspectName);
        loadCtx.ReadValue("suspectDescription", suspectDescription);
        loadCtx.ReadValue("lastKnownLocation", lastKnownLocation);
        loadCtx.ReadValue("directionOfTravel", directionOfTravel);
        loadCtx.ReadValue("riskLevel", riskLevel);
        loadCtx.ReadValue("reason", reason);

        if (boloType != "vehicle" && boloType != "person")
            return;
        if (riskLevel != "LOW" && riskLevel != "MEDIUM" && riskLevel != "HIGH" && riskLevel != "CRITICAL")
            return;
        vehicleName = BoundBoloText(vehicleName, BOLO_NAME_MAX);
        vehicleColor = BoundBoloText(vehicleColor, BOLO_SHORT_MAX);
        licensePlate = BoundBoloText(licensePlate, BOLO_PLATE_MAX);
        suspectName = BoundBoloText(suspectName, BOLO_NAME_MAX);
        suspectDescription = BoundBoloText(suspectDescription, BOLO_TEXT_MAX);
        lastKnownLocation = BoundBoloText(lastKnownLocation, BOLO_LOCATION_MAX);
        directionOfTravel = BoundBoloText(directionOfTravel, BOLO_NAME_MAX);
        reason = BoundBoloText(reason, BOLO_TEXT_MAX);
        if (lastKnownLocation.IsEmpty() || reason.IsEmpty())
            return;
        if (boloType == "vehicle" && vehicleName.IsEmpty())
            return;
        if (boloType == "person" && suspectName.IsEmpty())
            return;

        // The persistent helper stores it, alerts every officer and reports back here by character ID.
        RL_BoloAlertHelper.GetInstance().BeginCreate(issuerCharacter, boloType, vehicleName, vehicleColor, licensePlate, suspectName, suspectDescription, lastKnownLocation, directionOfTravel, riskLevel, reason);
    }

    //! Server only, from RL_BoloAlertHelper.
    void SendBoloCreateResult(bool success)
    {
        if (!Replication.IsServer() || IsDeleted()) return;
        Rpc(RpcDo_CreateBoloResult, success);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_CreateBoloResult(bool success)
    {
        if (RL_Utils.IsDedicatedServer()) return;
        if (IsDeleted()) return;

        if (success)
        {
            RL_Utils.Notify("BOLO submitted successfully", "BOLO", 5, RL_NotificationType.SUCCESS);
            if (m_BoloMenu)
                m_BoloMenu.OnBoloResult(true, true);
        }
        else
        {
            RL_Utils.Notify("Failed to submit BOLO", "BOLO", 5, RL_NotificationType.ERROR);
        }
    }

    void RemoveBolo(RL_BoloMenu menu, int boloId)
    {
        m_BoloMenu = menu;
        Rpc(RpcAsk_RemoveBolo, boloId, RL_Utils.GetPlayerId());
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_RemoveBolo(int boloId, int removerPlayerId)
    {
        RL_Utils.LogRpcAsk("RpcAsk_RemoveBolo", this);
        if (!Replication.IsServer() || IsDeleted())
            return;
        if (!IsPolice())
            return;
        if (!BoloCooldownOk(m_iLastBoloRemoveTick, BOLO_REMOVE_COOLDOWN_MS, "removing another BOLO"))
            return;

        // The remover is always the caller; the client-sent player id is ignored.
        SCR_ChimeraCharacter removerCharacter = this;

        int removerCid = removerCharacter.GetCharacterId().ToInt();
        string removerName = removerCharacter.GetCharacterName();

        RL_BoloDbHelper boloHelper = RL_BoloDbHelper.GetInstance();
        boloHelper.RemoveBolo(boloId, removerCid, removerName, this, "RemoveBoloCallback");
    }

    void RemoveBoloCallback(bool success, string results)
    {
        if (IsDeleted()) return;
        RplComponent rpl = RplComponent.Cast(FindComponent(RplComponent));
        if (!rpl) return;
        Rpc(RpcDo_RemoveBoloCallback, success, results);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_RemoveBoloCallback(bool success, string results)
    {
        if (RL_Utils.IsDedicatedServer()) return;
        if (IsDeleted()) return;

        if (success)
        {
            RL_Utils.Notify("BOLO removed", "BOLO", 5, RL_NotificationType.SUCCESS);
            if (m_BoloMenu)
                m_BoloMenu.OnBoloResult(true, false);
        }
        else
        {
            RL_Utils.Notify("Failed to remove BOLO", "BOLO", 5, RL_NotificationType.ERROR);
        }
    }
}
