class RL_CrackMethTrayAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Crack Meth Tray", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;
		
		// Get the meth cooking station
		RL_MethCookingComponent cookComp = RL_Comp<RL_MethCookingComponent>.Find(pOwnerEntity);
		if (!cookComp)
			return;
		
		// Mark as cracked so we can collect it
		cookComp.CrackTray();
		
		character.Notify("Cracked the meth on the tray", "COOKING", 5, RL_NotificationType.SUCCESS);
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
			return false;
		
		RL_MethCookingComponent cookComp = RL_Comp<RL_MethCookingComponent>.Find(eOwner);
		if (!cookComp)
			return false;
			
		return cookComp.CanCrackTray();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}
