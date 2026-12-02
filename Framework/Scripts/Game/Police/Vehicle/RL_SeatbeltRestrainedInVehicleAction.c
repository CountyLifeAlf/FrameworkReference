class RL_SeatbeltRestrainedInVehicleAction : RL_PullOutVehicle {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Seatbelt Restrained In Vehicle", pUserEntity);
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;
		SCR_BaseCompartmentManagerComponent compartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(pOwnerEntity);
		if (!compartmentManager) return;

		int seatbeltedCount = 0;
		array<IEntity> occupants = {};
		compartmentManager.GetOccupants(occupants);
		foreach (IEntity occupant : occupants) {
            SCR_ChimeraCharacter occupantCharacter = SCR_ChimeraCharacter.Cast(occupant);
			if (!occupantCharacter || !occupantCharacter.IsRestrained() || occupantCharacter.GetSeatBelt()) continue;
			Print("[RL_SeatbeltRestrainedInVehicleAction] seatbelt on character");
            occupantCharacter.SetSeatBelt(true);
			seatbeltedCount++;
		}

		if (seatbeltedCount > 0) {
			userCharacter.Notify("Seatbelt put on " + seatbeltedCount + " passengers" , "SEATBELT", 5, RL_NotificationType.SUCCESS);
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Seatbelt Restrained Passengers";
		return true;
	}
}
