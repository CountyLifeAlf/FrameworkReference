modded class SCR_FuelSupportStationComponent
{
	static const string FUEL_PRICE_PREFAB = "{7A6CA1111C6CCFAD}Prefabs/Oil/RL_FuelStock.et";
	protected static const int MS_PER_FUEL_UNIT = 200;
	static const int PRICE_REFRESH_INTERVAL_MS = 300000;
	protected static float s_fFuelSupplyFactor = 1.0;
	protected static const float HELICOPTER_FUEL_PRICE_MULTIPLIER = 0.1;
	protected static const int LOW_BANK_THRESHOLD = 50000;
	protected static const float LOW_BANK_FUEL_MULTIPLIER = 0.1;

	protected static bool s_bPriceLoaded = false;
	//! The RL_FuelStock market row from the last /marketprices poll; the gas pump gasoline sale prices from it.
	protected static ref RL_BaseShopItem s_FuelStockMarketItem;
	protected static ref set<RplId> s_PendingTransactions = new set<RplId>();

	[Attribute("10", UIWidgets.EditBox, desc: "Base price per fuel unit.")]
	protected int m_iFuelBasePrice;

	override void DelayedInit(IEntity owner)
	{
		super.DelayedInit(owner);

		if (!s_bPriceLoaded && Replication.IsServer())
			FetchFuelPrice();
	}

	static void FetchFuelPrice()
	{
		RL_MarketDbHelper marketHelper = RL_MarketDbHelper.GetInstance();
		marketHelper.LoadMarketPrices(new RL_FuelPriceReceiver(), "OnMarketPricesReceived");
	}

	static void SetFuelStockMarketItem(RL_BaseShopItem item)
	{
		s_FuelStockMarketItem = item;
	}

	static RL_BaseShopItem GetFuelStockMarketItem()
	{
		return s_FuelStockMarketItem;
	}

	static void ApplySupplyFactor(float supplyFactor)
	{
		s_fFuelSupplyFactor = supplyFactor;
		s_bPriceLoaded = true;

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(FetchFuelPrice, PRICE_REFRESH_INTERVAL_MS, false);
	}

	int GetInstanceDynamicFuelPrice()
	{
		if (m_iFuelBasePrice <= 0)
			return 0;

		int price = Math.Round(m_iFuelBasePrice * s_fFuelSupplyFactor);
		if (price < 1) price = 1;

		return price;
	}

	int GetInstanceFuelPriceForVehicle(IEntity vehicleEntity)
	{
		int basePrice = GetInstanceDynamicFuelPrice();
		if (basePrice <= 0)
			return 0;

		Vehicle vehicle = Vehicle.Cast(vehicleEntity);
		if (vehicle)
		{
			HelicopterControllerComponent heliCtrl = HelicopterControllerComponent.Cast(vehicle.GetVehicleController());
			if (heliCtrl)
				return Math.Max(1, Math.Round(basePrice * HELICOPTER_FUEL_PRICE_MULTIPLIER));
		}

		return basePrice;
	}

	void ClearPendingTransaction(RplId ownerRplId)
	{
		if (ownerRplId.IsValid())
			s_PendingTransactions.RemoveItem(ownerRplId);
	}

	override bool IsValid(IEntity actionOwner, IEntity actionUser, SCR_BaseUseSupportStationAction action, vector actionPosition, out ESupportStationReasonInvalid reasonInvalid, out int supplyAmount)
	{
		if (!super.IsValid(actionOwner, actionUser, action, actionPosition, reasonInvalid, supplyAmount))
			return false;

		RplId ownerRplId = EPF_NetworkUtils.GetRplId(actionOwner);
		if (ownerRplId.IsValid() && s_PendingTransactions.Contains(ownerRplId))
		{
			reasonInvalid = ESupportStationReasonInvalid.DISABLED;
			return false;
		}

		if (!actionUser || actionUser.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(actionUser);
		if (!character || !character.IsValidCharacter())
			return false;

		return true;
	}

	override void OnExecutedServer(notnull IEntity actionOwner, notnull IEntity actionUser, notnull SCR_BaseUseSupportStationAction action)
	{
		int pricePerUnit = GetInstanceFuelPriceForVehicle(actionOwner);

		RplId ownerRplId = EPF_NetworkUtils.GetRplId(actionOwner);
		if (ownerRplId.IsValid() && s_PendingTransactions.Contains(ownerRplId))
			return;

		if (!actionUser || actionUser.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(actionUser);
		if (!character || !character.IsValidCharacter())
			return;

		SCR_RefuelAtSupportStationAction refuelAction = SCR_RefuelAtSupportStationAction.Cast(action);
		if (!refuelAction)
			return;

		if (pricePerUnit > 0 && character.GetBank() < LOW_BANK_THRESHOLD)
			pricePerUnit = Math.Max(1, Math.Round(pricePerUnit * LOW_BANK_FUEL_MULTIPLIER));

		if (pricePerUnit > 0)
		{
			float perkDiscount = RL_PerksUtils.GetReductionMultiplier(character, "FUEL_DISCOUNT", {0.15, 0.25});
			if (perkDiscount < 1.0)
				pricePerUnit = Math.Max(1, Math.Round(pricePerUnit * perkDiscount));
		}

		array<int> fuelTankIDs = {};
		refuelAction.GetFuelTankIDs(fuelTankIDs);

		SCR_FuelManagerComponent targetFuelManager = SCR_FuelManagerComponent.Cast(actionOwner.FindComponent(SCR_FuelManagerComponent));
		if (!targetFuelManager || !targetFuelManager.CanBeRefueledScripted(fuelTankIDs))
			return;

		float totalFuelNeeded = 0;
		array<BaseFuelNode> nodes = {};
		targetFuelManager.GetFuelNodesList(nodes);

		foreach (BaseFuelNode node : nodes)
		{
			if (!node || node.GetFuel() >= node.GetMaxFuel())
				continue;

			SCR_FuelNode scrNode = SCR_FuelNode.Cast(node);
			if (!scrNode)
				continue;

			if (!refuelAction.CheckIfFuelNodeIsValid(scrNode) || !scrNode.CanReceiveFuel())
				continue;

			totalFuelNeeded += node.GetMaxFuel() - node.GetFuel();
		}

		if (totalFuelNeeded <= 0)
			return;

		float providerFuelAvailable = totalFuelNeeded;
		if (m_SupportStationFuelManager)
		{
			providerFuelAvailable = 0;
			array<BaseFuelNode> providerNodes = {};
			m_SupportStationFuelManager.GetFuelNodesList(providerNodes);

			foreach (BaseFuelNode pNode : providerNodes)
			{
				SCR_FuelNode scrPNode = SCR_FuelNode.Cast(pNode);
				if (!scrPNode)
					continue;

				if (scrPNode.CanProvideFuel() && scrPNode.GetFuel() > 0)
				{
					providerFuelAvailable = scrPNode.GetFuel();
					break;
				}
			}

			if (providerFuelAvailable <= 0)
				return;
		}

		float fuelToAdd = Math.Min(totalFuelNeeded, providerFuelAvailable);

		if (pricePerUnit > 0)
		{
			int playerCash = character.GetCash();
			float maxAffordable = (playerCash * 1.0) / pricePerUnit;
			if (fuelToAdd > maxAffordable)
				fuelToAdd = maxAffordable;

			if (fuelToAdd <= 0)
			{
				character.Notify("Not enough cash to refuel.", "FUEL", 5, RL_NotificationType.ERROR);
				return;
			}
		}

		int totalCost = 0;
		if (pricePerUnit > 0)
		{
			totalCost = Math.Ceil(fuelToAdd * pricePerUnit);
			if (totalCost < 1) totalCost = 1;
		}

		int progressTimeMs = Math.Ceil(fuelToAdd * MS_PER_FUEL_UNIT);
		if (progressTimeMs < 2000) progressTimeMs = 2000;

		if (ownerRplId.IsValid())
			s_PendingTransactions.Insert(ownerRplId);

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		RplId stationRplId = EPF_NetworkUtils.GetRplId(owner);
		character.StartFuelProgress(ownerRplId, stationRplId, fuelToAdd, totalCost, progressTimeMs);
	}

	void CompleteFuelPurchase(string cid, RplId ownerRplId, float fuelToAdd, int totalCost)
	{
		if (!cid || cid.IsEmpty()) return;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(cid);
		if (!character || character.IsDeleted()) return;

		RL_FuelTransactionContext ctx = new RL_FuelTransactionContext();
		ctx.ownerRplId = ownerRplId;
		ctx.fuelToAdd = fuelToAdd;
		ctx.totalCost = totalCost;
		ctx.characterId = cid;

		if (totalCost <= 0)
		{
			OnFuelTransactionResult(true, ctx);
			return;
		}

		RL_CharacterDbHelper charHelper = RL_CharacterDbHelper.GetInstance();
		charHelper.TransactMoney(cid, (-totalCost), 0, this, "OnFuelTransactionResult", ctx);
	}

	void OnFuelTransactionResult(bool success, Managed context)
	{
		RL_FuelTransactionContext ctx = RL_FuelTransactionContext.Cast(context);
		if (!ctx) return;

		ClearPendingTransaction(ctx.ownerRplId);

		if (!success)
		{
			SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(ctx.characterId);
			if (character)
				character.Notify("Not enough cash to refuel.", "FUEL", 5, RL_NotificationType.PRIMARY);
			return;
		}

		IEntity ownerEntity = EPF_NetworkUtils.FindEntityByRplId(ctx.ownerRplId);
		if (!ownerEntity || ownerEntity.IsDeleted())
		{
			RefundFuelTransaction(ctx);
			return;
		}

		SCR_FuelManagerComponent targetFuelManager = SCR_FuelManagerComponent.Cast(ownerEntity.FindComponent(SCR_FuelManagerComponent));
		if (!targetFuelManager)
		{
			RefundFuelTransaction(ctx);
			return;
		}

		float fuelRemaining = ctx.fuelToAdd;
		array<BaseFuelNode> nodes = {};
		targetFuelManager.GetFuelNodesList(nodes);

		foreach (BaseFuelNode node : nodes)
		{
			if (fuelRemaining <= 0)
				break;

			if (!node || node.GetFuel() >= node.GetMaxFuel())
				continue;

			SCR_FuelNode scrNode = SCR_FuelNode.Cast(node);
			if (scrNode && !scrNode.CanReceiveFuel())
				continue;

			float space = node.GetMaxFuel() - node.GetFuel();
			float addAmount = Math.Min(fuelRemaining, space);

			node.SetFuel(node.GetFuel() + addAmount);
			fuelRemaining -= addAmount;
		}

		if (m_SupportStationFuelManager)
		{
			array<BaseFuelNode> providerNodes = {};
			m_SupportStationFuelManager.GetFuelNodesList(providerNodes);

			foreach (BaseFuelNode pNode : providerNodes)
			{
				SCR_FuelNode scrPNode = SCR_FuelNode.Cast(pNode);
				if (scrPNode && scrPNode.CanProvideFuel())
				{
					float fuelUsed = ctx.fuelToAdd - fuelRemaining;
					scrPNode.SetFuel(Math.Clamp(scrPNode.GetFuel() - fuelUsed, 0, scrPNode.GetMaxFuel()));
					break;
				}
			}
		}

		float fuelAdded = ctx.fuelToAdd - fuelRemaining;
		float totalFuel = 0;
		float totalMaxFuel = 0;
		targetFuelManager.GetFuelNodesList(nodes);
		foreach (BaseFuelNode fNode : nodes)
		{
			if (!fNode) continue;
			totalFuel += fNode.GetFuel();
			totalMaxFuel += fNode.GetMaxFuel();
		}

		int fuelPercent = 0;
		if (totalMaxFuel > 0)
			fuelPercent = Math.Round((totalFuel / totalMaxFuel) * 100);

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(ctx.characterId);
		if (character && !character.IsDeleted())
		{
			string msg;
			if (ctx.totalCost > 0)
				msg = string.Format("Refueled +%1L for $%2 (%3%%)", Math.Round(fuelAdded), ctx.totalCost, fuelPercent);
			else
				msg = string.Format("Refueled +%1L (%2%%)", Math.Round(fuelAdded), fuelPercent);
			character.Notify(msg, "FUEL", 5, RL_NotificationType.PRIMARY);
		}
	}

	protected void RefundFuelTransaction(RL_FuelTransactionContext ctx)
	{
		RL_CharacterDbHelper charHelper = RL_CharacterDbHelper.GetInstance();
		charHelper.TransactMoney(ctx.characterId, ctx.totalCost, 0, this, "OnFuelRefundResult", ctx);
	}

	void OnFuelRefundResult(bool success, Managed context)
	{
		RL_FuelTransactionContext ctx = RL_FuelTransactionContext.Cast(context);
		if (!ctx) return;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(ctx.characterId);
		if (!character || character.IsDeleted()) return;

		if (success)
			character.Notify("Refuel failed, vehicle unavailable. Refunded.", "FUEL", 5, RL_NotificationType.ERROR);
		else
			character.Notify("Refuel failed. Refund error — contact admin.", "FUEL", 5, RL_NotificationType.ERROR);
	}
}

class RL_FuelTransactionContext
{
	RplId ownerRplId;
	float fuelToAdd;
	int totalCost;
	string characterId;
}

class RL_FuelPriceReceiver
{
	void OnMarketPricesReceived(bool success, string data)
	{
		if (!success || !data || data.IsEmpty())
		{
			ScheduleRetry();
			return;
		}

		RL_BaseShopArray marketArray = new RL_BaseShopArray();
		marketArray.ExpandFromRAW(data);

		if (!marketArray || !marketArray.data)
		{
			ScheduleRetry();
			return;
		}

		foreach (RL_BaseShopItem item : marketArray.data)
		{
			if (!item)
				continue;

			if (item.GetPrefab() == SCR_FuelSupportStationComponent.FUEL_PRICE_PREFAB)
			{
				SCR_FuelSupportStationComponent.SetFuelStockMarketItem(item);
				SCR_FuelSupportStationComponent.ApplySupplyFactor(item.GetSupplyFactor());
				return;
			}
		}

		// No market row: pumps charge the base price and stop buying gasoline until one exists.
		SCR_FuelSupportStationComponent.SetFuelStockMarketItem(null);
		SCR_FuelSupportStationComponent.ApplySupplyFactor(1.0);
	}

	protected void ScheduleRetry()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(SCR_FuelSupportStationComponent.FetchFuelPrice, SCR_FuelSupportStationComponent.PRICE_REFRESH_INTERVAL_MS, false);
	}
}
