class RL_BankResetAction : ScriptedUserAction
{
	protected SCR_BankDoorComponent m_BankDoor;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_BankDoor = RL_Comp<SCR_BankDoorComponent>.Find(pOwnerEntity);
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("RL_BankResetAction", pUserEntity);
		
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter || !userCharacter.IsPolice())
		{
			Print("[RL_BankResetAction] Only police can reset the bank door");
			return;
		}
		
		if (!m_BankDoor)
			m_BankDoor = RL_Comp<SCR_BankDoorComponent>.Find(pOwnerEntity);
		
		if (!m_BankDoor)
		{
			Print("[RL_BankResetAction] No SCR_BankDoorComponent found on entity");
			return;
		}
		
		m_BankDoor.Reset();
		
		Print("[RL_BankResetAction] Bank door has been reset by police");
		
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("action", "Reset");
		jsonData.WriteValue("crime", m_BankDoor.GetCrimeName());
		jsonData.WriteValue("site", m_BankDoor.GetBankName());
		jsonData.WriteValue("location", userCharacter.GetOrigin().ToString());
		characterHelper.PlayerLog(userCharacter.GetCharacterId(), "MajorAction", jsonData.SaveToString());
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter || !userCharacter.IsPolice())
			return false;
		
		if (!m_BankDoor)
			return false;
		
		return m_BankDoor.IsOpen() || m_BankDoor.IsHeistInProgress() || m_BankDoor.IsHeistFailed();
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter || !userCharacter.IsPolice())
		{
			SetCannotPerformReason("Only police can reset the bank door");
			return false;
		}
		
		if (!m_BankDoor)
		{
			SetCannotPerformReason("Bank system error");
			return false;
		}
		
		if (!m_BankDoor.IsOpen() && !m_BankDoor.IsHeistInProgress() && !m_BankDoor.IsHeistFailed())
		{
			SetCannotPerformReason("No heist in progress to reset");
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
