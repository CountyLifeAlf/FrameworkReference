class RL_OpenLiquidStorageAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Liquid Storage", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		if (!pOwnerEntity) return;

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(pOwnerEntity);
		if (!storage) return;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(pOwnerEntity);
		if (derrick && derrick.IsDerrickActive())
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
			if (character)
			{
				RplId ownerRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
				if (ownerRplId.IsValid())
					character.RequestDerrickUpdate(ownerRplId);
			}
		}

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_LiquidStorageMenu);
		if (!menuBase) return;

		RL_LiquidStorageUI storageUI = RL_LiquidStorageUI.Cast(menuBase);
		if (storageUI)
			storageUI.SetSourceEntity(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Open Liquid Storage";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(owner);
		return storage != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!user) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_LiquidStorageComponent storage = RL_Comp<RL_LiquidStorageComponent>.Find(owner);
		if (storage && !storage.CanPlayerAccess(character))
		{
			RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
			if (derrick)
			{
				if (derrick.IsLocked())
					SetCannotPerformReason("You don't have a key to this oil derrick");
				else
					SetCannotPerformReason("You don't own this oil derrick");
			}

			RL_VehicleManagerComponent vehMgr = RL_Comp<RL_VehicleManagerComponent>.Find(owner);
			if (vehMgr)
				SetCannotPerformReason("You don't have keys to this vehicle");

			return false;
		}

		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
