modded class SCR_ChimeraCharacter
{
    protected IEntity m_policeEmergencyMarker;
    protected IEntity m_emsEmergencyMarker;
	protected IEntity m_towOrderMarker;
	protected const float m_fTowOrderMarkerDisplayTime = 900000;
    protected const float m_fEmergencyMarkerDisplayTime = 600000;
    
    void SendEmergencyToPolice(string messageTitle, string message, string markerText)
    {
        Rpc(RpcAsk_SendEmergencyToPolice, messageTitle, message, markerText);
    }
    
    void SendEmergencyToEMS(string messageTitle, string message, string markerText)
    {
        Rpc(RpcAsk_SendEmergencyToEMS, messageTitle, message, markerText);
    }

	void SendTowOrder(string messageTitle, string message, string markerText) {
		Rpc(RpcAsk_SendTowOrder, messageTitle, message, markerText);
	}

	IEntity GetTowOrderMarker() { return m_towOrderMarker; }

    IEntity GetEmsEmergencyMarker()
    {
        return m_emsEmergencyMarker;
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SendEmergencyToPolice(string messageTitle, string message, string markerText)
	{
        RL_Utils.LogRpcAsk("RpcAsk_SendEmergencyToPolice", this);
        if (!Replication.IsServer() || IsDeleted())
            return;

		int callerCid = GetCharacterId().ToInt();
		string callerName = GetCharacterName();
		CreatePoliceEmergencyMarker(GetOrigin(), message, callerName, markerText);
		int markerRplId = 0;
		if (m_policeEmergencyMarker)
			markerRplId = RL_MapUtils.GetMarkerRplId(m_policeEmergencyMarker);
		RL_Utils.NotifyAllPolice(message, messageTitle, "911 Call", GetOrigin(), callerCid, callerName, 600, markerRplId);
    }
    
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SendEmergencyToEMS(string messageTitle, string message, string markerText)
	{
        RL_Utils.LogRpcAsk("RpcAsk_SendEmergencyToEMS", this);
        if (!Replication.IsServer() || IsDeleted())
            return;

		int callerCid = GetCharacterId().ToInt();
		string callerName = GetCharacterName();
		CreateEmsEmergencyMarker(GetOrigin(), markerText, m_fEmergencyMarkerDisplayTime);
		int markerRplId = 0;
		if (m_emsEmergencyMarker)
			markerRplId = RL_MapUtils.GetMarkerRplId(m_emsEmergencyMarker);
		RL_Utils.NotifyAllEMS(message, messageTitle, "911 Call", GetOrigin(), callerCid, callerName, 600, markerRplId);
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SendTowOrder(string messageTitle, string message, string markerText) {
		RL_Utils.LogRpcAsk("RpcAsk_SendTowOrder", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		int callerCid = GetCharacterId().ToInt();
		string callerName = GetCharacterName();
		CreateTowOrderMarker(GetOrigin(), markerText, m_fTowOrderMarkerDisplayTime);
		int markerRplId = 0;
		if (m_towOrderMarker) markerRplId = RL_MapUtils.GetMarkerRplId(m_towOrderMarker);
		RL_Utils.NotifyAllDPW(message, messageTitle, "Tow Order", GetOrigin(), callerCid, callerName, 900, markerRplId);
	}

    void CreatePoliceEmergencyMarker(vector position, string message, string playerName, string markerText)
    {
        if (!Replication.IsServer())
            return;
            
        DeletePoliceEmergencyMarker();
        
        m_policeEmergencyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
            position, 
            "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", 
            markerText,
            m_fEmergencyMarkerDisplayTime 
        );
    }
    
    void CreateEmsEmergencyMarker(vector position, string markerText, float displayTime)
    {
        if (!Replication.IsServer())
            return;
            
        DeleteEmsEmergencyMarker();
        
        m_emsEmergencyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
            position, 
            "{CB22E1D6A837B2DF}Prefabs/World/Locations/Common/RL_MapMarker_EmsEmergency.et", 
            markerText, 
            displayTime
        );
    }

	void CreateTowOrderMarker(vector position, string markerText, float displayTime) {
		if (!Replication.IsServer()) return;

		DeleteTowOrderMarker();

		m_towOrderMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
			position,
			"{9F6FB9D713F6F5C2}Prefabs/World/Locations/Common/RL_MapMarker_DpwTowOrder.et",
			markerText,
			displayTime
		);
	}

    void DeleteAllMarkers()
    {
        DeletePoliceEmergencyMarker();
        DeleteEmsEmergencyMarker();
		DeleteTowOrderMarker();
    }

    void DeletePoliceEmergencyMarker()
    {
        if (!Replication.IsServer())
            return;
            
        if (m_policeEmergencyMarker)
        {
            int markerRplId = RL_MapUtils.GetMarkerRplId(m_policeEmergencyMarker);
            if (markerRplId != 0)
            {
                RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
                dispatchHelper.ResolveEmergencyByMarker(markerRplId);
            }
            
            RL_MapUtils.CancelMarkerDeletion(m_policeEmergencyMarker);
            RL_MapUtils.DeleteMarkerEntity(m_policeEmergencyMarker);
            m_policeEmergencyMarker = null;
        }
    }
    
    void DeleteEmsEmergencyMarker()
    {
        if (!Replication.IsServer())
            return;
            
        if (m_emsEmergencyMarker)
        {
            int markerRplId = RL_MapUtils.GetMarkerRplId(m_emsEmergencyMarker);
            if (markerRplId != 0)
            {
                RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
                dispatchHelper.ResolveEmergencyByMarker(markerRplId);
            }
            
            RL_MapUtils.CancelMarkerDeletion(m_emsEmergencyMarker);
            RL_MapUtils.DeleteMarkerEntity(m_emsEmergencyMarker);
            m_emsEmergencyMarker = null;
        }
    }

	void DeleteTowOrderMarker() {
		if (!Replication.IsServer()) return;

		if (m_towOrderMarker) {
			int markerRplId = RL_MapUtils.GetMarkerRplId(m_towOrderMarker);
			if (markerRplId != 0) {
				RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
				dispatchHelper.ResolveEmergencyByMarker(markerRplId);
			}

			RL_MapUtils.CancelMarkerDeletion(m_towOrderMarker);
			RL_MapUtils.DeleteMarkerEntity(m_towOrderMarker);
			m_towOrderMarker = null;
		}
	}

    void ~SCR_ChimeraCharacter()
    {
        if (Replication.IsServer())
        {
            DeletePoliceEmergencyMarker();
            DeleteEmsEmergencyMarker();
			DeleteTowOrderMarker();
        }
    }
} 