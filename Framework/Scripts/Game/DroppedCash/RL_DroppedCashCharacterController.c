modded class SCR_CharacterControllerComponent {
	void PickupCashCallback(bool success, Managed context) {
		if (!Replication.IsServer()) return;
		Print("PickupCashCallback");
		if (!context) return;
		Tuple2<int, int> typedContext = Tuple2<int, int>.Cast(context);
		if (!typedContext) return;
		Rpc(RpcDo_PickupCashCallback, success, typedContext.param1, typedContext.param2);
		IEntity cashEntity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		if (cashEntity) RL_Utils.DeleteEntity(cashEntity, -1, "PickupCash");
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_PickupCashCallback(bool success, int cashEntityRplId, int cashValue) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (success)
			RL_Utils.Notify(string.Format("You picked up %1", RL_Utils.FormatMoney(cashValue)), "CASH", 5, RL_NotificationType.PRIMARY);
		else
			RL_Utils.Notify("Something went wrong, please report this bug.", "CASH", 5, RL_NotificationType.ERROR);
	}
}
