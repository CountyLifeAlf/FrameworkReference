class RL_HauntedDoorbellAction : ScriptedUserAction
{
	protected RL_HauntedDoorbellComponent m_Doorbell;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Doorbell = RL_Comp<RL_HauntedDoorbellComponent>.Find(pOwnerEntity);
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_Doorbell != null;
	}

	// Client-side UX only; RL_HauntedHouseHelper.RequestDoorbell repeats every check on the server.
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !m_Doorbell) return false;
		if (!m_Doorbell.IsOpen())
		{
			SetCannotPerformReason("Nobody's home");
			return false;
		}
		if (character.IsRestrained())
		{
			SetCannotPerformReason("You are restrained");
			return false;
		}
		if (character.IsInVehicle())
		{
			SetCannotPerformReason("Get out of the vehicle");
			return false;
		}
		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("RL_HauntedDoorbellAction", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || !m_Doorbell) return;
		RL_HauntedHouseHelper.GetInstance().RequestDoorbell(m_Doorbell, character);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Knock";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
