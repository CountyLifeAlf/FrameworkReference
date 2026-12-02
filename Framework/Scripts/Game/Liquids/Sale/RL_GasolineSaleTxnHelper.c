//! Only value identifiers cross the asynchronous boundary; never an entity.
class RL_GasolineSaleTxnContext : Managed
{
	string m_sCharacterId;
	RplId m_VehicleRplId;
	float m_fLitres;
	float m_fPricePerLitre;
	int m_iTotal;
	string m_sReason;
	vector m_vLocation;
}

//! Persistent receiver for pump sale payouts. The tank has already given up the litres (debit before credit);
//! a failed credit puts them back if the vehicle still exists, and every outcome is logged.
class RL_GasolineSaleTxnHelper : Managed
{
	protected static ref RL_GasolineSaleTxnHelper s_Instance;

	static RL_GasolineSaleTxnHelper GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_GasolineSaleTxnHelper();
		return s_Instance;
	}

	void BeginPayout(string characterId, RplId vehicleRplId, float litres, float pricePerLitre, string reason, vector location)
	{
		if (!Replication.IsServer())
			return;

		RL_GasolineSaleTxnContext context = new RL_GasolineSaleTxnContext();
		context.m_sCharacterId = characterId;
		context.m_VehicleRplId = vehicleRplId;
		context.m_fLitres = litres;
		context.m_fPricePerLitre = pricePerLitre;
		context.m_iTotal = Math.Round(litres * pricePerLitre);
		context.m_sReason = reason;
		context.m_vLocation = location;

		if (litres <= 0)
		{
			NotifySeller(context, reason + " Nothing was sold.", RL_NotificationType.ERROR);
			return;
		}

		if (context.m_iTotal < 1)
		{
			Refund(context);
			NotifySeller(context, reason + " Too little gasoline drained to pay for; it stays in the tank.", RL_NotificationType.ERROR);
			return;
		}

		// TransactMoney drops the request without a callback when the character is gone, so check first.
		if (!RL_Utils.FindCharacterById(characterId))
		{
			Print("[RL_GasolineSale] seller offline at payout cid=" + characterId + " litres=" + litres);
			Refund(context);
			return;
		}

		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, context.m_iTotal, 0, this, "OnGasolineSaleResult", context);
	}

	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnGasolineSaleResult(bool success, Managed callbackContext)
	{
		RL_GasolineSaleTxnContext context = RL_GasolineSaleTxnContext.Cast(callbackContext);
		if (!context)
			return;

		if (!success)
		{
			Print("[RL_GasolineSale] payout failed cid=" + context.m_sCharacterId + " litres=" + context.m_fLitres + " total=" + context.m_iTotal);
			Refund(context);
			NotifySeller(context, "Payment failed. The gasoline went back into the tank.", RL_NotificationType.ERROR);
			return;
		}

		// Logged as the jerrycan the market row belongs to, so the supply factor and the pump fuel price follow sales.
		int units = Math.Round(context.m_fLitres / RL_GasolineSalePointComponent.LITRES_PER_FUEL_STOCK);
		int pricePerUnit = Math.Round(context.m_fPricePerLitre * RL_GasolineSalePointComponent.LITRES_PER_FUEL_STOCK);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", context.m_vLocation.ToString());
		jsonData.WriteValue("prefab", SCR_FuelSupportStationComponent.FUEL_PRICE_PREFAB);
		jsonData.WriteValue("quantity", units);
		jsonData.WriteValue("sellPriceEach", pricePerUnit);
		jsonData.WriteValue("totalSellPrice", context.m_iTotal);
		jsonData.WriteValue("litres", Math.Round(context.m_fLitres));
		jsonData.WriteValue("shop", "Gas Pump");
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, "Shop Sell", jsonData.SaveToString());

		Print("[RL_GasolineSale] sold cid=" + context.m_sCharacterId + " litres=" + context.m_fLitres + " total=" + context.m_iTotal);
		NotifySeller(context, context.m_sReason + " Sold " + RL_LiquidTypeHelper.FormatLitres(context.m_fLitres) + " of gasoline for " + RL_Utils.FormatMoney(context.m_iTotal) + ".", RL_NotificationType.SUCCESS);
	}

	protected void Refund(RL_GasolineSaleTxnContext context)
	{
		float added;
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(context.m_VehicleRplId);
		if (vehicle && !vehicle.IsDeleted())
		{
			RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(vehicle);
			if (storage)
				added = storage.AddLiquid(RL_ELiquidType.GASOLINE, context.m_fLitres);
		}

		if (added + 0.5 >= context.m_fLitres)
			return;

		// The vehicle is gone or its tank filled up meanwhile: record what could not go back.
		float lost = context.m_fLitres - added;
		Print("[RL_GasolineSale] refund incomplete cid=" + context.m_sCharacterId + " lost=" + lost);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", context.m_vLocation.ToString());
		jsonData.WriteValue("litres", Math.Round(context.m_fLitres));
		jsonData.WriteValue("refunded", Math.Round(added));
		jsonData.WriteValue("total", context.m_iTotal);
		jsonData.WriteValue("reason", context.m_sReason);
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, "Gasoline Sale Undelivered", jsonData.SaveToString());
	}

	protected void NotifySeller(RL_GasolineSaleTxnContext context, string message, int type)
	{
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (character && !character.IsDeleted())
			character.Notify(message, "GAS STATION", 6, type);
	}
}
