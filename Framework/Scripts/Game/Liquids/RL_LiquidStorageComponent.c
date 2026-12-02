[EntityEditorProps(category: "GameScripted/Liquids", description: "Liquid storage component")]
class RL_LiquidStorageComponentClass : ScriptComponentClass
{
}

//! Virtual liquid tank on oil derricks and tanker vehicles. Oil and gasoline share one capacity.
//! The server owns every change; clients read the replicated amounts.
//! One activity runs at a time: a transfer (out or in), processing at a liquid processor, or a sale at a gas pump.
//! Each runs on a server timer here, so it ends with the storage and needs no player standing by.
class RL_LiquidStorageComponent : ScriptComponent
{
	[Attribute("100", UIWidgets.Auto, "Maximum liquid capacity in litres (oil and gasoline together)"), RplProp(onRplName: "OnLiquidStateChanged")]
	protected float m_fMaxCapacity;

	[Attribute("0", UIWidgets.CheckBox, "Can hold gasoline (fuel tankers). Off for derricks, which only hold oil.")]
	protected bool m_bAcceptsGasoline;

	//! Oil litres. The name is kept from the single-liquid version because it is the EPF save field.
	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected float m_fCurrentAmount;

	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected float m_fGasolineAmount;

	//! Gasoline a running pump sale has drained but not paid yet. It stays in the tank (and in saves) until the payout starts.
	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected float m_fSaleReserved;

	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected int m_iActivity;

	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected int m_iActivityLiquid;

	//! The other storage of a transfer, the processor or the pump.
	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected RplId m_ActivityPartnerRplId;

	//! Price per litre locked when a sale started.
	[RplProp(onRplName: "OnLiquidStateChanged")]
	protected float m_fSalePricePerLitre;

	// Server only: the running activity.
	protected RL_LiquidStorageComponent m_TransferPartner;
	protected string m_sActivityCid;
	protected int m_iProcessOutput = -1;
	protected float m_fProcessBudget;
	protected float m_fActivityTotal;
	protected float m_fSaleRate;
	protected float m_fActivityRange;

	protected static const int TICK_MS = 5000;
	protected static const float TRANSFER_RATE = 65;
	protected static const float TRANSFER_MAX_DISTANCE = 20.0;
	static const float PROCESS_MAX_DISTANCE = 30.0;

	//------------------------------------------------------------------------------------------------
	// Amounts
	//------------------------------------------------------------------------------------------------
	float GetMaxCapacity()
	{
		return m_fMaxCapacity;
	}

	bool AcceptsLiquid(RL_ELiquidType type)
	{
		if (type == RL_ELiquidType.OIL)
			return true;

		if (type == RL_ELiquidType.GASOLINE)
			return m_bAcceptsGasoline;

		return false;
	}

	//! Litres of a liquid available now (gasoline drained by a running sale is not counted).
	float GetAmount(RL_ELiquidType type)
	{
		if (type == RL_ELiquidType.OIL)
			return m_fCurrentAmount;

		if (type == RL_ELiquidType.GASOLINE)
			return Math.Max(0, m_fGasolineAmount - m_fSaleReserved);

		return 0;
	}

	//! Litres held, including gasoline reserved by a running sale (what saves record).
	float GetStoredAmount(RL_ELiquidType type)
	{
		if (type == RL_ELiquidType.OIL)
			return m_fCurrentAmount;

		if (type == RL_ELiquidType.GASOLINE)
			return m_fGasolineAmount;

		return 0;
	}

	float GetTotalAmount()
	{
		return GetAmount(RL_ELiquidType.OIL) + GetAmount(RL_ELiquidType.GASOLINE);
	}

	float GetFillPercentage(RL_ELiquidType type)
	{
		if (m_fMaxCapacity <= 0)
			return 0;

		return Math.Clamp(GetAmount(type) / m_fMaxCapacity, 0, 1);
	}

	float GetRemainingCapacity()
	{
		return Math.Max(0, m_fMaxCapacity - m_fCurrentAmount - m_fGasolineAmount);
	}

	bool IsEmpty()
	{
		return GetTotalAmount() <= 0;
	}

	bool IsFull()
	{
		return GetRemainingCapacity() <= 0;
	}

	bool CanAcceptLiquid(RL_ELiquidType type)
	{
		return AcceptsLiquid(type) && !IsFull();
	}

	float GetSaleReserved()
	{
		return m_fSaleReserved;
	}

	float GetSalePricePerLitre()
	{
		return m_fSalePricePerLitre;
	}

	//------------------------------------------------------------------------------------------------
	// Activity
	//------------------------------------------------------------------------------------------------
	RL_ELiquidActivity GetActivity()
	{
		return m_iActivity;
	}

	RL_ELiquidType GetActivityLiquid()
	{
		return m_iActivityLiquid;
	}

	RplId GetActivityPartnerRplId()
	{
		return m_ActivityPartnerRplId;
	}

	bool IsBusy()
	{
		return m_iActivity != RL_ELiquidActivity.NONE;
	}

	bool IsTransferring()
	{
		return m_iActivity == RL_ELiquidActivity.TRANSFER_OUT || m_iActivity == RL_ELiquidActivity.TRANSFER_IN;
	}

	bool IsTransferSource()
	{
		return m_iActivity == RL_ELiquidActivity.TRANSFER_OUT;
	}

	bool IsTransferTarget()
	{
		return m_iActivity == RL_ELiquidActivity.TRANSFER_IN;
	}

	bool IsProcessing()
	{
		return m_iActivity == RL_ELiquidActivity.PROCESSING;
	}

	bool IsSelling()
	{
		return m_iActivity == RL_ELiquidActivity.SELLING;
	}

	protected void SetActivity(RL_ELiquidActivity activity, RL_ELiquidType liquid, RplId partner)
	{
		m_iActivity = activity;
		m_iActivityLiquid = liquid;
		m_ActivityPartnerRplId = partner;
		m_fActivityTotal = 0;
		Replication.BumpMe();
	}

	protected void EndActivity()
	{
		GetGame().GetCallqueue().Remove(TransferTick);
		GetGame().GetCallqueue().Remove(ProcessTick);
		GetGame().GetCallqueue().Remove(SaleTick);

		m_iActivity = RL_ELiquidActivity.NONE;
		m_iActivityLiquid = RL_ELiquidType.NONE;
		m_ActivityPartnerRplId = RplId.Invalid();
		m_TransferPartner = null;
		m_sActivityCid = string.Empty;
		m_iProcessOutput = -1;
		m_fProcessBudget = 0;
		m_fSaleReserved = 0;
		m_fSalePricePerLitre = 0;
		m_fSaleRate = 0;
		m_fActivityRange = 0;
		Replication.BumpMe();
	}

	//! Stop whatever is running, from the Stop button of any menu. Transfers stop on both tanks; a sale pays for what drained.
	void StopActivity()
	{
		if (!Replication.IsServer())
			return;

		switch (m_iActivity)
		{
			case RL_ELiquidActivity.TRANSFER_OUT:
			case RL_ELiquidActivity.TRANSFER_IN:
				StopTransfer();
				break;
			case RL_ELiquidActivity.PROCESSING:
				StopProcessing("Processing stopped.");
				break;
			case RL_ELiquidActivity.SELLING:
				FinishSale("Sale stopped.");
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server changes
	//------------------------------------------------------------------------------------------------
	void SetMaxCapacity(float maxCapacity)
	{
		if (!Replication.IsServer())
			return;

		m_fMaxCapacity = Math.Max(0, maxCapacity);

		float over = m_fCurrentAmount + m_fGasolineAmount - m_fMaxCapacity;
		if (over > 0)
		{
			float fromGasoline = Math.Min(over, m_fGasolineAmount);
			m_fGasolineAmount -= fromGasoline;
			m_fCurrentAmount = Math.Max(0, m_fCurrentAmount - (over - fromGasoline));
		}

		Replication.BumpMe();
	}

	//! EPF load. Old single-liquid records have no gasoline field and load it as 0.
	void RestoreState(float maxCapacity, float oilAmount, float gasolineAmount)
	{
		m_fMaxCapacity = maxCapacity;
		m_fCurrentAmount = Math.Max(0, oilAmount);
		if (m_bAcceptsGasoline)
			m_fGasolineAmount = Math.Max(0, gasolineAmount);
		else
			m_fGasolineAmount = 0;
		Replication.BumpMe();
	}

	//! Returns the litres actually added (capped by the shared capacity).
	float AddLiquid(RL_ELiquidType type, float amount)
	{
		if (!Replication.IsServer())
			return 0;

		if (amount <= 0 || !AcceptsLiquid(type))
			return 0;

		float actualAmount = Math.Min(amount, GetRemainingCapacity());
		if (actualAmount <= 0)
			return 0;

		if (type == RL_ELiquidType.OIL)
			m_fCurrentAmount += actualAmount;
		else
			m_fGasolineAmount += actualAmount;

		Replication.BumpMe();
		return actualAmount;
	}

	//! Returns the litres actually removed (never gasoline reserved by a running sale).
	float RemoveLiquid(RL_ELiquidType type, float amount)
	{
		if (!Replication.IsServer())
			return 0;

		float actualAmount = Math.Min(amount, GetAmount(type));
		if (actualAmount <= 0)
			return 0;

		if (type == RL_ELiquidType.OIL)
			m_fCurrentAmount = Math.Max(0, m_fCurrentAmount - actualAmount);
		else if (type == RL_ELiquidType.GASOLINE)
			m_fGasolineAmount = Math.Max(0, m_fGasolineAmount - actualAmount);
		else
			return 0;

		Replication.BumpMe();
		return actualAmount;
	}

	//------------------------------------------------------------------------------------------------
	// Access
	//------------------------------------------------------------------------------------------------
	//! Same answer on client (list filter) and server (request check).
	//! Derricks: owner, unlocked, or key. Vehicles: owner or key only. An unowned vehicle tank is nobody's (Blake 2026-11-06).
	bool CanPlayerAccess(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted())
			return false;

		string characterId = character.GetCharacterId();

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			return false;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
		if (derrick)
		{
			if (derrick.IsOwner(characterId))
				return true;

			if (!derrick.IsLocked())
				return true;

			RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(character);
			if (keysComp)
			{
				int derrickKeyId = RL_OilDerrickComponent.GetPositionId(owner);
				if (keysComp.HasVehicleKeyById(derrickKeyId))
					return true;
			}

			return false;
		}

		RL_VehicleManagerComponent vehMgr = RL_Comp<RL_VehicleManagerComponent>.Find(owner);
		if (vehMgr)
		{
			string vehicleOwnerId = vehMgr.GetOwnerId();
			if (vehicleOwnerId.IsEmpty() || characterId.IsEmpty())
				return false;

			if (vehicleOwnerId == characterId)
				return true;

			RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(character);
			if (keysComp && vehMgr.GetGarageId() > 0 && keysComp.HasVehicleKeyById(vehMgr.GetGarageId()))
				return true;

			return false;
		}

		return true;
	}

	//! A tank on an owned vehicle (processing and pump sales only take these, never a derrick).
	bool IsVehicleTank()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !Vehicle.Cast(owner))
			return false;

		return RL_Comp<RL_VehicleManagerComponent>.Find(owner) != null;
	}

	//------------------------------------------------------------------------------------------------
	// Transfer
	//------------------------------------------------------------------------------------------------
	bool CanTransferTo(RL_LiquidStorageComponent target, RL_ELiquidType type)
	{
		if (!target || target == this)
			return false;

		if (type != RL_ELiquidType.OIL && type != RL_ELiquidType.GASOLINE)
			return false;

		if (IsBusy() || target.IsBusy())
			return false;

		if (GetAmount(type) <= 0)
			return false;

		return target.CanAcceptLiquid(type);
	}

	bool StartTransfer(RL_LiquidStorageComponent target, RL_ELiquidType type)
	{
		if (!Replication.IsServer())
			return false;

		if (!CanTransferTo(target, type))
			return false;

		IEntity owner = GetOwner();
		IEntity targetOwner = target.GetOwner();
		if (!owner || owner.IsDeleted() || !targetOwner || targetOwner.IsDeleted())
			return false;

		m_TransferPartner = target;
		SetActivity(RL_ELiquidActivity.TRANSFER_OUT, type, EPF_NetworkUtils.GetRplId(targetOwner));
		target.BeginTransferIn(this, type, EPF_NetworkUtils.GetRplId(owner));

		GetGame().GetCallqueue().CallLater(TransferTick, TICK_MS, false);
		return true;
	}

	protected void BeginTransferIn(RL_LiquidStorageComponent source, RL_ELiquidType type, RplId sourceRplId)
	{
		m_TransferPartner = source;
		SetActivity(RL_ELiquidActivity.TRANSFER_IN, type, sourceRplId);
	}

	//! Stops the transfer on both tanks, from either side.
	void StopTransfer()
	{
		if (!Replication.IsServer())
			return;

		if (m_iActivity == RL_ELiquidActivity.TRANSFER_IN)
		{
			if (m_TransferPartner && m_TransferPartner.IsTransferSource())
			{
				m_TransferPartner.StopTransfer();
				return;
			}

			EndActivity();
			return;
		}

		if (m_iActivity != RL_ELiquidActivity.TRANSFER_OUT)
			return;

		RL_LiquidStorageComponent target = m_TransferPartner;
		EndActivity();

		if (target && target.IsTransferTarget())
			target.EndActivity();
	}

	protected void TransferTick()
	{
		if (!Replication.IsServer() || m_iActivity != RL_ELiquidActivity.TRANSFER_OUT)
			return;

		RL_LiquidStorageComponent target = m_TransferPartner;
		if (!target || !GetOwner() || !target.GetOwner())
		{
			StopTransfer();
			return;
		}

		float dist = vector.Distance(GetOwner().GetOrigin(), target.GetOwner().GetOrigin());
		if (dist > TRANSFER_MAX_DISTANCE)
		{
			StopTransfer();
			return;
		}

		RL_ELiquidType type = m_iActivityLiquid;
		float tickAmount = TRANSFER_RATE * (TICK_MS / 1000.0);
		tickAmount = Math.Min(tickAmount, GetAmount(type));
		tickAmount = Math.Min(tickAmount, target.GetRemainingCapacity());
		if (tickAmount <= 0 || !target.AcceptsLiquid(type))
		{
			StopTransfer();
			return;
		}

		float removed = RemoveLiquid(type, tickAmount);
		float added = target.AddLiquid(type, removed);
		if (added < removed)
			AddLiquid(type, removed - added);

		if (added <= 0 || GetAmount(type) <= 0 || target.IsFull())
		{
			StopTransfer();
			return;
		}

		GetGame().GetCallqueue().CallLater(TransferTick, TICK_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	// Processing (RL_LiquidProcessorComponent does the conversion; this tank owns the timer)
	//------------------------------------------------------------------------------------------------
	//! The caller (RL_LiquidProcessorCharacter) has checked access and distance; the processor checks the rest.
	bool StartProcessing(IEntity processorEntity, int outputIndex, string characterId, out string failReason)
	{
		if (!Replication.IsServer() || !processorEntity)
			return false;

		RL_LiquidProcessorComponent processor = RL_Comp<RL_LiquidProcessorComponent>.Find(processorEntity);
		if (!processor || !processor.CanProcess(this, outputIndex, failReason))
			return false;

		RL_LiquidProcessorOutput output = processor.GetOutput(outputIndex);
		m_sActivityCid = characterId;
		m_iProcessOutput = outputIndex;
		m_fProcessBudget = 0;
		SetActivity(RL_ELiquidActivity.PROCESSING, output.m_eOutputLiquid, EPF_NetworkUtils.GetRplId(processorEntity));

		GetGame().GetCallqueue().CallLater(ProcessTick, TICK_MS, false);
		return true;
	}

	protected void ProcessTick()
	{
		if (!Replication.IsServer() || m_iActivity != RL_ELiquidActivity.PROCESSING)
			return;

		IEntity owner = GetOwner();
		IEntity processorEntity = EPF_NetworkUtils.FindEntityByRplId(m_ActivityPartnerRplId);
		RL_LiquidProcessorComponent processor;
		if (processorEntity)
			processor = RL_Comp<RL_LiquidProcessorComponent>.Find(processorEntity);

		if (!owner || !processor)
		{
			StopProcessing("Processing stopped, the processor is unavailable.");
			return;
		}

		if (vector.Distance(owner.GetOrigin(), processorEntity.GetOrigin()) > PROCESS_MAX_DISTANCE)
		{
			StopProcessing("Processing stopped, the vehicle left the processor.");
			return;
		}

		string stopReason;
		float produced;
		bool keepGoing = processor.ProcessTick(this, m_iProcessOutput, TICK_MS / 1000.0, m_fProcessBudget, m_sActivityCid, produced, stopReason);
		m_fActivityTotal += produced;

		if (!keepGoing)
		{
			StopProcessing(stopReason);
			return;
		}

		GetGame().GetCallqueue().CallLater(ProcessTick, TICK_MS, false);
	}

	protected void StopProcessing(string reason)
	{
		if (m_iActivity != RL_ELiquidActivity.PROCESSING)
			return;

		string characterId = m_sActivityCid;
		RL_ELiquidType outputLiquid = m_iActivityLiquid;
		float total = m_fActivityTotal;
		string itemName = "items";
		IEntity processorEntity = EPF_NetworkUtils.FindEntityByRplId(m_ActivityPartnerRplId);
		if (processorEntity)
		{
			RL_LiquidProcessorComponent processor = RL_Comp<RL_LiquidProcessorComponent>.Find(processorEntity);
			if (processor)
			{
				RL_LiquidProcessorOutput output = processor.GetOutput(m_iProcessOutput);
				if (output && output.m_OutputPrefab)
					itemName = RL_ShopUtils.GetEntityDisplayName(output.m_OutputPrefab);
			}
		}
		EndActivity();

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (!character)
			return;

		string summary;
		if (outputLiquid == RL_ELiquidType.GASOLINE)
		{
			summary = " Made " + RL_LiquidTypeHelper.FormatLitres(total) + " of gasoline.";
		}
		else if (total > 0)
		{
			int made = Math.Round(total);
			summary = " Made " + made + " x " + itemName + ".";
		}

		character.Notify(reason + summary, "PROCESSOR");
	}

	//------------------------------------------------------------------------------------------------
	// Pump sale
	//------------------------------------------------------------------------------------------------
	//! The caller (RL_GasolineSaleCharacter) has checked the pump, access, distance and price.
	bool StartSale(IEntity pumpEntity, string characterId, float pricePerLitre, float litresPerSecond, float range)
	{
		if (!Replication.IsServer() || !pumpEntity || IsBusy())
			return false;

		if (!IsVehicleTank() || GetAmount(RL_ELiquidType.GASOLINE) <= 0 || pricePerLitre <= 0 || litresPerSecond <= 0)
			return false;

		m_sActivityCid = characterId;
		m_fSaleRate = litresPerSecond;
		m_fActivityRange = range;
		m_fSaleReserved = 0;
		m_fSalePricePerLitre = pricePerLitre;
		SetActivity(RL_ELiquidActivity.SELLING, RL_ELiquidType.GASOLINE, EPF_NetworkUtils.GetRplId(pumpEntity));

		GetGame().GetCallqueue().CallLater(SaleTick, TICK_MS, false);
		return true;
	}

	protected void SaleTick()
	{
		if (!Replication.IsServer() || m_iActivity != RL_ELiquidActivity.SELLING)
			return;

		IEntity owner = GetOwner();
		IEntity pump = EPF_NetworkUtils.FindEntityByRplId(m_ActivityPartnerRplId);
		if (!owner || !pump)
		{
			FinishSale("Sale stopped, the pump is unavailable.");
			return;
		}

		if (vector.Distance(owner.GetOrigin(), pump.GetOrigin()) > m_fActivityRange)
		{
			FinishSale("Sale stopped, the vehicle left the pump.");
			return;
		}

		// The payout needs the seller online; without them the gasoline stays in the tank.
		if (!RL_Utils.FindCharacterById(m_sActivityCid))
		{
			CancelSale();
			return;
		}

		float litres = Math.Min(m_fSaleRate * (TICK_MS / 1000.0), GetAmount(RL_ELiquidType.GASOLINE));
		if (litres > 0)
		{
			m_fSaleReserved += litres;
			Replication.BumpMe();
		}

		if (GetAmount(RL_ELiquidType.GASOLINE) <= 0)
		{
			FinishSale("Sale complete, the tank is empty.");
			return;
		}

		GetGame().GetCallqueue().CallLater(SaleTick, TICK_MS, false);
	}

	//! Takes the drained gasoline out of the tank, then pays for it (debit before credit; a failed credit refunds the tank).
	protected void FinishSale(string reason)
	{
		if (m_iActivity != RL_ELiquidActivity.SELLING)
			return;

		string characterId = m_sActivityCid;
		float litres = m_fSaleReserved;
		float pricePerLitre = m_fSalePricePerLitre;
		IEntity pump = EPF_NetworkUtils.FindEntityByRplId(m_ActivityPartnerRplId);
		vector location;
		if (pump)
			location = pump.GetOrigin();

		m_fGasolineAmount = Math.Max(0, m_fGasolineAmount - litres);
		EndActivity();

		RplId vehicleRplId = EPF_NetworkUtils.GetRplId(GetOwner());
		RL_GasolineSaleTxnHelper.GetInstance().BeginPayout(characterId, vehicleRplId, litres, pricePerLitre, reason, location);
	}

	//! The seller left: keep the gasoline, pay nothing.
	protected void CancelSale()
	{
		if (m_iActivity != RL_ELiquidActivity.SELLING)
			return;

		Print("[RL_LiquidStorage] sale cancelled, seller offline cid=" + m_sActivityCid + " reserved=" + m_fSaleReserved);
		EndActivity();
	}

	//------------------------------------------------------------------------------------------------
	// Lifecycle and replication
	//------------------------------------------------------------------------------------------------
	void OnLiquidStateChanged()
	{
	}

	protected void OnTransferPartnerDeleted()
	{
		if (IsTransferring())
			EndActivity();
	}

	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		writer.WriteFloat(m_fMaxCapacity);
		writer.WriteFloat(m_fCurrentAmount);
		writer.WriteFloat(m_fGasolineAmount);
		writer.WriteFloat(m_fSaleReserved);
		writer.WriteInt(m_iActivity);
		writer.WriteInt(m_iActivityLiquid);
		writer.WriteRplId(m_ActivityPartnerRplId);
		writer.WriteFloat(m_fSalePricePerLitre);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		reader.ReadFloat(m_fMaxCapacity);
		reader.ReadFloat(m_fCurrentAmount);
		reader.ReadFloat(m_fGasolineAmount);
		reader.ReadFloat(m_fSaleReserved);
		reader.ReadInt(m_iActivity);
		reader.ReadInt(m_iActivityLiquid);
		reader.ReadRplId(m_ActivityPartnerRplId);
		reader.ReadFloat(m_fSalePricePerLitre);
		OnLiquidStateChanged();
		return result;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode())
			return;

		if (Replication.IsServer() && IsBusy())
			EndActivity();
	}

	override protected void OnDelete(IEntity owner)
	{
		if (Replication.IsServer())
		{
			switch (m_iActivity)
			{
				case RL_ELiquidActivity.TRANSFER_OUT:
					StopTransfer();
					break;
				case RL_ELiquidActivity.TRANSFER_IN:
					if (m_TransferPartner)
						m_TransferPartner.OnTransferPartnerDeleted();
					EndActivity();
					break;
				case RL_ELiquidActivity.PROCESSING:
					StopProcessing("Processing stopped, the vehicle is gone.");
					break;
				case RL_ELiquidActivity.SELLING:
					// Pay for what already drained; the rest goes with the vehicle.
					FinishSale("Sale stopped, the vehicle is gone.");
					break;
			}
		}

		super.OnDelete(owner);
	}
}
