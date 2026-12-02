class RL_BuyOilDerrickAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Buy Oil Derrick", pUserEntity);
		if (!pOwnerEntity) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RplId derrickRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!derrickRplId.IsValid()) return;

		character.BuyOilDerrick(derrickRplId);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = string.Format("Buy Oil Derrick : %1", RL_Utils.FormatMoney(RL_OilDerrickComponent.GetPrice()));
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (character.IsPolice() || character.IsMedic())
			return false;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(owner);
		if (!derrick) return false;

		if (derrick.IsOwned())
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		string characterId = character.GetCharacterId();
		if (RL_OilDerrickComponent.OwnsAnyDerrick(characterId))
		{
			SetCannotPerformReason("You already own an oil derrick");
			return false;
		}

		int price = RL_OilDerrickComponent.GetPrice();
		int playerCash = character.GetCash();
		if (playerCash < price)
		{
			string reason = string.Format("Insufficient cash. Need %1, have %2",
				RL_Utils.FormatMoney(price), RL_Utils.FormatMoney(playerCash));
			SetCannotPerformReason(reason);
			return false;
		}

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
