// Owner-only presentation for the jobs: a server-timed progress bar (tree cutting) and the private delivery
// waypoint. The server owns all job state; nothing here is trusted.
modded class SCR_ChimeraCharacter
{
	protected Widget m_wJobProgress;
	protected IEntity m_eDeliveryMarker;
	protected int m_iDeliveryToken;	// client: identifies this instance in RL_DeliveryClient.s_iOwnerToken

	// ---- progress bar ----
	void ShowJobProgress(int milliseconds, string text)
	{
		if (!Replication.IsServer()) return;
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_JobProgress(milliseconds, text);
		else Rpc(RpcDo_JobProgress, milliseconds, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_JobProgress(int milliseconds, string text)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud && m_wJobProgress) hud.OnProgressBarComplete(m_wJobProgress);
		m_wJobProgress = null;
		if (milliseconds > 0 && hud) m_wJobProgress = hud.CreateActionProgressBar(text, milliseconds);
	}

	// ---- delivery waypoint (empty text clears it) ----
	void SetDeliveryWaypoint(vector position, string text, int stage)
	{
		if (!Replication.IsServer()) return;
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_DeliveryWaypoint(position, text, stage);
		else Rpc(RpcDo_DeliveryWaypoint, position, text, stage);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DeliveryWaypoint(vector position, string text, int stage)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		if (RL_Utils.GetLocalCharacter() != this) return;
		ClearDeliveryWaypointLocal();
		if (text.IsEmpty()) return;

		if (m_iDeliveryToken == 0)
		{
			RL_DeliveryClient.s_iLastToken++;
			m_iDeliveryToken = RL_DeliveryClient.s_iLastToken;
		}
		RL_DeliveryClient.s_iOwnerToken = m_iDeliveryToken;
		RL_DeliveryClient.s_iStage = stage;
		RL_DeliveryClient.s_vTarget = position;
		string iconName = "DELIVERY_POINT_JOB_START";
		if (stage == 2) iconName = "DELIVERY_POINT_DROPOFF";
		m_eDeliveryMarker = RL_MapUtils.CreateMarkerClient(position, text, iconName, Color.FromSRGBA(255, 200, 40, 255), 0);
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud) hud.SetWaypointPos(position);
	}

	protected void ClearDeliveryWaypointLocal()
	{
		if (m_eDeliveryMarker) RL_MapUtils.DeleteMarkerEntity(m_eDeliveryMarker);
		m_eDeliveryMarker = null;
		RL_DeliveryClient.s_iOwnerToken = 0;
		RL_DeliveryClient.s_iStage = 0;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud) hud.SetWaypointPos(vector.Zero);
	}

	//! Called from the controller's OnDelete while the character is still valid.
	//! A dead body is deleted only after control has moved on, so the client side can't use GetLocalCharacter():
	//! it clears whatever this character instance drew (its bar, and the waypoint if it set the current one).
	void CleanupJobsOnDelete()
	{
		if (Replication.IsServer()) RL_DeliveryJobManager.GetInstance().OnCharacterDeleted(GetCharacterId());

		if (m_wJobProgress)
		{
			RL_Hud hud = RL_Hud.GetCurrentInstance();
			if (hud) hud.OnProgressBarComplete(m_wJobProgress);
			m_wJobProgress = null;
		}
		if (m_iDeliveryToken != 0 && RL_DeliveryClient.s_iOwnerToken == m_iDeliveryToken)
		{
			ClearDeliveryWaypointLocal();
		}
		else if (m_eDeliveryMarker)
		{
			RL_MapUtils.DeleteMarkerEntity(m_eDeliveryMarker);
			m_eDeliveryMarker = null;
		}
	}
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character) character.CleanupJobsOnDelete();
		super.OnDelete(owner);
	}
}
