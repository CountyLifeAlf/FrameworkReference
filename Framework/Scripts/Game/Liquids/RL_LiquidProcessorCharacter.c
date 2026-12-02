//! Processing requests. The tank's server timer does the work (RL_LiquidStorageComponent.StartProcessing), so the client
//! only asks to start; Stop goes through RpcAsk_StopLiquidActivity (RL_LiquidCharacter.c).
modded class SCR_ChimeraCharacter
{
	protected static const float LIQUID_PROCESSOR_MAX_DISTANCE = 30.0;

	void RpcAsk_StartLiquidProcessing(RplId processorRplId, RplId storageRplId, int outputIndex)
	{
		Rpc(RpcAsk_StartLiquidProcessing_Server, processorRplId, storageRplId, outputIndex);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_StartLiquidProcessing_Server(RplId processorRplId, RplId storageRplId, int outputIndex)
	{
		RL_Utils.LogRpcAsk("RpcAsk_StartLiquidProcessing", this);
		if (IsDeleted()) return;
		if (!TakeLiquidAskSlot()) return;
		if (!RL_MedicalUtils.IsAlive(this) || !RL_Utils.CanPerformAction(this))
			return;

		IEntity processorEntity = EPF_NetworkUtils.FindEntityByRplId(processorRplId);
		if (!processorEntity)
		{
			Notify("Processing failed, processor not found.", "PROCESSOR");
			return;
		}

		RL_LiquidProcessorComponent processor = RL_Comp<RL_LiquidProcessorComponent>.Find(processorEntity);
		if (!processor)
		{
			// The menu only opens on a processor.
			WriteLiquidCheaterLog("Liquid processing on a non-processor", processorEntity.GetOrigin().ToString());
			return;
		}

		if (vector.Distance(GetOrigin(), processorEntity.GetOrigin()) > LIQUID_PROCESSOR_MAX_DISTANCE)
		{
			Notify("Processing failed, too far from the processor.", "PROCESSOR");
			return;
		}

		IEntity storageEntity = EPF_NetworkUtils.FindEntityByRplId(storageRplId);
		if (!storageEntity)
		{
			Notify("Processing failed, vehicle not found.", "PROCESSOR");
			return;
		}

		if (vector.Distance(storageEntity.GetOrigin(), processorEntity.GetOrigin()) > RL_LiquidStorageComponent.PROCESS_MAX_DISTANCE)
		{
			Notify("Processing failed, park the vehicle closer to the processor.", "PROCESSOR");
			return;
		}

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(storageEntity);
		if (!storage)
		{
			Notify("Processing failed, that vehicle has no tank.", "PROCESSOR");
			return;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!storage.CanPlayerAccess(character))
		{
			// The menu lists only tanks you can open, but keys can be taken away between refreshes.
			Notify("Processing failed, you don't have keys to that vehicle.", "PROCESSOR");
			return;
		}

		string failReason;
		if (!storage.StartProcessing(processorEntity, outputIndex, GetCharacterId(), failReason))
		{
			if (failReason.IsEmpty())
				failReason = "Processing failed.";
			Notify(failReason, "PROCESSOR");
			return;
		}

		RL_LiquidProcessorOutput output = processor.GetOutput(outputIndex);
		Print("[RL_LiquidProcessor] start cid=" + GetCharacterId() + " output=" + output.GetDisplayName() + " oil=" + storage.GetAmount(processor.GetAcceptedLiquidType()));
		Notify("Processing started. Keep the vehicle parked here; you can leave.", "PROCESSOR", 5, RL_NotificationType.SUCCESS);
	}
}
