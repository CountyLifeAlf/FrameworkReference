class RL_FactionSignInOutAction : RL_BaseAction
{
	[Attribute("Police", UIWidgets.EditBox, "Faction Name, case sensntive!")]
	protected string m_FactionName;
	
	protected SCR_ChimeraCharacter m_character;

	string GetFactionName() { return m_FactionName; }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
        m_character = SCR_ChimeraCharacter.Cast(pUserEntity);
        if(!m_character) return;

		if(!Replication.IsServer()) return;

		bool success = false;
		string cFaction = m_character.GetCurrentFaction();
		bool signedin = cFaction != "";

		if (signedin) {
			success = m_character.SetCurrentFaction("");
		} else {
			success = m_character.SetCurrentFaction(m_FactionName);
		}

		if (success) {
			if (signedin) {
				m_character.Notify("Signed out of " + cFaction, "FACTION", 5, RL_NotificationType.SUCCESS);
			} else {
				m_character.Notify("Signed into " + m_FactionName, "FACTION", 5, RL_NotificationType.SUCCESS);
			}
		} else {
			m_character.Notify("Failed to sign in/out of " + m_FactionName + ", are you sure you are in this faction?", "FACTION", 5, RL_NotificationType.ERROR);
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		if (!m_character) m_character = RL_Utils.GetLocalCharacter();
		if (!m_character) return false;
		string cFaction = m_character.GetCurrentFaction();
		bool signedin = cFaction != "";

		if (signedin) {
			outName = "Sign out of " + cFaction;
		} else {
			outName = "Sign in to " + m_FactionName;
		}

		return true;
	}

	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
