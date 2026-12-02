class RL_PickupCashAction : ScriptedUserAction
{

	RL_DroppedCashComponent m_cashComponent;


	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Pickup Cash", pUserEntity);
		
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;
		
		SCR_CharacterControllerComponent m_charController = SCR_CharacterControllerComponent.Cast(userCharacter.GetCharacterController());
		if (!m_charController || !m_cashComponent) return;

		int cashValue = m_cashComponent.GetCashValue();

		// Set the value to 0 before we give cash, this might be flawed but should help prevent duping
		m_cashComponent.SetProps("", 0);
		string characterId = EPF_PersistenceComponent.GetPersistentId(pUserEntity);

		Tuple2<int, int> context(EPF_NetworkUtils.GetRplId(pOwnerEntity), cashValue);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.TransactMoney(characterId, cashValue, 0, m_charController, "PickupCashCallback", context);
	}
	override bool GetActionNameScript(out string outName)
	{
		outName = "Pickup Cash";
		return true;
	}
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	override bool CanBePerformedScript(IEntity user)
	{
		return !!m_cashComponent;
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_cashComponent = RL_Comp<RL_DroppedCashComponent>.Find(pOwnerEntity);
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
