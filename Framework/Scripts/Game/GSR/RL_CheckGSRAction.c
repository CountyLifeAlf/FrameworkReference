class RL_CheckGSRAction : ScriptedUserAction
{
	protected static const ResourceName GSR_KIT_PREFAB = "{6541000B319CDD1F}Prefabs/RL_GSRKit.et";

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return false;
		if (!user || user.IsDeleted()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (!HasKitInHands(character)) return false;

		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		return;
		if (!Replication.IsServer()) return;

		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!officer) return;

		if (!HasKitInHands(officer)) return;

		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		if (suspect)
		{
			string level = suspect.GetGSRLevel();
			if (level.IsEmpty())
				officer.Notify("No gunshot residue detected.", "GSR TEST", 5, RL_NotificationType.ERROR);
			else
				officer.Notify(string.Format("GSR detected: %1 concentration.", level), "GSR TEST", 5, RL_NotificationType.SUCCESS);
			return;
		}

		RL_GSRComponent gsrComp = RL_Comp<RL_GSRComponent>.Find(pOwnerEntity);
		if (gsrComp)
		{
			if (gsrComp.HasGSR())
				officer.Notify(string.Format("GSR detected on item: %1 concentration.", gsrComp.GetGSRLevel()), "GSR TEST", 5, RL_NotificationType.SUCCESS);
			else
				officer.Notify("No gunshot residue detected on item.", "GSR TEST", 5, RL_NotificationType.ERROR);
			return;
		}

		officer.Notify("Cannot test this for GSR.", "GSR TEST", 5, RL_NotificationType.ERROR);
	}

	protected bool HasKitInHands(SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent cc = RL_Comp<CharacterControllerComponent>.Find(character);
		if (!cc) return false;

		IEntity rightHandItem = cc.GetRightHandItem();
		if (SCR_ResourceNameUtils.GetPrefabName(rightHandItem) == GSR_KIT_PREFAB) return true;

		IEntity leftHandItem = cc.GetAttachedGadgetAtLeftHandSlot();
		if (SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == GSR_KIT_PREFAB) return true;

		return false;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Test for GSR";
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
