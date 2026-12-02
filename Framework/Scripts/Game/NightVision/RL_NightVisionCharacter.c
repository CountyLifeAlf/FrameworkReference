modded class SCR_ChimeraCharacter
{
	protected static const float NIGHT_VISION_TOGGLE_COOLDOWN_MS = 500;

	//! Per character, dies with the entity
	protected WorldTimestamp m_NightVisionLastToggle;

	//------------------------------------------------------------------------------------------------
	//! Owner: flip the goggles on the worn helmet up or down. The wearer decides; the server relays it.
	void ToggleNightVision()
	{
		if (IsDeleted())
			return;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.FindOnCharacter(this);
		if (!nightVision)
			return;

		Rpc(RpcAsk_SetNightVisionLowered, !nightVision.IsLowered());
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: the charge the wearer's machine drained the battery to, sent every 10 % lost and when it runs dry
	void ReportNightVisionCharge(int batteryEpoch, float charge)
	{
		if (IsDeleted())
			return;

		Rpc(RpcAsk_ReportNightVisionCharge, batteryEpoch, charge);
	}

	//------------------------------------------------------------------------------------------------
	//! Relay only: the client is trusted with its own goggles (Blake, 2026-10-23). The cooldown just keeps a
	//! spamming client from flickering his goggles for everyone else. Refusals stay quiet.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetNightVisionLowered(bool lowered)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SetNightVisionLowered", this);
		if (IsDeleted())
			return;

		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return;

		WorldTimestamp now = world.GetServerTimestamp();
		if (m_NightVisionLastToggle && now.DiffMilliseconds(m_NightVisionLastToggle) < NIGHT_VISION_TOGGLE_COOLDOWN_MS)
			return;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.FindOnCharacter(this);
		if (!nightVision)
			return;

		m_NightVisionLastToggle = now;
		nightVision.SetLowered_S(lowered);
	}

	//------------------------------------------------------------------------------------------------
	//! Trusted on purpose: at worst a cheater keeps his own battery charged
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ReportNightVisionCharge(int batteryEpoch, float charge)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ReportNightVisionCharge", this);
		if (IsDeleted())
			return;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.FindOnCharacter(this);
		if (!nightVision)
			return;

		nightVision.ApplyChargeReport_S(batteryEpoch, Math.Clamp(charge, 0, 1));
	}
}
