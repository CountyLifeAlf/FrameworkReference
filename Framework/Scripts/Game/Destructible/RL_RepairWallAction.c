class RL_RepairWallAction : ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		if (!Replication.IsServer()) return;
		RL_BreachableWall wall = RL_BreachableWall.Cast(pOwnerEntity);
		if (!wall || wall.IsRepaired()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter || !userCharacter.IsPolice()) return;

		wall.SetRepair();
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Repair Wall";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_BreachableWall wall = RL_BreachableWall.Cast(eOwner);
		if (!wall || wall.IsRepaired()) return false;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter || !userCharacter.IsPolice()) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }

	override bool CanBroadcastScript() { return false; }
}
