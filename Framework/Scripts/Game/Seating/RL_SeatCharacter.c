//! Furniture seating: client request, server RPC entry point and owner-side cleanup on sitting down.
//! Seat decisions live in RL_SeatManager (server); everything here is the request or presentation.
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	// Owner client
	//------------------------------------------------------------------------------------------------
	//! Sit on the nearest configured furniture seat. Returns false when there is no seat in reach,
	//! so the caller can fall back to sitting on the ground. True means the request was handled
	//! (sent, or refused with a message).
	bool TrySitOnFurniture()
	{
		if (IsDeleted() || RL_Utils.GetLocalCharacter() != this) return false;

		RL_SeatCandidate seat = RL_SeatUtils.FindSeat(GetOrigin());
		if (!seat) return false;

		string reason;
		if (!RL_SeatUtils.CanSit(this, reason))
		{
			if (!reason.IsEmpty()) RL_Utils.Notify(reason, "SEAT", 4, RL_NotificationType.ERROR);
			return true;
		}

		CharacterControllerComponent controller = GetCharacterController();
		if (controller && controller.GetMovementSpeed() > 0)
		{
			RL_Utils.Notify("Stop moving first.", "SEAT", 4, RL_NotificationType.ERROR);
			return true;
		}

		Rpc(RpcAsk_SitOnFurniture, seat.m_vTransform[3]);
		return true;
	}

	//! True while sitting or lying on furniture (not in a real vehicle).
	bool IsInFurnitureSeat()
	{
		return RL_SeatUtils.GetOccupiedSeat(this) != null;
	}

	//! Owner: nothing queued before sitting may play once seated.
	void OnFurnitureSeatEnteredLocal()
	{
		GetGame().GetCallqueue().Remove(DelayedForceStance);
		GetGame().GetCallqueue().Remove(DelayedTryStartCharacterGesture);

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (controller)
		{
			controller.StopCharacterGesture();
			if (controller.IsLoitering()) controller.StopLoitering(true);
		}

		if (m_bSurrendering)
		{
			m_bSurrendering = false;
			Rpc(RpcAsk_SetSurrender, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SitOnFurniture(vector seatPosition)
	{
		RL_Utils.LogRpcAsk("[RL_SeatCharacter] RpcAsk_SitOnFurniture", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		RL_SeatManager.GetInstance().RequestSit(this, seatPosition);
	}

	//------------------------------------------------------------------------------------------------
	//! Officer (owner client): seat a handcuffed suspect on the seat point nearest to them.
	void RequestSeatSuspect(notnull SCR_ChimeraCharacter suspect, vector seatPosition)
	{
		Rpc(RpcAsk_SeatSuspect, EPF_NetworkUtils.GetRplId(suspect), seatPosition);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SeatSuspect(RplId suspectId, vector seatPosition)
	{
		RL_Utils.LogRpcAsk("[RL_SeatCharacter] RpcAsk_SeatSuspect", this);
		if (!Replication.IsServer() || IsDeleted()) return;
		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(EPF_NetworkUtils.FindEntityByRplId(suspectId));
		if (!suspect) return;
		RL_SeatManager.GetInstance().SeatRestrained(this, suspect, seatPosition);
	}
}

modded class SCR_CompartmentAccessComponent
{
	override protected void OnCompartmentEntered(IEntity targetEntity, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		super.OnCompartmentEntered(targetEntity, manager, mgrID, slotID, move);
		if (!targetEntity || !RL_Comp<RL_SeatComponent>.Find(targetEntity)) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!character || character.IsDeleted()) return;

		if (Replication.IsServer()) RL_SeatManager.GetInstance().OnSeatEntered(targetEntity, character);
		if (RL_Utils.GetLocalCharacter() == character) character.OnFurnitureSeatEnteredLocal();
	}

	override protected void OnCompartmentLeft(IEntity targetEntity, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		super.OnCompartmentLeft(targetEntity, manager, mgrID, slotID, move);
		if (!Replication.IsServer() || !targetEntity || !RL_Comp<RL_SeatComponent>.Find(targetEntity)) return;
		RL_SeatManager.GetInstance().OnSeatLeft(targetEntity);
	}
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character && Replication.IsServer()) RL_SeatManager.ReleaseCharacterIfSeated(RL_SeatManager.GetOccupantId(character));
		super.OnDelete(owner);
	}
}
