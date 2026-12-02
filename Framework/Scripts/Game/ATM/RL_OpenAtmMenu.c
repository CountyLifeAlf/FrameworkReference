class RL_OpenAtmMenu : ScriptedUserAction
{
	protected IEntity m_ownerEntity;
	protected SCR_ChimeraCharacter m_character;
    protected RL_AtmUI m_atmMenu;
	protected int m_iLastWarrantTS = 0;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
        RL_Utils.LogPerformAction("Open ATM", pUserEntity);
        
        m_character = SCR_ChimeraCharacter.Cast(pUserEntity);
        if(!m_character) return;

        if (m_character.GetHasWarrant() && System.GetUnixTime() > m_iLastWarrantTS)
        {
			m_iLastWarrantTS = System.GetUnixTime() + 15;
            string messageTitle = "ATM Alert";
			string message = string.Format("%1 accessed an ATM with an active warrant.", m_character.GetCharacterName());
			string markerText = string.Format("Wanted person %1 accessed an ATM.", m_character.GetCharacterName());
            m_character.SendEmergencyToPolice(messageTitle, message, markerText);
        }
        
        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_AtmMenu); 
		if (!menuBase) return;
        m_atmMenu = RL_AtmUI.Cast(menuBase);
		if (!m_atmMenu || !pOwnerEntity) return;
		m_atmMenu.SetEntities(pOwnerEntity, pUserEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Open ATM";

		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		RL_RobberyManagerComponent robberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(GetOwner());
		if (robberyManager)
		{
			if (robberyManager.IsRobberyInProgress())
			{
				SetCannotPerformReason("ATM hack in progress");
				return false;
			}

			int remaining = robberyManager.GetRemainingCooldownSeconds();
			if (remaining > 0)
			{
				SetCannotPerformReason(string.Format("ATM cooldown (%1 remaining)", RL_Utils.FormatTimeDisplay(remaining)));
				return false;
			}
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