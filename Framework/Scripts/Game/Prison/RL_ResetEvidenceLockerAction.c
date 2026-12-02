class RL_ResetEvidenceLockerAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !character.IsPolice()) return;

		RL_EvidenceLockerComponent locker = RL_Comp<RL_EvidenceLockerComponent>.Find(pOwnerEntity);
		if (!locker) return;
		
		locker.Reset();
		character.Notify("Evidence locker has been reset", "PRISON", 5, RL_NotificationType.SUCCESS);
		
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Reset");
		jsonData.WriteValue("crime", "Evidence Locker");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		characterHelper.PlayerLog(character.GetCharacterId(), "MajorAction", jsonData.SaveToString());
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Reset Evidence Locker";
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !character.IsPolice()) return false;
		
		RL_EvidenceLockerComponent locker = RL_Comp<RL_EvidenceLockerComponent>.Find(owner);
		if (!locker) return false;
		
		return locker.IsOpen() || locker.IsDrilling() || locker.IsHeistInProgress() || locker.IsHeistFailed();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !character.IsPolice()) return false;
		
		if (!RL_Utils.CanPerformAction(user)) return false;
		
		RL_EvidenceLockerComponent locker = RL_Comp<RL_EvidenceLockerComponent>.Find(owner);
		if (!locker) return false;
		
		if (!locker.IsOpen() && !locker.IsDrilling() && !locker.IsHeistInProgress() && !locker.IsHeistFailed())
			return false;
		
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}