class RL_AddContactAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Add Contact", pUserEntity);

		if (RL_Utils.IsDedicatedServer())
			return;

		SCR_ChimeraCharacter target = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		// The interaction handler already ran IsSpamming() before performing; checking again here always fails
		if (!target || !user || target == user)
			return;

		string targetId = target.GetCharacterId();
		if (RL_LocalContacts.Get().HasContact(targetId))
			RL_ContactNameMenu.Open(targetId, RL_EContactSource.MANUAL, true);
		else
			RL_ContactNameMenu.Open(targetId, RL_EContactSource.PHYSICAL);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_ownerCharacter && RL_LocalContacts.Get().HasContact(m_ownerCharacter.GetCharacterId()))
			outName = "Edit Contact";
		else
			outName = "Add to Contacts";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_ownerCharacter || m_ownerCharacter == user)
			return false;

		if (!m_ownerCharacter.IsValidCharacter() || !RL_ContactNameUtils.IsValidCharacterId(m_ownerCharacter.GetCharacterId()))
			return false;

		return RL_MedicalUtils.IsAlive(m_ownerCharacter);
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
