modded class SCR_ChimeraCharacter
{
	protected static const float FUEL_MAX_DISTANCE = 15.0;

	protected RplId m_FuelOwnerRplId_Pending;
	protected RplId m_FuelStationRplId_Pending;
	protected float m_fFuelToAdd_Pending;
	protected int m_iFuelCost_Pending;

	protected bool m_bFuelProgressActive = false;
	protected Widget m_wFuelProgressBar;
	protected RL_Hud m_FuelHud;

	void ~SCR_ChimeraCharacter()
	{
		if (m_FuelOwnerRplId_Pending.IsValid())
			CancelFuelOnServer();
	}

	void StartFuelProgress(RplId ownerRplId, RplId stationRplId, float fuelToAdd, int totalCost, int progressTimeMs)
	{
		CancelFuelOnServer();

		m_FuelOwnerRplId_Pending = ownerRplId;
		m_FuelStationRplId_Pending = stationRplId;
		m_fFuelToAdd_Pending = fuelToAdd;
		m_iFuelCost_Pending = totalCost;

		Rpc(RpcDo_StartFuelProgress, totalCost, progressTimeMs);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_StartFuelProgress(int totalCost, int progressTimeMs)
	{
		if (RL_Utils.IsDedicatedServer() || m_bFuelProgressActive) return;

		m_FuelHud = RL_Hud.GetCurrentInstance();
		if (!m_FuelHud) { Rpc(RpcAsk_CancelFuelProgress_Server); return; }

		string label;
		if (totalCost > 0)
			label = string.Format("Refueling ($%1)", totalCost);
		else
			label = "Refueling...";

		m_wFuelProgressBar = m_FuelHud.CreateActionProgressBar(label, progressTimeMs);
		if (!m_wFuelProgressBar) { Rpc(RpcAsk_CancelFuelProgress_Server); return; }

		m_bFuelProgressActive = true;

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(FuelProgressLoop, 500, false, System.GetUnixTime(), GetOrigin(), progressTimeMs);
	}

	protected void FuelProgressLoop(int startTime, vector startPos, int durationMs)
	{
		if (!m_bFuelProgressActive) return;

		if (!RL_Utils.CanPerformAction(this) || vector.Distance(startPos, GetOrigin()) > 3.0)
		{
			EndFuelProgressBar();
			RL_Utils.Notify("Refueling cancelled.", "FUEL", 5, RL_NotificationType.ERROR);
			Rpc(RpcAsk_CancelFuelProgress_Server);
			return;
		}

		if ((System.GetUnixTime() - startTime) * 1000 >= durationMs)
		{
			EndFuelProgressBar();
			Rpc(RpcAsk_ConfirmFuelPurchase_Server);
			return;
		}

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(FuelProgressLoop, 500, false, startTime, startPos, durationMs);
	}

	protected void EndFuelProgressBar()
	{
		m_bFuelProgressActive = false;
		if (m_FuelHud && m_wFuelProgressBar)
			m_FuelHud.OnProgressBarComplete(m_wFuelProgressBar);
		m_wFuelProgressBar = null;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ConfirmFuelPurchase_Server()
	{
		RL_Utils.LogRpcAsk("RpcAsk_ConfirmFuelPurchase_Server", this);
		if (IsDeleted()) return;
		if (!IsValidCharacter())
		{ ClearFuelPendingState(); return; }

		if (!RL_MedicalUtils.IsAlive(this))
		{ ClearFuelPendingState(); return; }

		IEntity ownerEntity = EPF_NetworkUtils.FindEntityByRplId(m_FuelOwnerRplId_Pending);
		if (!ownerEntity || vector.Distance(GetOrigin(), ownerEntity.GetOrigin()) > FUEL_MAX_DISTANCE)
		{
			Notify("Refuel failed, too far.", "FUEL");
			CancelFuelOnServer();
			return;
		}

		IEntity stationEntity = EPF_NetworkUtils.FindEntityByRplId(m_FuelStationRplId_Pending);
		SCR_FuelSupportStationComponent fuelStation;
		if (stationEntity)
			fuelStation = SCR_FuelSupportStationComponent.Cast(stationEntity.FindComponent(SCR_FuelSupportStationComponent));

		if (!fuelStation)
		{
			Notify("Refuel failed.", "FUEL");
			CancelFuelOnServer();
			return;
		}

		fuelStation.CompleteFuelPurchase(GetCharacterId(), m_FuelOwnerRplId_Pending, m_fFuelToAdd_Pending, m_iFuelCost_Pending);
		ClearFuelPendingState();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CancelFuelProgress_Server()
	{
		RL_Utils.LogRpcAsk("RpcAsk_CancelFuelProgress_Server", this);
		if (IsDeleted()) return;
		CancelFuelOnServer();
	}

	protected void CancelFuelOnServer()
	{
		IEntity stationEntity = EPF_NetworkUtils.FindEntityByRplId(m_FuelStationRplId_Pending);
		if (stationEntity)
		{
			SCR_FuelSupportStationComponent fuelStation = SCR_FuelSupportStationComponent.Cast(stationEntity.FindComponent(SCR_FuelSupportStationComponent));
			if (fuelStation)
				fuelStation.ClearPendingTransaction(m_FuelOwnerRplId_Pending);
		}
		ClearFuelPendingState();
	}

	protected void ClearFuelPendingState()
	{
		m_FuelOwnerRplId_Pending = RplId.Invalid();
		m_FuelStationRplId_Pending = RplId.Invalid();
		m_fFuelToAdd_Pending = 0;
		m_iFuelCost_Pending = 0;
	}
}
