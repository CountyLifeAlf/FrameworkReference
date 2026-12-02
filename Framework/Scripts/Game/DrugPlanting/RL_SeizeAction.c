class RL_SeizeAction : SCR_ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Seize Plant", pUserEntity);

		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter || !userCharacter.IsPolice()) return;

		Print("[DeleteDebug] RL_SeizeAction");SCR_EntityHelper.DeleteEntityAndChildren(pOwnerEntity);
		userCharacter.Notify("Plant seized and destroyed", "POLICE", 5, RL_NotificationType.SUCCESS);
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) {
			SetCannotPerformReason("Invalid user");
			return false;
		}

		if (!userCharacter.IsPolice()) {
			SetCannotPerformReason("Only police can seize plants");
			return false;
		}

		return true;
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Seize Plant";
		return true;
	}

	override bool CanBroadcastScript() { 
		return false; 
	}
}
