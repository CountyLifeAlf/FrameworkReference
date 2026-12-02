class RL_BlackJackStandAction : ScriptedUserAction
{
	[Attribute(defvalue:"0", desc: "Seat Index, starting at 0")]
	protected int m_iSeatIndex;


    protected RL_BlackJackManagerComponent m_blackJackManager;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
        m_blackJackManager = RL_Comp<RL_BlackJackManagerComponent>.Find(pOwnerEntity);
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Stand", pUserEntity);
		if (!Replication.IsServer()) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;
		
		if (!m_blackJackManager) return;
		
		int characterId = character.GetCharacterId().ToInt();
		
		if (m_blackJackManager.GetGameState() == RL_BlackJackGameState.PLAYER_TURN && 
		    m_blackJackManager.IsCurrentPlayer(characterId))
		{
			m_blackJackManager.PlayerStand(characterId);
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "ERROR";
		if(!m_blackJackManager)
			return false;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if(!character ) return false;	
		int playerValue = m_blackJackManager.GetHandValue(character.GetCharacterId().ToInt());
		outName = string.Format("Stand (Current: %1)", playerValue);
		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		if (!m_blackJackManager) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.GetCharacterId() == "-1") return false;
		int characterId = character.GetCharacterId().ToInt();
		int playerIndex = m_blackJackManager.GetPlayerIndex(characterId);
		
		return (playerIndex != -1 && playerIndex == m_iSeatIndex);
	}
	override bool CanBePerformedScript(IEntity user)
 	{
		if (!m_blackJackManager) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.GetCharacterId() == "-1") return false;
		
		int characterId = character.GetCharacterId().ToInt();
		
		return (m_blackJackManager.GetGameState() == RL_BlackJackGameState.PLAYER_TURN && 
		        m_blackJackManager.IsCurrentPlayer(characterId));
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
