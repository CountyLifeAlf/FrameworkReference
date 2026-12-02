[BaseContainerProps()]
class RL_CheckInjuryAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Check Injuries", pUserEntity);
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		if (!userCharacter || !ownerCharacter) return;

		RL_InjuryRecord record = ownerCharacter.GetInjuryRecord();
		if (!record)
		{
			userCharacter.Notify("Patient is healthy - No injuries detected", "EMS", 5, RL_NotificationType.SUCCESS);
			return;
		}

		string hospital = "No";
		if (record.NeedsHospital())
			hospital = "Yes - Transport to Hospital";

		userCharacter.Notify(
			string.Format("Injury: %1\nHospital Required: %2", record.GetDescription(), hospital),
			"EMS", 8, RL_NotificationType.WARNING
		);
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter || !userCharacter.IsMedic()) return false;

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;
		if (user == eOwner) return false;

		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Check Injuries";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
