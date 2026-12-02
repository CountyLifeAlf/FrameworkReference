modded class SCR_ChimeraCharacter
{
	protected static const ResourceName RL_STINGRAY_TAHOE_VIP = "{97E46A498B5D439F}Prefabs/ARGH_Vehicles_V1/Tahoe_2026/Tahoe_PPV_VIP.et";
	protected static const ResourceName RL_STINGRAY_TAHOE_PSD = "{F9006292D05B4FBA}Prefabs/ARGH_Vehicles_V1/Tahoe_2026/Tahoe_PPV_PSD.et";
	protected static const ResourceName RL_STINGRAY_TAHOE_SERT = "{97189B8A4B62A99E}Prefabs/ARGH_Vehicles_V1/Tahoe_2026/Tahoe_PPV_sert.et";
	protected static const string RL_STINGRAY_VEHICLE_REQUIRED = "You must be seated in a Tahoe PPV VIP, PSD or SERT PPV to ping a cellphone.";
	protected static const int RL_PING_MARKER_LIFETIME_MS = 120000;
	protected int m_iWarrantPingRequestTime = -1;
	protected IEntity m_warrantPingMarker;
	protected SCR_AudioSource m_warrantPingSound;
	protected static int s_iStingrayNextSessionId;
	protected int m_iStingraySessionId;
	protected bool m_bStingrayDeleted;
	protected int m_iStingrayPingId;
	protected int m_iStingrayServerPingId;
	protected bool m_bStingrayScanPending;
	protected RL_StingrayMenu m_stingrayPingMenu;
	// Server: when this deputy last pinged, and when this character's cellphone was last pinged (tick ms, -1 = never).
	// They live on the character, so nothing grows per player; respawning resets them.
	protected static const int RL_STINGRAY_COOLDOWN_MS = 60000;
	protected int m_iStingrayDeputyPingAt = -1;
	protected int m_iStingrayTargetPingAt = -1;

	protected static int StingrayCooldownRemaining(int lastPingAt, int now)
	{
		if (lastPingAt == -1) return 0;
		int elapsed = now - lastPingAt;
		if (elapsed < 0 || elapsed >= RL_STINGRAY_COOLDOWN_MS) return 0;
		return RL_STINGRAY_COOLDOWN_MS - elapsed;
	}

	int GetStingrayTargetCooldownRemaining(int now)
	{
		return StingrayCooldownRemaining(m_iStingrayTargetPingAt, now);
	}

	void SetStingrayTargetPinged(int now)
	{
		m_iStingrayTargetPingAt = now;
	}

	int GetStingraySessionId()
	{
		if (!Replication.IsServer() || m_bStingrayDeleted || IsDeleted()) return 0;
		if (m_iStingraySessionId == 0)
		{
			s_iStingrayNextSessionId++;
			m_iStingraySessionId = s_iStingrayNextSessionId;
		}
		return m_iStingraySessionId;
	}

	bool MatchesStingraySession(int sessionId, int playerId)
	{
		if (m_bStingrayDeleted || IsDeleted() || sessionId <= 0 || sessionId != m_iStingraySessionId) return false;
		PlayerManager manager = GetGame().GetPlayerManager();
		return manager && manager.GetPlayerIdFromControlledEntity(this) == playerId;
	}

	bool CanPingWarrantPhone()
	{
		if (!IsPolice()) return false;
		int department = GetPoliceDept();
		return department == 3 || department == 5 || department == 9;
	}

	bool HasWarrantPingPhone()
	{
		return RL_PhoneUtils.HasCarriedPhone(this);
	}

	protected bool IsInStingrayVehicle()
	{
		CompartmentAccessComponent access = GetCompartmentAccessComponent();
		if (!access || !access.IsInCompartment() || access.IsGettingOut()) return false;
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(this);
		if (!vehicle || vehicle.IsDeleted() || !vehicle.GetPrefabData()) return false;
		// Match the occupied vehicle's exact prefab, allowing any seat in these variants.
		ResourceName prefab = vehicle.GetPrefabData().GetPrefabName();
		return prefab == RL_STINGRAY_TAHOE_VIP || prefab == RL_STINGRAY_TAHOE_PSD || prefab == RL_STINGRAY_TAHOE_SERT;
	}

	void PingWarrantPhone(int targetCharacterId)
	{
		if (IsDeleted() || RL_Utils.GetLocalCharacter() != this || !CanPingWarrantPhone() || IsSpamming()) return;
		if (!IsInStingrayVehicle())
		{
			StingrayReport(RL_STINGRAY_VEHICLE_REQUIRED, true);
			return;
		}
		m_iStingrayPingId++;
		m_stingrayPingMenu = m_stingrayMenu;
		if (m_stingrayPingMenu) m_stingrayPingMenu.BeginTracking();
		Rpc(RpcAsk_PingWarrantPhone, targetCharacterId, m_iStingrayPingId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PingWarrantPhone(int targetCharacterId, int requestId)
	{
		if (!Replication.IsServer() || IsDeleted()) return;
		// Throttle even malformed/unauthorized RPCs before logging or returning feedback.
		int now = System.GetTickCount();
		if (m_iWarrantPingRequestTime != -1 && now - m_iWarrantPingRequestTime >= 0 && now - m_iWarrantPingRequestTime < 1250) return;
		m_iWarrantPingRequestTime = now;
		if (m_bStingrayScanPending) return;
		RL_Utils.LogRpcAsk("RpcAsk_PingWarrantPhone", this);
		if (!CanPingWarrantPhone() || !RL_Utils.CanPerformAction(this))
		{
			FailStingrayPing(requestId, "Cellphone ping requires an available Police deputy in department 3, 5 or 9.");
			return;
		}
		PlayerManager manager = GetGame().GetPlayerManager();
		if (!manager || manager.GetPlayerIdFromControlledEntity(this) <= 0)
		{
			FailStingrayPing(requestId, "Tracking canceled. Your character is no longer available.");
			return;
		}
		// Resolve current occupancy on the server; never accept a client vehicle claim.
		// Vehicle rejection happens before consuming the deputy's ping cooldown.
		if (!IsInStingrayVehicle())
		{
			FailStingrayPing(requestId, RL_STINGRAY_VEHICLE_REQUIRED);
			return;
		}
		if (!HasWarrantPingPhone())
		{
			FailStingrayPing(requestId, "You need your Roleplay Radio cellphone to request a ping.");
			return;
		}
		int remaining = StingrayCooldownRemaining(m_iStingrayDeputyPingAt, now);
		if (remaining > 0)
		{
			FailStingrayPing(requestId, string.Format("Wait %1 seconds before pinging another cellphone.", Math.Ceil(remaining / 1000.0)));
			return;
		}
		if (targetCharacterId <= 0 || targetCharacterId == GetCharacterId().ToInt())
		{
			FailStingrayPing(requestId, "Select another player's warrant to track their cellphone.");
			return;
		}
		// A recently pinged cellphone is refused before the deputy's cooldown is spent.
		int targetRemaining;
		SCR_ChimeraCharacter pingTarget = RL_Utils.FindCharacterById(targetCharacterId.ToString());
		if (pingTarget && !pingTarget.IsDeleted())
			targetRemaining = pingTarget.GetStingrayTargetCooldownRemaining(now);
		if (targetRemaining > 0)
		{
			FailStingrayPing(requestId, string.Format("This cellphone was recently pinged. Try again in %1 seconds.", Math.Ceil(targetRemaining / 1000.0)));
			return;
		}
		// Unavailable phones also consume an attempt, preventing rapid inventory probing.
		m_iStingrayDeputyPingAt = now;
		m_bStingrayScanPending = true;
		m_iStingrayServerPingId = requestId;
		RL_StingrayDbHelper.GetInstance().QueueScan(this, targetCharacterId, requestId);
	}

	void CompleteStingrayScan(int targetCharacterId, int requestId)
	{
		if (!Replication.IsServer() || IsDeleted() || !m_bStingrayScanPending || requestId != m_iStingrayServerPingId) return;
		m_bStingrayScanPending = false;
		PlayerManager manager = GetGame().GetPlayerManager();
		if (!manager || manager.GetPlayerIdFromControlledEntity(this) <= 0 || !CanPingWarrantPhone() || !RL_Utils.CanPerformAction(this))
		{
			FailStingrayPing(requestId, "Tracking canceled. Your character is no longer available or authorized.");
			return;
		}
		if (!IsInStingrayVehicle())
		{
			FailStingrayPing(requestId, RL_STINGRAY_VEHICLE_REQUIRED);
			return;
		}
		if (!HasWarrantPingPhone())
		{
			FailStingrayPing(requestId, "Tracking canceled. You must keep your Roleplay Radio cellphone with you.");
			return;
		}
		int now = System.GetTickCount();
		SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(targetCharacterId.ToString());
		if (!target || target.IsDeleted() || !target.IsValidCharacter() || target.GetCharacterId() != targetCharacterId.ToString() || manager.GetPlayerIdFromControlledEntity(target) <= 0 || !target.HasWarrantPingPhone())
		{
			FailStingrayPing(requestId, "Cellphone could not be reached. The player must be online and carrying their Roleplay Radio cellphone.");
			return;
		}
		// Another deputy pinged this cellphone during the scan: refund this deputy's attempt.
		int targetRemaining = target.GetStingrayTargetCooldownRemaining(now);
		if (targetRemaining > 0)
		{
			m_iStingrayDeputyPingAt = -1;
			FailStingrayPing(requestId, string.Format("This cellphone was recently pinged. Try again in %1 seconds.", Math.Ceil(targetRemaining / 1000.0)));
			return;
		}
		target.SetStingrayTargetPinged(now);
		vector position = target.GetOrigin();
		float distance = vector.Distance(GetOrigin(), position);
		Rpc(RpcDo_WarrantPhonePingResult, requestId, target.GetCharacterName(), position, distance);
		target.ReceiveWarrantPhonePing();
	}

	protected void FailStingrayPing(int requestId, string message)
	{
		if (Replication.IsServer() && !IsDeleted()) Rpc(RpcDo_StingrayPingFailed, requestId, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StingrayPingFailed(int requestId, string message)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this || requestId != m_iStingrayPingId) return;
		// The console shows the reason; a notification only when the Stingray screen is gone.
		if (!m_stingrayPingMenu)
			RL_Utils.Notify(message, "STINGRAY", 8, RL_NotificationType.ERROR);
		FinishStingrayTracking(message);
	}

	// Operator feedback: the Stingray console when it is open, otherwise a notification.
	protected void StingrayReport(string message, bool error)
	{
		RL_StingrayMenu menu = m_stingrayPingMenu;
		if (!menu)
			menu = m_stingrayMenu;
		if (menu)
		{
			menu.Report(message, error);
			return;
		}
		int type = RL_NotificationType.SUCCESS;
		if (error)
			type = RL_NotificationType.ERROR;
		RL_Utils.Notify(message, "STINGRAY", 8, type);
	}

	protected void FinishStingrayTracking(string message)
	{
		if (m_stingrayPingMenu) m_stingrayPingMenu.EndTracking(message);
		m_stingrayPingMenu = null;
	}

	void ReleaseStingrayTracking(RL_StingrayMenu menu)
	{
		if (m_stingrayPingMenu == menu) m_stingrayPingMenu = null;
	}

	// Called by the server on the target; only that phone's owner receives the buzz.
	void ReceiveWarrantPhonePing()
	{
		if (Replication.IsServer() && !IsDeleted()) Rpc(RpcDo_WarrantPhonePingBuzz);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WarrantPhonePingBuzz()
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this) return;
		RL_Utils.Notify("Your phone suddenly has turned on and showed the location services are in use", "PHONE", 10, RL_NotificationType.WARNING);
		StopWarrantPhonePingSound();
		if (!SCR_SoundManagerModule.GetInstance(GetGame().GetWorld())) return;
		// A separate source preserves any active call/ringtone.
		m_warrantPingSound = PlayCommonSoundLocally("SOUND_PHONEPINGBUZZ");
		GetGame().GetCallqueue().CallLater(StopWarrantPhonePingSound, 2000, false);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WarrantPhonePingResult(int requestId, string name, vector position, float distance)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this || requestId != m_iStingrayPingId) return;
		if (!CanPingWarrantPhone())
		{
			FinishStingrayTracking("Tracking canceled. You are no longer authorized.");
			return;
		}
		ClearWarrantPhonePingMarker();
		// The lower-level helper supports listen-server owners too. Disable its RplId
		// expiry: the client-only prefab disables replication, so own cleanup directly.
		m_warrantPingMarker = RL_MapUtils.CreateMarker(position, "Cellphone ping: " + name, "WAYPOINT", Color.FromRGBA(255, 165, 0, 255), 0, true);
		if (!m_warrantPingMarker)
		{
			StingrayReport("Fix received, but the map marker could not be created.", true);
			FinishStingrayTracking("Tracking completed, but the map marker could not be created.");
			return;
		}
		GetGame().GetCallqueue().CallLater(ClearWarrantPhonePingMarker, RL_PING_MARKER_LIFETIME_MS, false);
		bool hasConsole = m_stingrayPingMenu != null;
		if (hasConsole)
			m_stingrayPingMenu.ShowFix(name, distance, position[1]);
		FinishStingrayTracking("Tracking complete. Cellphone marked on the map.");
		if (!hasConsole)
			RL_Utils.Notify(string.Format("Cellphone has been pinged and marked on the map\nDetails\nName: %1\nMeters Away: %2 m\nElevation: %3 m ASL", name, Math.Round(distance), Math.Round(position[1])), "STINGRAY", 15, RL_NotificationType.SUCCESS);
	}

	protected void ClearWarrantPhonePingMarker()
	{
		if (GetGame()) GetGame().GetCallqueue().Remove(ClearWarrantPhonePingMarker);
		if (m_warrantPingMarker && !m_warrantPingMarker.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(m_warrantPingMarker);
		m_warrantPingMarker = null;
	}

	protected void StopWarrantPhonePingSound()
	{
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(StopWarrantPhonePingSound);
			if (m_warrantPingSound && GetGame().GetWorld())
			{
				SCR_SoundManagerModule manager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
				if (manager) manager.TerminateAudioSource(m_warrantPingSound);
			}
		}
		m_warrantPingSound = null;
	}

	// Called by the controller's OnDelete while the native owner still exists.
	void CleanupStingrayOnDelete()
	{
		m_bStingrayDeleted = true;
		m_iStingraySessionId = 0;
		m_bStingrayScanPending = false;
		if (m_stingrayPingMenu) m_stingrayPingMenu.OnStingrayCharacterDeleted();
		if (m_stingrayMenu && m_stingrayMenu != m_stingrayPingMenu) m_stingrayMenu.OnStingrayCharacterDeleted();
		m_stingrayPingMenu = null;
		m_stingrayMenu = null;
		m_iStingrayRequestId++;
		ClearWarrantPhonePingMarker();
		StopWarrantPhonePingSound();
	}

    protected RL_StingrayMenu m_stingrayMenu;
    protected int m_iStingrayRequestId;
    protected int m_iStingrayServerListRequestId;
    protected int m_iStingrayListTime = -1;

    void LoadStingrayWarrants(RL_StingrayMenu menu)
    {
        if (RL_Utils.GetLocalCharacter() != this || !CanPingWarrantPhone()) return;
        m_stingrayMenu = menu;
        m_iStingrayRequestId++;
        Rpc(RpcAsk_LoadStingrayWarrants, m_iStingrayRequestId);
    }

    void ReleaseStingrayMenu(RL_StingrayMenu menu)
    {
        if (m_stingrayPingMenu == menu) m_stingrayPingMenu = null;
        if (m_stingrayMenu != menu) return;
        m_stingrayMenu = null;
        m_iStingrayRequestId++;
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_LoadStingrayWarrants(int requestId)
    {
        if (!Replication.IsServer() || IsDeleted() || !IsValidCharacter() || !CanPingWarrantPhone()) return;
        m_iStingrayServerListRequestId = requestId;
        int now = System.GetTickCount();
        if (m_iStingrayListTime != -1 && now - m_iStingrayListTime >= 0 && now - m_iStingrayListTime < 2000)
        {
            SendStingrayWarrantsResult(requestId, false, "");
            return;
        }
        m_iStingrayListTime = now;
        RL_StingrayDbHelper.GetInstance().LoadWarrants(this, requestId);
    }

    void SendStingrayWarrantsResult(int requestId, bool success, string data)
    {
        if (!Replication.IsServer() || IsDeleted() || !IsValidCharacter() || !CanPingWarrantPhone()) return;
        if (m_bStingrayDeleted || requestId != m_iStingrayServerListRequestId) return;
        Rpc(RpcDo_StingrayWarrantsResult, requestId, success, data);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_StingrayWarrantsResult(int requestId, bool success, string data)
    {
        if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this || !CanPingWarrantPhone()) return;
        if (!m_stingrayMenu || requestId != m_iStingrayRequestId) return;
        array<ref RL_WarrantData> warrants;
        if (success)
        {
            JsonLoadContext context = new JsonLoadContext();
            success = context.LoadFromString(data) && context.ReadValue("data", warrants);
        }
        m_stingrayMenu.FillWarrantsList(success, warrants);
    }
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character) character.CleanupStingrayOnDelete();
		super.OnDelete(owner);
	}
}
