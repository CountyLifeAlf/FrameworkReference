class RL_BlackJackAction : ScriptedUserAction
{
	bool m_bDoorOpen = false;

    protected RL_BlackJackManagerComponent m_blackJackManager;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
        m_blackJackManager = RL_Comp<RL_BlackJackManagerComponent>.Find(pOwnerEntity);
	}
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Join Blackjack", pUserEntity);
		
		if(!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character || !m_blackJackManager) return;
		int characterId = character.GetCharacterId().ToInt();


		if (m_blackJackManager.GetGameState() == RL_BlackJackGameState.WAITING_FOR_PLAYERS || 
		    m_blackJackManager.GetGameState() == RL_BlackJackGameState.IDLE)
		{
			if (m_blackJackManager.IsPlayerWaiting(characterId) || m_blackJackManager.IsJoinPending(characterId))
			{
				m_blackJackManager.LeaveGame(character, characterId);
			}
			else
			{
				m_blackJackManager.JoinGame(character, characterId);
			}
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!playerController) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerController.GetControlledEntity());
		if (!character || character.IsDeleted()) return false;
		
		int characterId = character.GetCharacterId().ToInt();
		
		if (!m_blackJackManager) 
		{
			outName = "Blackjack Table";
			return true;
		}
		
		RL_BlackJackGameState gameState = m_blackJackManager.GetGameState();
		
		if (gameState == RL_BlackJackGameState.WAITING_FOR_PLAYERS || gameState == RL_BlackJackGameState.IDLE)
		{
			//Print(string.Format("GetActionNameScript: characterId=%1, isWaiting=%2", characterId, m_blackJackManager.IsPlayerWaiting(characterId)));
			if (m_blackJackManager.IsPlayerWaiting(characterId))
			{
				outName = "Leave Blackjack";
			}
			else
			{
				outName = string.Format("Join Blackjack (%1 bet)", RL_Utils.FormatMoney(m_blackJackManager.GetMinBetAmount()));
			}
		}
		else if(gameState == RL_BlackJackGameState.GAME_OVER)
		{
			outName = "Game over. Please wait.";
		}
		else
		{
			int dealerValue = m_blackJackManager.GetDealerHandValue();
			outName = string.Format("Dealer showing: %1", dealerValue);
		}

		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		if(!m_blackJackManager)
			return false;
		
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		if (!user || user.IsDeleted()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.GetCharacterId() == "-1") return false;
		
		if (!m_blackJackManager) return false;
		
		int characterId = character.GetCharacterId().ToInt();
		RL_BlackJackGameState gameState = m_blackJackManager.GetGameState();
		
		// Can only join/leave during waiting or idle states
		return (gameState == RL_BlackJackGameState.WAITING_FOR_PLAYERS || gameState == RL_BlackJackGameState.IDLE);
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