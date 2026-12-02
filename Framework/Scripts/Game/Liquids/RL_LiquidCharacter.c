modded class SCR_ChimeraCharacter
{
	protected static const float LIQUID_TRANSFER_MAX_DISTANCE = 20.0;
	//! Stop requests come from the storage, processor and pump menus; the processor and pump allow the tank 30 m away.
	protected static const float LIQUID_STOP_MAX_DISTANCE = 60.0;
	protected static const int LIQUID_ASK_COOLDOWN_MS = 500;

	//! Last liquid start/stop request (transfer, processing, sale). Per character, gone with it.
	protected WorldTimestamp m_LiquidLastAsk;

	//! Cheapest guard for liquid requests: one every half second. Spamming the button is legitimate, so no log.
	protected bool TakeLiquidAskSlot()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world) return false;

		WorldTimestamp now = world.GetServerTimestamp();
		if (m_LiquidLastAsk && now.DiffMilliseconds(m_LiquidLastAsk) < LIQUID_ASK_COOLDOWN_MS)
			return false;

		m_LiquidLastAsk = now;
		return true;
	}

	protected void WriteLiquidCheaterLog(string type, string detail)
	{
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", GetOrigin().ToString());
		jsonData.WriteValue("type", type);
		jsonData.WriteValue("detail", detail);
		RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
	}

	void RpcAsk_StartLiquidTransfer(RplId sourceRplId, RplId targetRplId, RL_ELiquidType liquidType)
	{
		Rpc(RpcAsk_StartLiquidTransfer_Server, sourceRplId, targetRplId, liquidType);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_StartLiquidTransfer_Server(RplId sourceRplId, RplId targetRplId, int liquidType)
	{
		RL_Utils.LogRpcAsk("RpcAsk_StartLiquidTransfer", this);
		if (IsDeleted()) return;
		if (!TakeLiquidAskSlot()) return;
		if (!RL_MedicalUtils.IsAlive(this))
			return;

		// The menu only offers oil and gasoline.
		if (liquidType != RL_ELiquidType.OIL && liquidType != RL_ELiquidType.GASOLINE)
		{
			WriteLiquidCheaterLog("Liquid transfer with an invalid liquid", "liquidType=" + liquidType);
			return;
		}

		IEntity sourceEntity = EPF_NetworkUtils.FindEntityByRplId(sourceRplId);
		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetRplId);
		if (!sourceEntity || !targetEntity)
		{
			Notify("Transfer failed, storage not found.", "LIQUID TRANSFER");
			return;
		}

		float distToSource = vector.Distance(GetOrigin(), sourceEntity.GetOrigin());
		if (distToSource > LIQUID_TRANSFER_MAX_DISTANCE)
		{
			Notify("Transfer failed, too far from source.", "LIQUID TRANSFER");
			return;
		}

		float distSourceTarget = vector.Distance(sourceEntity.GetOrigin(), targetEntity.GetOrigin());
		if (distSourceTarget > LIQUID_TRANSFER_MAX_DISTANCE)
		{
			Notify("Transfer failed, source and target too far apart.", "LIQUID TRANSFER");
			return;
		}

		RL_LiquidStorageComponent sourceStorage = RL_Comp<RL_LiquidStorageComponent>.Find(sourceEntity);
		RL_LiquidStorageComponent targetStorage = RL_Comp<RL_LiquidStorageComponent>.Find(targetEntity);
		if (!sourceStorage || !targetStorage)
		{
			Notify("Transfer failed, invalid storage.", "LIQUID TRANSFER");
			return;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!sourceStorage.CanPlayerAccess(character) || !targetStorage.CanPlayerAccess(character))
		{
			Notify("Transfer failed, access denied.", "LIQUID TRANSFER");
			return;
		}

		RL_OilDerrickComponent sourceDerrick = RL_Comp<RL_OilDerrickComponent>.Find(sourceEntity);
		if (sourceDerrick)
			sourceDerrick.ResolveProduction();

		RL_OilDerrickComponent targetDerrick = RL_Comp<RL_OilDerrickComponent>.Find(targetEntity);
		if (targetDerrick)
			targetDerrick.ResolveProduction();

		if (!sourceStorage.StartTransfer(targetStorage, liquidType))
			Notify("Transfer failed, one tank is busy, empty, full or can't hold that liquid.", "LIQUID TRANSFER");
	}

	//! Stops what a tank is doing (transfer, processing or sale), from any liquid menu.
	void RpcAsk_StopLiquidActivity(RplId storageRplId)
	{
		Rpc(RpcAsk_StopLiquidActivity_Server, storageRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_StopLiquidActivity_Server(RplId storageRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_StopLiquidActivity", this);
		if (IsDeleted()) return;
		if (!TakeLiquidAskSlot()) return;

		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if (!storageEntity) return;

		if (vector.Distance(GetOrigin(), storageEntity.GetOrigin()) > LIQUID_STOP_MAX_DISTANCE)
			return;

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(storageEntity);
		if (!storage || !storage.IsBusy()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!storage.CanPlayerAccess(character))
			return;

		storage.StopActivity();
	}

	void RequestDerrickUpdate(RplId entityRplId)
	{
		Rpc(RpcAsk_RequestDerrickUpdate_Server, entityRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestDerrickUpdate_Server(RplId entityRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RequestDerrickUpdate_Server", this);
		if (IsDeleted()) return;
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(entityRplId);
		if (!entity) return;

		float dist = vector.Distance(GetOrigin(), entity.GetOrigin());
		if (dist > LIQUID_TRANSFER_MAX_DISTANCE)
			return;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(entity);
		if (!derrick) return;

		derrick.ResolveProduction();
	}

	void ToggleDerrickLock(RplId derrickRplId)
	{
		Rpc(RpcAsk_ToggleDerrickLock_Server, derrickRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ToggleDerrickLock_Server(RplId derrickRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_ToggleDerrickLock_Server", this);
		if (IsDeleted()) return;
		if (!RL_MedicalUtils.IsAlive(this))
			return;

		IEntity derrickEntity = EPF_NetworkUtils.FindEntityByRplId(derrickRplId);
		if (!derrickEntity) return;

		float distToDerrick = vector.Distance(GetOrigin(), derrickEntity.GetOrigin());
		if (distToDerrick > LIQUID_TRANSFER_MAX_DISTANCE)
			return;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(derrickEntity);
		if (!derrick) return;

		if (!derrick.IsOwned()) return;

		string characterId = GetCharacterId();
		bool hasAccess = derrick.IsOwner(characterId);

		if (!hasAccess)
		{
			RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(this);
			if (keysComp)
			{
				int derrickKeyId = RL_OilDerrickComponent.GetPositionId(derrickEntity);
				if (keysComp.HasVehicleKeyById(derrickKeyId))
					hasAccess = true;
			}
		}

		if (!hasAccess)
		{
			Notify("You don't have a key to this oil derrick.", "OIL DERRICK");
			return;
		}

		bool newState = !derrick.IsLocked();
		derrick.SetLocked(newState);

		if (newState)
			Notify("Oil derrick locked.", "OIL DERRICK");
		else
			Notify("Oil derrick unlocked.", "OIL DERRICK");
	}

	void BuyOilDerrick(RplId derrickRplId)
	{
		Rpc(RpcAsk_BuyOilDerrick_Server, derrickRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BuyOilDerrick_Server(RplId derrickRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_BuyOilDerrick", this);
		if (IsDeleted()) return;
		if (!RL_MedicalUtils.IsAlive(this))
			return;

		IEntity derrickEntity = EPF_NetworkUtils.FindEntityByRplId(derrickRplId);
		if (!derrickEntity) return;

		float distToDerrick = vector.Distance(GetOrigin(), derrickEntity.GetOrigin());
		if (distToDerrick > LIQUID_TRANSFER_MAX_DISTANCE)
			return;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(derrickEntity);
		if (!derrick) return;

		if (derrick.IsOwned()) return;

		int price = RL_OilDerrickComponent.GetPrice();
		if (price <= 0) return;

		string characterId = GetCharacterId();
		if (!characterId || characterId.IsEmpty())
			return;

		if (RL_OilDerrickComponent.OwnsAnyDerrick(characterId))
		{
			Notify("You already own an oil derrick.", "OIL DERRICK");
			return;
		}

		Tuple2<int, string> context(EPF_NetworkUtils.GetRplId(derrickEntity), characterId);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.TransactMoney(characterId, (-price), 0, this, "BuyOilDerrickCallback", context);
		characterHelper.PlayerLog(characterId, "Oil Derrick Purchase", string.Format("price=%1", price));
	}

	void BuyOilDerrickCallback(bool success, Managed context)
	{
		if (!context) return;

		Tuple2<int, string> typedContext = Tuple2<int, string>.Cast(context);
		if (!typedContext) return;

		string buyerCid = typedContext.param2;

		if (!success)
			return;

		bool activated = false;
		RL_OilDerrickComponent derrick;
		IEntity derrickEntity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		if (derrickEntity)
		{
			derrick = RL_Comp<RL_OilDerrickComponent>.Find(derrickEntity);
			if (derrick)
			{
				bool bumpTier = RL_PerksUtils.RollPerkChance(this, "OIL_INVESTOR", {0.20});
				activated = derrick.ActivateDerrick(buyerCid, bumpTier);
				if (bumpTier && activated)
					Notify("Oil Investor - upgraded derrick tier", "OIL DERRICK", 5, RL_NotificationType.SUCCESS);
			}
		}

		if (!activated)
		{
			int price = RL_OilDerrickComponent.GetPrice();
			RL_CharacterDbHelper refundHelper = RL_CharacterDbHelper.GetInstance();
			refundHelper.TransactMoney(buyerCid, price, 0);
			Notify("Purchase failed, derrick unavailable. Money refunded.", "OIL DERRICK");
			return;
		}

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(this);
		if (keysComp && derrickEntity)
		{
			int derrickKeyId = RL_OilDerrickComponent.GetPositionId(derrickEntity);
			keysComp.ReceiveVehicleKey(derrickKeyId, "Oil Derrick");
		}

		string tierName = RL_OilDerrickTierConfig.GetName(derrick.GetTier());
		Notify(string.Format("Oil derrick purchased. Tier: %1", tierName), "OIL DERRICK");
	}

}
