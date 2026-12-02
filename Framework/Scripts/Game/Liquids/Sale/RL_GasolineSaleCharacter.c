//! Gas pump sale requests (RL_GasolineSaleUI). The server derives the seller, the price and the rate; the client names
//! only the pump and the tanker. The tank's server timer drains it (RL_LiquidStorageComponent.StartSale) and the payout
//! goes through RL_GasolineSaleTxnHelper. Stop goes through RpcAsk_StopLiquidActivity (RL_LiquidCharacter.c).
modded class SCR_ChimeraCharacter
{
	//! The menu opens at the pump's prompt; this leaves room to walk around the island.
	protected static const float GASOLINE_SALE_PLAYER_DISTANCE = 25.0;
	protected static const int GASOLINE_QUOTE_COOLDOWN_MS = 2000;

	//! Last price request. Per character, gone with it.
	protected WorldTimestamp m_GasolineQuoteLastAsk;

	//------------------------------------------------------------------------------------------------
	void RpcAsk_GasolineSaleQuote(RplId pumpRplId)
	{
		Rpc(RpcAsk_GasolineSaleQuote_Server, pumpRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GasolineSaleQuote_Server(RplId pumpRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_GasolineSaleQuote", this);
		if (IsDeleted()) return;

		// Cheapest guard first: the menu asks once on open and on Refresh.
		ChimeraWorld world = GetGame().GetWorld();
		if (!world) return;
		WorldTimestamp now = world.GetServerTimestamp();
		if (m_GasolineQuoteLastAsk && now.DiffMilliseconds(m_GasolineQuoteLastAsk) < GASOLINE_QUOTE_COOLDOWN_MS) return;
		m_GasolineQuoteLastAsk = now;

		IEntity pump;
		RL_GasolineSalePointComponent salePoint;
		if (!FindGasolineSalePoint(pumpRplId, "quote", pump, salePoint))
			return;

		Rpc(RpcDo_GasolineSaleQuote, pumpRplId, RL_GasolineSalePointComponent.GetPricePerLitre());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GasolineSaleQuote(RplId pumpRplId, float pricePerLitre)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		RL_GasolineSaleUI.OnQuote(pumpRplId, pricePerLitre);
	}

	//------------------------------------------------------------------------------------------------
	void RpcAsk_StartGasolineSale(RplId pumpRplId, RplId vehicleRplId)
	{
		Rpc(RpcAsk_StartGasolineSale_Server, pumpRplId, vehicleRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_StartGasolineSale_Server(RplId pumpRplId, RplId vehicleRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_StartGasolineSale", this);
		if (IsDeleted()) return;
		if (!TakeLiquidAskSlot()) return;
		if (!RL_MedicalUtils.IsAlive(this) || !RL_Utils.CanPerformAction(this)) return;

		IEntity pump;
		RL_GasolineSalePointComponent salePoint;
		if (!FindGasolineSalePoint(pumpRplId, "start", pump, salePoint))
			return;

		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted())
		{
			Notify("Sale failed, vehicle not found.", "GAS STATION");
			return;
		}

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(vehicle);
		if (!storage || !storage.IsVehicleTank())
		{
			// The menu lists only vehicle tanks.
			WriteLiquidCheaterLog("Gasoline sale from a non-tanker", vehicle.GetOrigin().ToString());
			return;
		}

		// Everything below can change between the menu's refresh and the click, so it refuses quietly.
		if (vector.Distance(vehicle.GetOrigin(), pump.GetOrigin()) > salePoint.GetSaleRadius())
		{
			Notify("Sale failed, park the vehicle at the pump.", "GAS STATION");
			return;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!storage.CanPlayerAccess(character))
		{
			Notify("Sale failed, you don't have keys to that vehicle.", "GAS STATION");
			return;
		}

		if (storage.IsBusy())
		{
			Notify("Sale failed, that tank is busy.", "GAS STATION");
			return;
		}

		if (storage.GetAmount(RL_ELiquidType.GASOLINE) <= 0)
		{
			Notify("Sale failed, that tank has no gasoline.", "GAS STATION");
			return;
		}

		float pricePerLitre = RL_GasolineSalePointComponent.GetPricePerLitre();
		if (pricePerLitre <= 0)
		{
			Notify("The gasoline price isn't available right now. Try again in a few minutes.", "GAS STATION");
			return;
		}

		if (!storage.StartSale(pump, GetCharacterId(), pricePerLitre, salePoint.GetLitresPerSecond(), salePoint.GetSaleRadius()))
		{
			Notify("Sale failed.", "GAS STATION");
			return;
		}

		Print("[RL_GasolineSale] start cid=" + GetCharacterId() + " litres=" + storage.GetAmount(RL_ELiquidType.GASOLINE) + " pricePerLitre=" + pricePerLitre);
		Notify("Selling gasoline. Keep the vehicle at the pump; you're paid when it empties or you stop.", "GAS STATION", 6, RL_NotificationType.SUCCESS);
	}

	//------------------------------------------------------------------------------------------------
	//! The pump named by the request, if it buys gasoline and the player is at it. A disabled or missing sale point is a
	//! request the prompt never allows, so it is logged.
	protected bool FindGasolineSalePoint(RplId pumpRplId, string request, out IEntity pump, out RL_GasolineSalePointComponent salePoint)
	{
		pump = EPF_NetworkUtils.FindEntityByRplId(pumpRplId);
		if (!pump || pump.IsDeleted())
			return false;

		salePoint = RL_GasolineSalePointComponent.Cast(pump.FindComponent(RL_GasolineSalePointComponent));
		if (!salePoint || !salePoint.IsSaleEnabled())
		{
			WriteLiquidCheaterLog("Gasoline sale " + request + " at a pump that doesn't buy", pump.GetOrigin().ToString());
			return false;
		}

		if (vector.Distance(GetOrigin(), pump.GetOrigin()) > GASOLINE_SALE_PLAYER_DISTANCE)
			return false;

		return true;
	}
}
