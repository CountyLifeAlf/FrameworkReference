class RL_LockOilDerrickAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Toggle Oil Derrick Lock", pUserEntity);
		if (!pOwnerEntity) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RplId derrickRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!derrickRplId.IsValid()) return;

		character.ToggleDerrickLock(derrickRplId);
	}

	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
		{
			outName = "Toggle Derrick Lock";
			return true;
		}

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
		if (derrick && derrick.IsLocked())
			outName = "Unlock Oil Derrick";
		else
			outName = "Lock Oil Derrick";

		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
		if (!derrick) return false;

		if (!derrick.IsOwned())
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
		if (!derrick) return false;

		string characterId = character.GetCharacterId();
		if (derrick.IsOwner(characterId))
			return true;

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(character);
		if (keysComp)
		{
			int derrickKeyId = RL_OilDerrickComponent.GetPositionId(owner);
			if (keysComp.HasVehicleKeyById(derrickKeyId))
				return true;
		}

		SetCannotPerformReason("You don't have a key to this oil derrick");
		return false;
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
