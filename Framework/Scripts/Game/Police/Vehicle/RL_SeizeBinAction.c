class RL_SeizeBinAction : ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Seize Bin", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		if (character.GetAdminLevel() < 1 && !character.IsPolice() && !character.IsMedic() && !character.IsDpw() && character.GetCurrentFaction() == string.Empty) return;

		if (!Replication.IsServer()) {
			RL_Utils.Notify("Seizing items", "SEIZE", 5, RL_NotificationType.SUCCESS);
			return;
		}

		RL_TrashBinAutoClearComponent trashBinComp = RL_Comp<RL_TrashBinAutoClearComponent>.Find(pOwnerEntity);
		if (!trashBinComp) return;
		trashBinComp.ClearGarbageBin(character);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Seize Items";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		return userCharacter && (userCharacter.IsPolice() || userCharacter.IsMedic() || userCharacter.IsDpw() || userCharacter.GetAdminLevel() > 0 || userCharacter.GetCurrentFaction() != "");
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
}
