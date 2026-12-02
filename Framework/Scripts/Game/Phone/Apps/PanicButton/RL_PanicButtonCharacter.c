modded class SCR_ChimeraCharacter
{
	protected IEntity m_panicAlertMarker;
	protected const float m_fPanicMarkerDisplayTime = 600000;
	protected const string m_sPanicAlertSound = "SOUND_PANIC";
	protected const string m_sPanicAlertTitle = "OFFICER IN DISTRESS";
	protected static const ResourceName m_sPanicButtonPrefab = "{28B43E14AFEE0B40}Prefabs/Items/PanicButton.et";
	protected int m_iPanicButtonLastUseTime = -1;
	protected const int m_iPanicButtonCooldown = 60000;
	// Server cooldown in seconds; a little under the client's 60 s so RPC latency and whole-second time never refuse a legitimate press.
	protected const int m_iPanicButtonServerCooldown = 55;
	protected int m_iPanicButtonServerNextUse = 0;

	bool IsPanicButtonOnCooldown()
	{
		int currentTime = System.GetTickCount();
		if (m_iPanicButtonLastUseTime == -1) return false;

		int diff = currentTime - m_iPanicButtonLastUseTime;
		if (diff < m_iPanicButtonCooldown)
		{
			int remainingSeconds = (m_iPanicButtonCooldown - diff) / 1000;
			RL_Utils.Notify(string.Format("Panic button on cooldown. Wait %1 seconds.", remainingSeconds), "Panic Button", 5, RL_NotificationType.ERROR);
			return true;
		}

		return false;
	}

	void SetPanicButtonUsed()
	{
		m_iPanicButtonLastUseTime = System.GetTickCount();
	}

	bool HasPanicButton()
	{
		return RL_InventoryUtils.GetAmount(this, m_sPanicButtonPrefab, true) > 0;
	}

	void SendPanicAlert()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		Rpc(RpcAsk_SendPanicAlert);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SendPanicAlert()
	{
		RL_Utils.LogRpcAsk("RpcAsk_SendPanicAlert", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		// Dedicated only: listen/Workbench share the character's anti-spam timestamp with the local UI.
		if (RplSession.Mode() == RplMode.Dedicated && IsSpamming()) return;

		// IsSpamming's timestamp is shared by every action, so the panic cooldown is tracked separately.
		int currentTime = System.GetUnixTime();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());

		if (m_iPanicButtonServerNextUse > currentTime)
		{
			Print("[RL_PanicButtonCharacter] excessive RpcAsk_SendPanicAlert for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Panic button excessive SendPanicAlert");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		if (!IsPolice())
		{
			Print("[RL_PanicButtonCharacter] non-police RpcAsk_SendPanicAlert for cid=" + GetCharacterId());
			jsonData.WriteValue("type", "Panic button not police");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		// Inventory and incapacitation can change in flight, so a legitimate client can trip these: refuse without a cheater log.
		if (!HasPanicButton()) return;
		if (IsIncapacitated()) return;

		m_iPanicButtonServerNextUse = currentTime + m_iPanicButtonServerCooldown;

		int callerCid = GetCharacterId().ToInt();
		string callerName = GetCharacterName();
		string message = "Officer " + callerName + " has activated their panic button!";
		string markerText = m_sPanicAlertTitle + "\n" + callerName;
		CreatePanicAlertMarker(GetOrigin(), message, callerName, markerText);
		int markerRplId = 0;
		if (m_panicAlertMarker)
			markerRplId = RL_MapUtils.GetMarkerRplId(m_panicAlertMarker);

		RL_Utils.NotifyAllPoliceWithPanicSound(message, m_sPanicAlertTitle, m_sPanicAlertSound, m_sPanicButtonPrefab, "Panic Button", GetOrigin(), callerCid, callerName, 600, markerRplId);
	}

	void CreatePanicAlertMarker(vector position, string message, string playerName, string markerText)
	{
		if (!Replication.IsServer()) return;

		DeletePanicAlertMarker();
		m_panicAlertMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
			position,
			"{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et",
			markerText,
			m_fPanicMarkerDisplayTime
		);
	}

	void DeletePanicAlertMarker()
	{
		if (!Replication.IsServer()) return;

		if (m_panicAlertMarker)
		{
			int markerRplId = RL_MapUtils.GetMarkerRplId(m_panicAlertMarker);
			if (markerRplId != 0)
			{
				RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
				dispatchHelper.ResolveEmergencyByMarker(markerRplId);
			}

			RL_MapUtils.CancelMarkerDeletion(m_panicAlertMarker);
			RL_MapUtils.DeleteMarkerEntity(m_panicAlertMarker);
			m_panicAlertMarker = null;
		}
	}
}
