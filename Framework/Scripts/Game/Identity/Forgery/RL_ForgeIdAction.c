//! On the placed forging kit: opens the forge dialog. Only the player who placed the kit, with the
//! REBEL_CONTACT perk. The server checks everything again when the dialog is submitted.
class RL_ForgeIdAction : ScriptedUserAction
{
	protected RL_ForgingKitComponent m_Kit;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Kit = RL_Comp<RL_ForgingKitComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Forge ID", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character != RL_Utils.GetLocalCharacter()) return;

		if (RL_InventoryUtils.GetAmount(character, RL_IdCardUtils.BLANK_ID_CARD_PREFAB) < 1)
		{
			RL_Utils.Notify("You need a Blank ID Card.", "FORGERY", 4, RL_NotificationType.ERROR);
			return;
		}

		RL_ForgeIdMenu.Open(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Forge ID";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !m_Kit) return false;
		return m_Kit.GetPlacerId() == character.GetCharacterId();
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !m_Kit) return false;
		if (character.IsForgingIdLocal())
		{
			SetCannotPerformReason("Already forging an ID");
			return false;
		}
		if (!RL_IdForgeryRules.CanForge(character))
		{
			SetCannotPerformReason("You don't have the right connections.");
			return false;
		}
		return RL_Utils.CanPerformAction(character);
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}
