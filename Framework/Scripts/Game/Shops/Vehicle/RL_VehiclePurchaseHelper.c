// ID-only context for the garage read behind RL_VehicleOwnershipLimit.
class RL_VehicleMakeCountContext : Managed
{
	string characterId;
	bool purchase;		// false: counts for the dealership; true: decides a held purchase
	string characterName;
	int requestId;
	string prefab;
	int price;
	RplId shopRplId;
}

// Persistent receiver for vehicle purchases: bank debit -> unique plate -> garage row ->
// spawn at the shop. Only IDs cross the asynchronous boundary; the purchaser is
// re-resolved at each step. Once paid, the garage row is written even if the
// character left, so a disconnect can't lose a paid vehicle.
class RL_VehiclePurchaseHelper : Managed
{
	protected static ref RL_VehiclePurchaseHelper s_Instance;

	static RL_VehiclePurchaseHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_VehiclePurchaseHelper();
		return s_Instance;
	}

	//! Reads the garage for RL_VehicleOwnershipLimit and sends the per-make counts to the dealership.
	void LoadMakeCounts(string characterId)
	{
		RL_VehicleMakeCountContext context = new RL_VehicleMakeCountContext();
		context.characterId = characterId;
		RL_GarageDbHelper.GetInstance().LoadGarage(this, "OnMakeCountsLoaded", characterId, context);
	}

	//! The counts weren't loaded yet: read the garage, then refuse or BeginPurchase. The shop transaction stays held.
	void CheckLimitThenPurchase(string characterId, string characterName, int requestId, string prefab, int price, RplId shopRplId)
	{
		RL_VehicleMakeCountContext context = new RL_VehicleMakeCountContext();
		context.characterId = characterId;
		context.purchase = true;
		context.characterName = characterName;
		context.requestId = requestId;
		context.prefab = prefab;
		context.price = price;
		context.shopRplId = shopRplId;
		RL_GarageDbHelper.GetInstance().LoadGarage(this, "OnMakeCountsLoaded", characterId, context);
	}

	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnMakeCountsLoaded(bool success, string data, Managed callbackContext)
	{
		RL_VehicleMakeCountContext context = RL_VehicleMakeCountContext.Cast(callbackContext);
		if (!context || !Replication.IsServer() || context.characterId.IsEmpty()) return;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.characterId);
		if (!character || character.IsDeleted()) return;	// a held purchase times out by itself

		map<int, int> counts;
		if (success) counts = RL_VehicleOwnershipLimit.CountGarage(data);
		if (!counts)
		{
			if (!context.purchase || !character.IsCurrentItemShopTxn(context.requestId)) return;
			character.OnItemShopTxnFinished(context.requestId);
			character.RejectVehiclePurchase("Couldn't check your garage. Try again.");
			return;
		}

		character.SetVehicleMakeCounts(counts);
		if (!context.purchase)
		{
			character.SendVehicleMakeCounts();
			return;
		}

		if (!character.IsCurrentItemShopTxn(context.requestId)) return;
		int make = RL_VehicleClassification.GetMake(context.prefab);
		if (character.GetVehicleMakeCount(make) >= RL_VehicleOwnershipLimit.MAX_PER_MAKE)
		{
			character.OnItemShopTxnFinished(context.requestId);
			character.RejectVehiclePurchase(RL_VehicleOwnershipLimit.LimitMessage(make));
			return;
		}
		BeginPurchase(context.characterId, context.characterName, context.requestId, context.prefab, context.price, context.shopRplId);
	}

	void BeginPurchase(string characterId, string characterName, int requestId, string prefab, int price, RplId shopRplId)
	{
		RL_VehiclePurchaseContext context = new RL_VehiclePurchaseContext(shopRplId, prefab, characterId, characterName, price);
		context.requestId = requestId;
		RL_CharacterDbHelper.GetInstance().TransactMoney(characterId, 0, -price, this, "OnPaymentResult", context);
	}

	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnPaymentResult(bool success, Managed callbackContext)
	{
		RL_VehiclePurchaseContext context = RL_VehiclePurchaseContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter character = ResolveCharacter(context);
		if (character)
		{
			// Count it before the transaction is released, so the next purchase sees it.
			if (success) character.AddVehicleMakeCount(RL_VehicleClassification.GetMake(context.prefabName));
			character.OnItemShopTxnFinished(context.requestId);
			character.SendVehiclePurchaseResult(success);
		}
		if (!success) return;

		RL_GarageDbHelper.GetInstance().GenerateUniquePlate(this, "OnPlateGenerated", context);
	}

	void OnPlateGenerated(bool success, string results, Managed callbackContext)
	{
		RL_VehiclePurchaseContext context = RL_VehiclePurchaseContext.Cast(callbackContext);
		if (!context) return;

		string licensePlate = "";
		if (success && results && !results.IsEmpty())
		{
			JsonLoadContext jsonCtx = new JsonLoadContext();
			if (jsonCtx.LoadFromString(results))
				jsonCtx.ReadValue("licensePlate", licensePlate);
		}
		context.licensePlate = licensePlate;

		RL_GarageItem vehicle = RL_GarageItem.Create(context.characterId, context.prefabName, licensePlate);
		RL_GarageDbHelper.GetInstance().AddToGarage(this, "OnAddedToGarage", context, vehicle);
	}

	void OnAddedToGarage(bool success, int garageId, Managed callbackContext)
	{
		RL_VehiclePurchaseContext context = RL_VehiclePurchaseContext.Cast(callbackContext);
		if (!context) return;

		SCR_ChimeraCharacter purchaser = ResolveCharacter(context);
		if (!success)
		{
			// Paid but no garage row: record it so staff can reconcile.
			LogUndelivered(context);
			if (purchaser) purchaser.SendVehicleSpawnResult(false);
			return;
		}

		// Nobody to hand it to: it stays stored in their garage.
		if (!purchaser) return;

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(purchaser);
		if (keysComp) keysComp.ReceiveVehicleKey(garageId, context.prefabName);

		RL_VehicleSystemComponent vehicleSystem;
		IEntity shopEntity = EPF_NetworkUtils.FindEntityByRplId(context.entityId);
		if (shopEntity && !shopEntity.IsDeleted()) vehicleSystem = RL_Comp<RL_VehicleSystemComponent>.Find(shopEntity);
		if (!vehicleSystem)
		{
			purchaser.SendVehicleSpawnResult(false);
			return;
		}

		vector emptyTransform[4];
		IEntity spawnResult = vehicleSystem.Spawn(context.prefabName, garageId, context.characterId, context.characterName, context.price, emptyTransform, context.licensePlate);
		if (!spawnResult)
		{
			purchaser.SendVehicleSpawnResult(false);
			return;
		}

		RL_GarageDbHelper.GetInstance().UpdateGarageState(garageId, 1);
		bool disableRandomColor = false;
		RL_VehicleModsComponent modsComp = RL_Comp<RL_VehicleModsComponent>.Find(spawnResult);
		if (modsComp) disableRandomColor = modsComp.GetDisableRandomColor();
		if (!disableRandomColor) RL_VehicleColorPresets.ApplyRandomPreset(spawnResult, garageId);
	}

	protected SCR_ChimeraCharacter ResolveCharacter(RL_VehiclePurchaseContext context)
	{
		if (!Replication.IsServer() || !context || context.characterId.IsEmpty()) return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.characterId);
		if (!character || character.IsDeleted()) return null;
		return character;
	}

	protected void LogUndelivered(RL_VehiclePurchaseContext context)
	{
		PrintFormat("[RL_VehiclePurchaseHelper] UNDELIVERED cid=%1 prefab=%2 price=%3", context.characterId, context.prefabName, context.price);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("prefab", context.prefabName);
		jsonData.WriteValue("price", context.price);
		jsonData.WriteValue("licensePlate", context.licensePlate);
		jsonData.WriteValue("shop", "Vehicles");
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.characterId, "Shop Undelivered", jsonData.SaveToString());
	}
}
