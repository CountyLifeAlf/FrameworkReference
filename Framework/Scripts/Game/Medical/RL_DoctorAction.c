class RL_DoctorAction : ScriptedUserAction
{
	protected int m_iPriceForHeal = 1000;

	protected IEntity m_ownerEntity;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerEntity = pOwnerEntity;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Heal ($1,000)", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		if (!Replication.IsServer()) return;

		Tuple2<int, string> context(EPF_NetworkUtils.GetRplId(character), "IDK");

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.TransactMoney(character.GetCharacterId(), (-m_iPriceForHeal), 0, this, "HealPurchaseCallback", context);
	}

	void HealPurchaseCallback(bool success, Managed context)
	{
		Print("HealPurchaseCallback");
		if(!success || !context) return;
		// Prefab, quantity, total price, character ID
		Tuple2<int, string> typedContext = Tuple2<int, string>.Cast(context);
		if(!typedContext) return;

		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		if (!targetEntity) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(targetEntity);
		if(!character) return;

		int emsCount = RL_Utils.GetEMSOnlineCount();

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
		if (metabolism && metabolism.HasMissingKidney()) {
			if (emsCount < 2) {
				metabolism.SetMissingKidney(false);
				character.Notify("Your kidney has been replaced", "DOCTOR", 5, RL_NotificationType.SUCCESS);
			} else {
				character.Notify("You need to see a medic to get a kidney!", "DOCTOR", 5, RL_NotificationType.PRIMARY);
			}
		}

		if (metabolism && metabolism.GetSicknessLevel() > 0 && emsCount < 2) {
			metabolism.UnInfectPlayer();
			character.Notify("You have been vaccinated!", "DOCTOR", 5, RL_NotificationType.PRIMARY);
		}

		character.ClearInjuryRecord();

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
		RL_MedicalUtils.Heal(damageMgr, 1, 1, true);

		character.Notify(string.Format("Healed for %1", RL_Utils.FormatMoney(m_iPriceForHeal)), "DOCTOR", 5, RL_NotificationType.SUCCESS);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = string.Format("Heal (%1)", RL_Utils.FormatMoney(m_iPriceForHeal));
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return true;

		if (character.GetBank() < m_iPriceForHeal)
		{
			string reason = string.Format("Insufficient funds. Need %1", RL_Utils.FormatMoney(m_iPriceForHeal));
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
