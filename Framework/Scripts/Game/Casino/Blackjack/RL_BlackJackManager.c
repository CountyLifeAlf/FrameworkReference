sealed class RL_BlackJackManagerComponentClass : ScriptComponentClass
{
}

enum RL_BlackJackGameState
{
    IDLE,
    WAITING_FOR_PLAYERS,
    DEALING_CARDS,
    PLAYER_TURN,
    DEALER_TURN,
    GAME_OVER
}

sealed class RL_BlackJackManagerComponent : ScriptComponent
{
    // Per-table settings. Override them on the table instance in the world to run tables at different stakes.
    [Attribute(defvalue: "500", uiwidget: UIWidgets.EditBox, desc: "Table bet. Taken from the player's cash when they join, refunded if they leave before the deal.", params: "1 10000000 1", category: "Blackjack")]
	protected int m_iMinBetAmount;

    [Attribute(defvalue: "10", uiwidget: UIWidgets.EditBox, desc: "Seconds the table waits for more players after the first bet is placed.", params: "1 120 1", category: "Blackjack")]
    protected int m_iWaitingPeriod;

    [Attribute(defvalue: "3.5", uiwidget: UIWidgets.EditBox, desc: "Seconds between dealt cards, including the dealer's draws and the pause before the dealer reveals.", params: "0.5 10 0.1", category: "Blackjack")]
    protected float m_fCardDealingDelay;

    [Attribute(defvalue: "20", uiwidget: UIWidgets.EditBox, desc: "Seconds a player has to hit or stand before they automatically stand.", params: "5 60 1", category: "Blackjack")]
    protected float m_fPlayerTimeout;

    [Attribute(defvalue: "10", uiwidget: UIWidgets.EditBox, desc: "Seconds the finished hand stays on the table before it clears and new bets open.", params: "2 60 1", category: "Blackjack")]
    protected float m_fResultDisplayTime;

    [Attribute(defvalue: "0.01", uiwidget: UIWidgets.EditBox, desc: "Height in metres above the table's card sockets that cards are placed at. Raise it if cards sit inside the felt.", params: "-0.5 0.5 0.001", category: "Blackjack")]
    protected float m_fCardHeightOffset;

    // Card glow (client only). Each player sees only their own cards glow; everyone else's cards stay dark.
    // Cards need a ParametricMaterialInstanceComponent and an emissive map on their material.
    [Attribute(defvalue: "0.255 0 0.51", uiwidget: UIWidgets.ColorPicker, desc: "Glow on your own cards while it is not your turn.", category: "Blackjack Card Glow")]
    protected vector m_vOwnGlowColor;

    [Attribute(defvalue: "3", uiwidget: UIWidgets.EditBox, desc: "Emissive multiplier for your own cards.", params: "0 1000 0.05", category: "Blackjack Card Glow")]
    protected float m_fOwnGlowIntensity;

    [Attribute(defvalue: "0 1 0", uiwidget: UIWidgets.ColorPicker, desc: "Pulsing glow on your cards when it is your turn.", category: "Blackjack Card Glow")]
    protected vector m_vTurnGlowColor;

    [Attribute(defvalue: "0", uiwidget: UIWidgets.EditBox, desc: "Emissive multiplier at the dim point of the turn pulse.", params: "0 1000 0.05", category: "Blackjack Card Glow")]
    protected float m_fTurnGlowMinIntensity;

    [Attribute(defvalue: "2", uiwidget: UIWidgets.EditBox, desc: "Emissive multiplier at the peak of the turn pulse.", params: "0 1000 0.05", category: "Blackjack Card Glow")]
    protected float m_fTurnGlowMaxIntensity;

    [Attribute(defvalue: "0.4", uiwidget: UIWidgets.EditBox, desc: "Turn pulses per second.", params: "0.1 10 0.1", category: "Blackjack Card Glow")]
    protected float m_fTurnPulseSpeed;

    protected static const int GLOW_OFF = 0;
    protected static const int GLOW_OWN = 1;
    protected static const int GLOW_TURN = 2;
    protected static const int TURN_PULSE_INTERVAL_MS = 33;
    // Client only. Seat whose cards are flashing (always the local player's), -1 when not flashing.
    protected int m_iGlowTurnSeat = -1;
    protected bool m_bTurnPulseRunning;
    // Client only. Last glow state logged for the local player's cards, so changes are logged once.
    protected int m_iLoggedGlow = -1;
    protected int m_iLoggedGlowSeat = -2;

    // Seats are tied to the table model's SOCKET_PLAYER_1..4 bones and the per-seat hit/stand actions.
    protected static const int MAX_PLAYERS = 4;
    protected static const string SOUND_WIN = "SOUND_BLACKJACKWIN";
    protected static const string SOUND_WIN_21 = "SOUND_PLATE_BONUS";

    //[RplProp(onRplName: "OnControlStateChanged")]
    [RplProp(onRplName: "OnGameStateChanged")]
    protected RL_BlackJackGameState m_eGameState = RL_BlackJackGameState.IDLE;

    // Players whose bet has been taken and who will be dealt into the next game.
    [RplProp()]
    protected ref array<int> m_aWaitingPlayers = new array<int>();

    [RplProp()]
    protected ref array<int> m_aActivePlayers = new array<int>();

    [RplProp(onRplName: "OnPlayerHandsChanged")]
    protected ref array<ref array<int>> m_aPlayerHands = new array<ref array<int>>();

    [RplProp(onRplName: "OnDealerHandChanged")]
    protected ref array<int> m_aDealerHand = new array<int>();

    [RplProp()]
    protected int m_iCurrentPlayerIndex = 0;

    // Server only. Bets already taken from cash, keyed by character ID.
    protected ref map<int, int> m_mWaitingBets = new map<int, int>();
    protected ref map<int, int> m_mActiveBets = new map<int, int>();
    // Server only. Character ID -> request ID of a join whose bet debit is still in flight.
    protected ref map<int, int> m_mPendingJoins = new map<int, int>();
    protected int m_iNextJoinRequestId = 1;
    protected float m_fPlayerTurnStartTime;
    protected bool m_bPlayerTimeoutActive = false;

    protected ref array<int> m_aDeck = new array<int>();
    protected int m_iDeckIndex;

    // Client only. Card visuals are spawned locally from the replicated hands; the server never spawns networked cards.
    protected ref array<ref array<IEntity>> m_aSeatCardEntities = new array<ref array<IEntity>>();
    protected ref array<ref array<int>> m_aSeatCardValues = new array<ref array<int>>();
    protected ref array<IEntity> m_aDealerCardEntities = new array<IEntity>();
    protected ref array<int> m_aDealerCardValues = new array<int>();
    protected static float CARD_OFFSET_DISTANCE = 0.08; // Distance between cards



    protected ref array<string> m_aCardPrefabs = {
        "{BB94D3B112727F7C}",
        "{0D5AF5D16B978C25}",
        "{E8C6B92867721B4E}",
        "{D5F29C10121E9279}",
        "{306ED0E91EFB0512}",
        "{5C3AE409A23F8A3C}",
        "{B9A6A8F0AEDA1D57}",
        "{2652AE7948E69852}",
        "{C3CEE28044030F39}",
        "{64F34D71076488BE}",
        "{C1D80FEA7BB7CC66}",
        "{04C80E4826BC0EAE}",
        "{4D45989C9E64359D}"
    };
    protected ref array<string> m_aCardNames = {
        "Ace", "2", "3", "4", "5", "6", "7", "8", "9", "10", "Jack", "Queen", "King"
    };


    override void OnPostInit(IEntity owner)
	{
        super.OnPostInit(owner);
        if (m_iMinBetAmount < 1) m_iMinBetAmount = 1;
        if (m_iWaitingPeriod < 1) m_iWaitingPeriod = 1;
        if (m_fCardDealingDelay < 0.5) m_fCardDealingDelay = 0.5;
        if (m_fPlayerTimeout < 5) m_fPlayerTimeout = 5;
        if (m_fResultDisplayTime < 2) m_fResultDisplayTime = 2;

        if(Replication.IsServer())
        {

            m_eGameState = RL_BlackJackGameState.IDLE;
            m_aWaitingPlayers = new array<int>();
            m_aActivePlayers = new array<int>();
            m_aPlayerHands = new array<ref array<int>>();
            m_aDealerHand = new array<int>();
            m_iCurrentPlayerIndex = 0;
            OnGameStateChanged();
            OnPlayerHandsChanged();
            OnDealerHandChanged();
            Replication.BumpMe();
        }
        m_aDeck = new array<int>();
        m_iDeckIndex = 0;

        InitializeDeck();

        // Players who stream in mid-hand build the cards from the state they received.
        if (!RL_Utils.IsDedicatedServer())
            GetGame().GetCallqueue().CallLater(RefreshCardVisuals, 1000, false);


	}

    override void OnDelete(IEntity owner)
    {
        ScriptCallQueue callQueue = GetGame().GetCallqueue();
        if (callQueue)
        {
            callQueue.Remove(StartBlackJackGame);
            callQueue.Remove(DealCard);
            callQueue.Remove(OnPlayerTimeout);
            callQueue.Remove(DealerHitWithDelay);
            callQueue.Remove(ResetGame);
            callQueue.Remove(DealerTurn);
            callQueue.Remove(RefreshCardVisuals);
            callQueue.Remove(UpdateTurnPulse);
        }
        ClearCardVisuals();
        super.OnDelete(owner);
    }

    // Card socket on the table model: SOCKET_DEALER for the dealer (-1), SOCKET_PLAYER_<seat + 1> for a seat.
    protected bool GetSpawnPos(int playerIndex, inout vector outMatrix[4])
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

        Animation tableAnimation = eOwner.GetAnimation();
        if (!tableAnimation) return false;

        string socketName = "SOCKET_DEALER";
        if (playerIndex != -1) socketName = "SOCKET_PLAYER_" + (playerIndex + 1).ToString();

        TNodeId boneIndex = tableAnimation.GetBoneIndex(socketName);
        if (boneIndex == -1)
        {
            Print(string.Format("[RL_BlackJackManager] Table is missing card socket %1", socketName), LogLevel.WARNING);
            return false;
        }

        tableAnimation.GetBoneMatrix(boneIndex, outMatrix);
        return true;
    }

    // Add public getter methods for client-side validation
    RL_BlackJackGameState GetGameState()
    {
        return m_eGameState;
    }

    bool IsPlayerWaiting(int characterId)
    {
        //Print(string.Format("IsPlayerWaiting check for characterId=%1: %2", characterId, m_aWaitingPlayers.ToString()));
        return m_aWaitingPlayers && m_aWaitingPlayers.Contains(characterId);
    }

    // Server only: the player's join bet is still being taken.
    bool IsJoinPending(int characterId)
    {
        return m_mPendingJoins && m_mPendingJoins.Contains(characterId);
    }


    bool IsCurrentPlayer(int characterId)
    {
        //Print(string.Format("IsCurrentPlayer check for characterId=%1: currentIndex=%2, activePlayers=%3", characterId, m_iCurrentPlayerIndex, m_aActivePlayers));
        if (m_iCurrentPlayerIndex >= m_aActivePlayers.Count()) return false;
        return m_aActivePlayers[m_iCurrentPlayerIndex] == characterId;
    }
    int GetPlayerIndex(int characterId)
    {
        if(!m_aActivePlayers || m_aActivePlayers.Count() < 1) return -1;
        return m_aActivePlayers.Find(characterId);
    }
    int GetHandValue(int characterId)
    {
        int index = m_aActivePlayers.Find(characterId);
        if(index== -1) return 0;
        return RL_BlackJackUtils.CalculateHandValue(m_aPlayerHands[index]);
    }
    int GetDealerHandValue()
    {
        return RL_BlackJackUtils.CalculateHandValue(m_aDealerHand);
    }

    int GetMinBetAmount()
    {
        return m_iMinBetAmount;
    }

    void LeaveGame(SCR_ChimeraCharacter character, int characterId)
    {
        if (!Replication.IsServer()) return;
        if(!character || character.IsDeleted()) return;
        if (m_eGameState != RL_BlackJackGameState.WAITING_FOR_PLAYERS && m_eGameState != RL_BlackJackGameState.IDLE)
            return;

        // A join still in flight is refunded by its callback once the debit lands.
        if (m_mPendingJoins.Contains(characterId))
        {
            m_mPendingJoins.Remove(characterId);
            character.DoSetGameInProgress(false);
            character.Notify("Leaving the table. Your bet will be returned.", "BLACKJACK", 5, RL_NotificationType.PRIMARY);
        }

        int index = m_aWaitingPlayers.Find(characterId);
        if (index != -1)
        {
            m_aWaitingPlayers.Remove(index);
            int bet;
            if (m_mWaitingBets.Find(characterId, bet))
            {
                m_mWaitingBets.Remove(characterId);
                RefundBet(characterId, bet, "Left the table");
            }
            character.DoSetGameInProgress(false);
            Print(string.Format("Player %1 left the waiting room. Players: %2/%3", characterId, m_aWaitingPlayers.Count(), MAX_PLAYERS));
            Replication.BumpMe();
        }

        // If no players are left during waiting, return to idle
        if (m_aWaitingPlayers.Count() == 0 && m_mPendingJoins.Count() == 0 && m_eGameState == RL_BlackJackGameState.WAITING_FOR_PLAYERS)
        {
            m_eGameState = RL_BlackJackGameState.IDLE;
            GetGame().GetCallqueue().Remove(StartBlackJackGame);
            Replication.BumpMe();
            OnGameStateChanged();
        }
    }
    protected void InitializeDeck()
    {
        m_aDeck.Clear();
        m_aDeck = RL_BlackJackUtils.GetNewDeck();
        m_iDeckIndex = 0;
    }

    // The bet is taken from cash before the player is seated, so a lost hand can't be dodged by emptying cash.
    void JoinGame(SCR_ChimeraCharacter character, int characterId)
    {
        if (!Replication.IsServer()) return;
        if (m_eGameState != RL_BlackJackGameState.WAITING_FOR_PLAYERS && m_eGameState != RL_BlackJackGameState.IDLE)
            return;

        if(!character || character.IsDeleted()) return;

        if(character.IsGameInProgress())
        {
            character.Notify("You are already in a game", "BLACKJACK", 5, RL_NotificationType.ERROR);
            return;
        }

        if (m_aWaitingPlayers.Contains(characterId) || m_mPendingJoins.Contains(characterId))
        {
            Print(string.Format("Character %1 is already in the waiting room.", characterId));
            return;
        }

        if (m_aWaitingPlayers.Count() + m_mPendingJoins.Count() >= MAX_PLAYERS)
        {
            character.Notify("This table is full.", "BLACKJACK", 5, RL_NotificationType.ERROR);
            return;
        }

        int bet = m_iMinBetAmount;
        if (character.GetCash() < bet)
        {
            character.Notify(string.Format("You need %1 cash to play at this table.", RL_Utils.FormatMoney(bet)), "BLACKJACK", 5, RL_NotificationType.ERROR);
            return;
        }

        RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
        if (!characterHelper) return;

        int requestId = m_iNextJoinRequestId;
        m_iNextJoinRequestId++;
        m_mPendingJoins.Set(characterId, requestId);
        character.DoSetGameInProgress(true);

        // ID-only context: the character may be gone when the debit returns.
        Tuple3<string, int, int> context(characterId.ToString(), bet, requestId);
        characterHelper.TransactMoney(characterId.ToString(), -bet, 0, this, "JoinBetCallback", context);
    }

    void JoinBetCallback(bool success, Managed context)
    {
        if (!Replication.IsServer()) return;
        Tuple3<string, int, int> typedContext = Tuple3<string, int, int>.Cast(context);
        if (!typedContext) return;

        int characterId = typedContext.param1.ToInt();
        int bet = typedContext.param2;
        int pendingRequestId;
        bool stillPending = m_mPendingJoins.Find(characterId, pendingRequestId) && pendingRequestId == typedContext.param3;
        if (stillPending) m_mPendingJoins.Remove(characterId);

        SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typedContext.param1);

        if (!success)
        {
            if (stillPending && character && !character.IsDeleted())
            {
                character.DoSetGameInProgress(false);
                character.Notify(string.Format("You need %1 cash to play at this table.", RL_Utils.FormatMoney(bet)), "BLACKJACK", 5, RL_NotificationType.ERROR);
            }
            OnPendingJoinResolved();
            return;
        }

        bool canSeat = stillPending
            && (m_eGameState == RL_BlackJackGameState.WAITING_FOR_PLAYERS || m_eGameState == RL_BlackJackGameState.IDLE)
            && !m_aWaitingPlayers.Contains(characterId)
            && m_aWaitingPlayers.Count() < MAX_PLAYERS
            && character && !character.IsDeleted();

        if (!canSeat)
        {
            // Left, timed out of the join window, or the table filled while the debit was in flight.
            RefundBet(characterId, bet, "Join cancelled");
            if (stillPending && character && !character.IsDeleted())
                character.DoSetGameInProgress(false);
            OnPendingJoinResolved();
            return;
        }

        m_aWaitingPlayers.Insert(characterId);
        m_mWaitingBets.Set(characterId, bet);
        character.Notify(string.Format("Bet placed: %1. The game starts shortly.", RL_Utils.FormatMoney(bet)), "BLACKJACK", 5, RL_NotificationType.PRIMARY);

        if (m_eGameState == RL_BlackJackGameState.IDLE)
        {
            Print(string.Format("BlackJack game started by character %1", characterId));
            m_eGameState = RL_BlackJackGameState.WAITING_FOR_PLAYERS;
            GetGame().GetCallqueue().CallLater(StartBlackJackGame, m_iWaitingPeriod * 1000, false);
            OnGameStateChanged();
        }

        Replication.BumpMe();
    }

    protected void OnPendingJoinResolved()
    {
        if (m_eGameState == RL_BlackJackGameState.WAITING_FOR_PLAYERS && m_aWaitingPlayers.Count() == 0 && m_mPendingJoins.Count() == 0)
        {
            m_eGameState = RL_BlackJackGameState.IDLE;
            GetGame().GetCallqueue().Remove(StartBlackJackGame);
            Replication.BumpMe();
            OnGameStateChanged();
        }
    }

    protected void RefundBet(int characterId, int bet, string reason)
    {
        if (bet < 1) return;
        Tuple3<string, int, string> context(characterId.ToString(), bet, reason);
        CreditOrLog(characterId, bet, "RefundBetCallback", context, reason);
    }

    void RefundBetCallback(bool success, Managed context)
    {
        Tuple3<string, int, string> typedContext = Tuple3<string, int, string>.Cast(context);
        if (!typedContext) return;

        if (!success)
        {
            LogPayoutFailure(typedContext.param1, typedContext.param2, typedContext.param3);
            return;
        }

        SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typedContext.param1);
        if (character && !character.IsDeleted())
            character.Notify(string.Format("%1 bet returned", RL_Utils.FormatMoney(typedContext.param2)), "BLACKJACK", 5, RL_NotificationType.PRIMARY);
    }

    // TransactMoney silently drops credits for characters that are no longer spawned, so log those for staff.
    protected bool CreditOrLog(int characterId, int amount, string callbackFunction, Managed context, string reason)
    {
        RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
        SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId.ToString());
        if (!characterHelper || !character || character.IsDeleted())
        {
            LogPayoutFailure(characterId.ToString(), amount, reason + " (player offline)");
            return false;
        }
        characterHelper.TransactMoney(characterId.ToString(), amount, 0, this, callbackFunction, context);
        return true;
    }

    protected void LogPayoutFailure(string characterId, int amount, string reason)
    {
        Print(string.Format("[RL_BlackJackManager] Payout failed cid=%1 amount=%2 reason=%3", characterId, amount, reason), LogLevel.ERROR);
        RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
        if (!characterHelper) return;
        JsonSaveContext jsonData = new JsonSaveContext();
        jsonData.WriteValue("amount", amount);
        jsonData.WriteValue("reason", reason);
        characterHelper.PlayerLog(characterId, "Blackjack Payout Failed", jsonData.SaveToString());
    }

    protected void StartBlackJackGame()
    {
        if (m_eGameState != RL_BlackJackGameState.WAITING_FOR_PLAYERS)
        {
            Print("Cannot start game: Not in WAITING_FOR_PLAYERS state.");
            return;

        }
        if (m_aWaitingPlayers.Count() == 0)
        {
            // Joins still in flight are refunded by their callbacks.
            m_eGameState = RL_BlackJackGameState.IDLE;
            Replication.BumpMe();
            OnGameStateChanged();
            return;
        }

        m_eGameState = RL_BlackJackGameState.DEALING_CARDS;
        m_aActivePlayers.Copy(m_aWaitingPlayers);
        m_aWaitingPlayers.Clear();
        m_mActiveBets.Copy(m_mWaitingBets);
        m_mWaitingBets.Clear();

        // Initialize player hands
        m_aPlayerHands.Clear();
        m_aDealerHand.Clear();
        for (int i = 0; i < m_aActivePlayers.Count(); i++)
        {
            m_aPlayerHands.Insert(new array<int>());
        }

        Replication.BumpMe();
        OnGameStateChanged();
        OnPlayerHandsChanged();

        InitializeDeck();

        GetGame().GetCallqueue().Remove(OnPlayerTimeout);
        m_bPlayerTimeoutActive = false;

        DealCard(0, 0);
    }
    protected void DealCard(int round, int playerIndex)
    {
        if (round >= 2)
        {
            // All cards dealt, start player turns
            m_eGameState = RL_BlackJackGameState.PLAYER_TURN;
            m_iCurrentPlayerIndex = 0;
            m_fPlayerTurnStartTime = GetGame().GetWorld().GetWorldTime();

            // Start player timeout
            GetGame().GetCallqueue().CallLater(OnPlayerTimeout, m_fPlayerTimeout * 1000, false);
            m_bPlayerTimeoutActive = true;

            Replication.BumpMe();
            OnGameStateChanged();
            OnPlayerHandsChanged();
            OnDealerHandChanged();
            return;
        }

        if (playerIndex < m_aActivePlayers.Count())
        {
            // Deal to current player
            int card = DrawCard();
            m_aPlayerHands[playerIndex].Insert(card);

            Replication.BumpMe();
            OnPlayerHandsChanged();

            // Schedule next player
            GetGame().GetCallqueue().CallLater(DealCard, m_fCardDealingDelay * 1000, false, round, playerIndex + 1);
        }
        else
        {
            // Deal to dealer - only on first round (round 0)
            if (round == 0)
            {
                int dealerCard = DrawCard();
                m_aDealerHand.Insert(dealerCard);

                Replication.BumpMe();
                OnDealerHandChanged();
            }

            // Move to next round or finish dealing
            GetGame().GetCallqueue().CallLater(DealCard, m_fCardDealingDelay * 1000, false, round + 1, 0);
        }
    }

    protected void OnPlayerTimeout()
    {
        if (m_eGameState != RL_BlackJackGameState.PLAYER_TURN || !m_bPlayerTimeoutActive)
            return;

        if (m_iCurrentPlayerIndex >= m_aActivePlayers.Count())
            return;

        int currentPlayerId = m_aActivePlayers[m_iCurrentPlayerIndex];

        // Automatically make the player stand due to timeout
        //Print(string.Format("Player %1 timed out, automatically standing", currentPlayerId));
        m_bPlayerTimeoutActive = false;
        NextPlayer();
    }

    protected int DrawCard()
    {
        if (m_iDeckIndex >= m_aDeck.Count())
        {
            InitializeDeck(); // Reshuffle if deck is empty
        }

        int card = m_aDeck[m_iDeckIndex];
        m_iDeckIndex++;
        return card;
    }

    // Client: make the local card entities match the replicated hands. Only new cards are spawned;
    // a hand that no longer starts with what is shown (new game, reset) is rebuilt.
    protected void RefreshCardVisuals()
    {
        if (RL_Utils.IsDedicatedServer()) return;
        IEntity eOwner = GetOwner();
        if (!eOwner || eOwner.IsDeleted()) return;

        int handCount = 0;
        if (m_aPlayerHands) handCount = m_aPlayerHands.Count();

        for (int staleSeat = m_aSeatCardEntities.Count() - 1; staleSeat >= handCount; staleSeat--)
        {
            DeleteCardEntities(m_aSeatCardEntities[staleSeat]);
            m_aSeatCardEntities.Remove(staleSeat);
            m_aSeatCardValues.Remove(staleSeat);
        }

        for (int seat = 0; seat < handCount; seat++)
        {
            if (seat >= m_aSeatCardEntities.Count())
            {
                m_aSeatCardEntities.Insert(new array<IEntity>());
                m_aSeatCardValues.Insert(new array<int>());
            }
            SyncHandVisuals(m_aPlayerHands[seat], seat, m_aSeatCardEntities[seat], m_aSeatCardValues[seat]);
        }

        SyncHandVisuals(m_aDealerHand, -1, m_aDealerCardEntities, m_aDealerCardValues);
        UpdateCardGlow();
    }

    // Client: the local player's cards glow purple, flashing green on their turn. All other cards are dark.
    protected void UpdateCardGlow()
    {
        if (RL_Utils.IsDedicatedServer()) return;

        int localSeat = GetLocalSeat();
        bool localTurn = localSeat != -1 && m_eGameState == RL_BlackJackGameState.PLAYER_TURN && m_iCurrentPlayerIndex == localSeat;

        int localGlow = GLOW_OFF;
        int localCards = 0;
        int localMaterials = 0;
        for (int seat = 0; seat < m_aSeatCardEntities.Count(); seat++)
        {
            int glow = GLOW_OFF;
            if (seat == localSeat)
            {
                glow = GLOW_OWN;
                if (localTurn) glow = GLOW_TURN;
                localGlow = glow;
                localCards = m_aSeatCardEntities[seat].Count();
            }
            int applied = ApplyCardGlow(m_aSeatCardEntities[seat], glow);
            if (seat == localSeat) localMaterials = applied;
        }
        ApplyCardGlow(m_aDealerCardEntities, GLOW_OFF);

        if (localGlow != m_iLoggedGlow || localSeat != m_iLoggedGlowSeat)
        {
            m_iLoggedGlow = localGlow;
            m_iLoggedGlowSeat = localSeat;
            if (GetGame().InPlayMode()) Print(string.Format("[RL_BlackJackManager] Card glow seat=%1 mode=%2 (0 off, 1 own, 2 turn) state=%3 currentSeat=%4 cards=%5 materials=%6", localSeat, localGlow, m_eGameState, m_iCurrentPlayerIndex, localCards, localMaterials));
        }

        m_iGlowTurnSeat = -1;
        if (localTurn) m_iGlowTurnSeat = localSeat;
        SetTurnPulseRunning(localTurn);
    }

    protected int GetLocalSeat()
    {
        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
        if (!character || character.IsDeleted() || !m_aActivePlayers) return -1;
        return m_aActivePlayers.Find(character.GetCharacterId().ToInt());
    }

    // Returns how many cards had a material to drive.
    protected int ApplyCardGlow(array<IEntity> entities, int glow)
    {
        if (!entities) return 0;

        int packedColor = Color.FromVector(m_vOwnGlowColor).PackToInt();
        float intensity = 0;
        if (glow == GLOW_OWN)
        {
            intensity = m_fOwnGlowIntensity;
        }
        else if (glow == GLOW_TURN)
        {
            packedColor = Color.FromVector(m_vTurnGlowColor).PackToInt();
            intensity = GetTurnFlashIntensity();
        }

        int applied = 0;
        foreach (IEntity cardEntity : entities)
        {
            if (!cardEntity || cardEntity.IsDeleted()) continue;
            ParametricMaterialInstanceComponent material = RL_Comp<ParametricMaterialInstanceComponent>.Find(cardEntity);
            if (!material) continue;
            material.SetEmissiveColor(packedColor);
            material.SetEmissiveMultiplier(intensity);
            applied++;
        }
        return applied;
    }

    // Smooth, even pulse between the dim and bright levels: the glow rises and falls at the same gentle rate.
    protected float GetTurnFlashIntensity()
    {
        BaseWorld world = GetGame().GetWorld();
        if (!world) return m_fTurnGlowMaxIntensity;
        float seconds = world.GetWorldTime() / 1000.0;
        float wave = 0.5 + 0.5 * Math.Sin(seconds * Math.PI2 * m_fTurnPulseSpeed);
        return Math.Lerp(m_fTurnGlowMinIntensity, m_fTurnGlowMaxIntensity, wave);
    }

    // The flash timer only runs while it is the local player's turn.
    protected void SetTurnPulseRunning(bool running)
    {
        if (running == m_bTurnPulseRunning) return;
        m_bTurnPulseRunning = running;
        if (running)
            GetGame().GetCallqueue().CallLater(UpdateTurnPulse, TURN_PULSE_INTERVAL_MS, true);
        else
            GetGame().GetCallqueue().Remove(UpdateTurnPulse);
    }

    protected void UpdateTurnPulse()
    {
        // The turn moved on (current seat replicates without a callback), so recolour everything.
        if (m_eGameState != RL_BlackJackGameState.PLAYER_TURN || m_iCurrentPlayerIndex != m_iGlowTurnSeat)
        {
            UpdateCardGlow();
            return;
        }
        if (m_iGlowTurnSeat < 0 || m_iGlowTurnSeat >= m_aSeatCardEntities.Count()) return;
        ApplyCardGlow(m_aSeatCardEntities[m_iGlowTurnSeat], GLOW_TURN);
    }

    protected void SyncHandVisuals(array<int> hand, int seatIndex, array<IEntity> entities, array<int> shownValues)
    {
        if (!hand)
        {
            DeleteCardEntities(entities);
            shownValues.Clear();
            return;
        }

        bool stillMatches = shownValues.Count() <= hand.Count();
        for (int shown = 0; stillMatches && shown < shownValues.Count(); shown++)
        {
            if (shownValues[shown] != hand[shown]) stillMatches = false;
        }
        if (!stillMatches)
        {
            DeleteCardEntities(entities);
            shownValues.Clear();
        }

        for (int cardIndex = shownValues.Count(); cardIndex < hand.Count(); cardIndex++)
        {
            entities.Insert(SpawnCardVisual(hand[cardIndex], seatIndex, cardIndex));
            shownValues.Insert(hand[cardIndex]);
        }
    }

    protected IEntity SpawnCardVisual(int cardNumber, int seatIndex, int cardIndex)
    {
        if (cardNumber < 1 || cardNumber > m_aCardPrefabs.Count()) return null;

        vector spawnMatrix[4];
        if (!GetSpawnPos(seatIndex, spawnMatrix)) return null;

        // Fan the cards out along the socket's X axis, stacking player cards slightly so they don't z-fight.
        float cardSpawnHeight = m_fCardHeightOffset;
        if (seatIndex != -1) cardSpawnHeight += 0.001 * cardIndex;
        vector localOffset = Vector(CARD_OFFSET_DISTANCE * cardIndex, 0, 0);

        vector transformedOffset;
        transformedOffset[0] = spawnMatrix[0][0] * localOffset[0] + spawnMatrix[1][0] * localOffset[1] + spawnMatrix[2][0] * localOffset[2];
        transformedOffset[1] = spawnMatrix[0][1] * localOffset[0] + spawnMatrix[1][1] * localOffset[1] + spawnMatrix[2][1] * localOffset[2];
        transformedOffset[2] = spawnMatrix[0][2] * localOffset[0] + spawnMatrix[1][2] * localOffset[1] + spawnMatrix[2][2] * localOffset[2];
        spawnMatrix[3] = spawnMatrix[3] + transformedOffset;
        spawnMatrix[3][1] = spawnMatrix[3][1] + cardSpawnHeight;

        EntitySpawnParams spawnParams = EntitySpawnParams();
        spawnParams.TransformMode = ETransformMode.WORLD;
        vector worldMatrix[4];
        GetOwner().GetWorldTransform(worldMatrix);
        Math3D.MatrixMultiply4(worldMatrix, spawnMatrix, spawnParams.Transform);

        IEntity cardEntity = RL_Utils.SpawnEntityPrefabLocal(Resource.Load(m_aCardPrefabs[cardNumber - 1]), spawnParams);
        if (!cardEntity)
            Print(string.Format("[RL_BlackJackManager] Failed to spawn card %1 for seat %2", cardNumber, seatIndex), LogLevel.WARNING);
        return cardEntity;
    }

    protected void DeleteCardEntities(array<IEntity> entities)
    {
        if (!entities) return;
        foreach (IEntity cardEntity : entities)
        {
            if (cardEntity && !cardEntity.IsDeleted())
                SCR_EntityHelper.DeleteEntityAndChildren(cardEntity);
        }
        entities.Clear();
    }

    protected void ClearCardVisuals()
    {
        SetTurnPulseRunning(false);
        m_iGlowTurnSeat = -1;
        foreach (array<IEntity> seatEntities : m_aSeatCardEntities)
        {
            DeleteCardEntities(seatEntities);
        }
        m_aSeatCardEntities.Clear();
        m_aSeatCardValues.Clear();
        DeleteCardEntities(m_aDealerCardEntities);
        m_aDealerCardValues.Clear();
    }

    // Player actions
    void PlayerHit(int characterId)
    {
        if (!Replication.IsServer()) return;
        if (m_eGameState != RL_BlackJackGameState.PLAYER_TURN)
            return;

        int playerIndex = m_aActivePlayers.Find(characterId);
        if (playerIndex == -1 || playerIndex != m_iCurrentPlayerIndex)
            return;

        // Cancel current timeout and clear flag
        GetGame().GetCallqueue().Remove(OnPlayerTimeout);
        m_bPlayerTimeoutActive = false;

        int card = DrawCard();
        m_aPlayerHands[playerIndex].Insert(card);

        if (RL_BlackJackUtils.CalculateHandValue(m_aPlayerHands[playerIndex]) > 21)
        {
            //Print(string.Format("Player %1 busted!", characterId));
            NextPlayer();
        }
        else
        {
            // Restart timeout for next decision
            m_fPlayerTurnStartTime = GetGame().GetWorld().GetWorldTime();
            GetGame().GetCallqueue().CallLater(OnPlayerTimeout, m_fPlayerTimeout * 1000, false);
            m_bPlayerTimeoutActive = true;
        }

        Replication.BumpMe();
        OnPlayerHandsChanged();
    }

    void PlayerStand(int characterId)
    {
        if (!Replication.IsServer()) return;
        if (m_eGameState != RL_BlackJackGameState.PLAYER_TURN)
            return;

        int playerIndex = m_aActivePlayers.Find(characterId);
        if (playerIndex == -1 || playerIndex != m_iCurrentPlayerIndex)
            return;

        // Cancel current timeout and clear flag
        GetGame().GetCallqueue().Remove(OnPlayerTimeout);
        m_bPlayerTimeoutActive = false;

        NextPlayer();
    }

    protected void NextPlayer()
    {
        m_iCurrentPlayerIndex++;
        if (m_iCurrentPlayerIndex >= m_aActivePlayers.Count())
        {
            m_eGameState = RL_BlackJackGameState.DEALER_TURN;
            Replication.BumpMe();
            OnGameStateChanged();
            // Give players a beat before the dealer reveals the hole card.
            GetGame().GetCallqueue().CallLater(DealerTurn, m_fCardDealingDelay * 1000, false);
        }
        else
        {
            // Start timeout for next player
            m_fPlayerTurnStartTime = GetGame().GetWorld().GetWorldTime();
            GetGame().GetCallqueue().CallLater(OnPlayerTimeout, m_fPlayerTimeout * 1000, false);
            m_bPlayerTimeoutActive = true;
            Replication.BumpMe();
        }
    }

    protected void DealerTurn()
    {
        // Cancel any remaining player timeouts
        GetGame().GetCallqueue().Remove(OnPlayerTimeout);
        m_bPlayerTimeoutActive = false;

        // First, deal the dealer's second card (hole card)
        int secondCard = DrawCard();
        m_aDealerHand.Insert(secondCard);

        Replication.BumpMe();
        OnDealerHandChanged();

        // Then continue with normal dealer hitting logic after a delay
        GetGame().GetCallqueue().CallLater(DealerHitWithDelay, m_fCardDealingDelay * 1000, false);
    }

    protected void DealerHitWithDelay()
    {
        if (RL_BlackJackUtils.CalculateHandValue(m_aDealerHand) < 17)
        {
            int card = DrawCard();
            m_aDealerHand.Insert(card);

            Replication.BumpMe();
            OnDealerHandChanged();

            // Continue hitting with delay
            GetGame().GetCallqueue().CallLater(DealerHitWithDelay, m_fCardDealingDelay * 1000, false);
        }
        else
        {
            // Dealer is done, end game
            EndGame();
        }
    }

    // Bets were taken on join: losers get nothing back, pushes are refunded, winners are paid stake + winnings.
    protected void EndGame()
    {
        m_eGameState = RL_BlackJackGameState.GAME_OVER;
        Replication.BumpMe();
        OnGameStateChanged();

        int dealerValue = RL_BlackJackUtils.CalculateHandValue(m_aDealerHand);
        bool dealerNatural = dealerValue == 21 && m_aDealerHand.Count() == 2;
        //Print(string.Format("Dealer final value: %1", dealerValue));

        RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

        // Determine winners
        for (int i = 0; i < m_aActivePlayers.Count(); i++)
        {
            int playerValue = RL_BlackJackUtils.CalculateHandValue(m_aPlayerHands[i]);
            bool playerNatural = playerValue == 21 && m_aPlayerHands[i].Count() == 2;
            int characterId = m_aActivePlayers[i];
            int bet = m_mActiveBets.Get(characterId);

            SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId.ToString());
            if (character && !character.IsDeleted())
                character.DoSetGameInProgress(false);

            int payout = 0;
            bool tie = false;

            if (playerValue > 21)
            {
                //Print(string.Format("Player %1 loses (bust)", characterId));
            }
            else if (playerNatural && dealerNatural)
            {
                tie = true;
            }
            else if (playerNatural) // Natural Blackjack pays 3:2
            {
                payout = Math.Round(bet * 2.5);
            }
            else if (dealerNatural)
            {
                //Print(string.Format("Player %1 loses (dealer blackjack)", characterId));
            }
            else if (dealerValue > 21 || playerValue > dealerValue)
            {
                payout = bet * 2;
            }
            else if (playerValue == dealerValue)
            {
                tie = true;
            }

			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("bet", bet);
            jsonData.WriteValue("player_value", playerValue);
            jsonData.WriteValue("dealer_value", dealerValue);
            jsonData.WriteValue("winning", payout);
            jsonData.WriteValue("tie", tie);
            if (character && !character.IsDeleted())
                jsonData.WriteValue("location", character.GetOrigin().ToString());
            if (characterHelper)
                characterHelper.PlayerLog(characterId.ToString(), "Blackjack", jsonData.SaveToString());

            if (tie)
            {
                RefundBet(characterId, bet, "Push");
                continue;
            }

            if (payout < 1)
            {
                if (character && !character.IsDeleted())
                    character.Notify(string.Format("You lost %1", RL_Utils.FormatMoney(bet)), "BLACKJACK", 15);
                continue;
            }

            string sound = SOUND_WIN;
            if (playerValue == 21) sound = SOUND_WIN_21;
            Tuple4<string, int, int, string> context(characterId.ToString(), bet, payout, sound);
            CreditOrLog(characterId, payout, "PayoutCallback", context, "Win payout");
        }

        // Reset for next game
        GetGame().GetCallqueue().CallLater(ResetGame, m_fResultDisplayTime * 1000, false);
    }

    void PayoutCallback(bool success, Managed context)
    {
        Tuple4<string, int, int, string> typedContext = Tuple4<string, int, int, string>.Cast(context);
        if (!typedContext) return;

        if (!success)
        {
            // No blind retry: a timed-out credit may already have landed. Log it for staff instead.
            LogPayoutFailure(typedContext.param1, typedContext.param3, "Win payout");
        }

        SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typedContext.param1);
        if (!character || character.IsDeleted()) return;

        if (!success)
        {
            character.Notify("Payout failed. Contact staff with code BJ-PAYOUT.", "BLACKJACK", 10, RL_NotificationType.ERROR);
            return;
        }

        // The payout includes the returned stake; tell the player only what they won on top of it.
        int profit = typedContext.param3 - typedContext.param2;
        character.Notify(string.Format("You bet %1 and won %2", RL_Utils.FormatMoney(typedContext.param2), RL_Utils.FormatMoney(profit)), "BLACKJACK", 15);
        PlayResultSound(character, typedContext.param4);
    }

    // Plays for the winning player only. A hosting player does not receive its own owner RPCs.
    protected void PlayResultSound(SCR_ChimeraCharacter character, string soundName)
    {
        if (RL_Utils.GetLocalCharacter() == character) character.PlayCommonSoundLocally(soundName);
        else character.PlayCommonSoundOwner(soundName);
    }

    protected void ResetGame()
    {
        // Cancel any pending timeouts
        GetGame().GetCallqueue().Remove(OnPlayerTimeout);
        m_bPlayerTimeoutActive = false;

        m_eGameState = RL_BlackJackGameState.IDLE;
        m_aActivePlayers.Clear();
        m_aPlayerHands.Clear();
        m_aDealerHand.Clear();
        m_mActiveBets.Clear();
        m_iCurrentPlayerIndex = 0;

        OnGameStateChanged();
        OnPlayerHandsChanged();
        OnDealerHandChanged();

        Replication.BumpMe();
    }
    void OnGameStateChanged()
    {
        if (!GetGame().InPlayMode() || RL_Utils.IsDedicatedServer()) return;
        Print("OnGameStateChanged called.");
        UpdateCardGlow();
        //Print("OnGameStateChanged called pass server.");

        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
        if (!character || character.IsDeleted()) return;
        //Print("OnGameStateChanged called pass character.");

        int characterId = character.GetCharacterId().ToInt();
        bool isRelevant = false;

        // Relevant if player is in waiting, active, or it's dealer turn/game over and player was in game
        if (m_aWaitingPlayers && m_aWaitingPlayers.Contains(characterId))
            isRelevant = true;
        if (m_aActivePlayers && m_aActivePlayers.Contains(characterId))
            isRelevant = true;

        if (isRelevant)
        {
            string stateName = "";
            switch (m_eGameState)
            {
                case RL_BlackJackGameState.IDLE:
                    stateName = "Idle";
                    RL_Utils.Notify(string.Format("Game state changed to %1", stateName), "BLACKJACK", 5, RL_NotificationType.PRIMARY);
                    break;
                case RL_BlackJackGameState.WAITING_FOR_PLAYERS:
                    stateName = "Waiting for Players";
                    break;
                case RL_BlackJackGameState.DEALING_CARDS:
                    stateName = "Game started, dealing cards";
                    break;
                case RL_BlackJackGameState.PLAYER_TURN:
                    // Do not alert for player turn if not current player
                    int playerIndex = m_aActivePlayers.Find(characterId);
                    if (playerIndex != -1 && playerIndex == m_iCurrentPlayerIndex)
                    {
                        stateName = "It's your turn!";
                    }
                    break;
                case RL_BlackJackGameState.DEALER_TURN:
                    stateName = "It's the dealer's turn";
                    break;
                case RL_BlackJackGameState.GAME_OVER:
                    //stateName = "Game Over";
                    break;
                default:
                    stateName = ""
            }
            if(stateName != "")
                RL_Utils.Notify(stateName, "BLACKJACK", 5, RL_NotificationType.PRIMARY);
        }

        Print(string.Format("Game state changed to %1", m_eGameState));
    }

    // Local tracking copy of the player's hand for notification
    protected ref array<int> m_aLocalPlayerHand = new array<int>();

    void OnPlayerHandsChanged()
    {
        if (RL_Utils.IsDedicatedServer()) return;
        RefreshCardVisuals();

        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
        if (!character || character.IsDeleted()) return;

        int characterId = character.GetCharacterId().ToInt();
        int playerIndex = m_aActivePlayers.Find(characterId);

        if (playerIndex != -1)
        {
            array<int> currentHand = m_aPlayerHands[playerIndex];
            // If hand is emptied, just update local copy, no notification
            if (currentHand.Count() == 0)
            {
                m_aLocalPlayerHand.Clear();
            }
            else
            {
                // Check for new cards added
                if (currentHand.Count() > m_aLocalPlayerHand.Count())
                {
                    // Notify for each new card
                    for (int i = m_aLocalPlayerHand.Count(); i < currentHand.Count(); i++)
                    {
                        int cardNum = currentHand[i];
                        string cardName;
                        if (cardNum >= 1 && cardNum <= m_aCardNames.Count())
                            cardName = m_aCardNames[cardNum - 1];
                        else
                            cardName = string.Format("Card %1", cardNum);
                        int playerTotal = RL_BlackJackUtils.CalculateHandValue(currentHand);
                        RL_Utils.Notify(string.Format("You were dealt a %1 (Total: %2)", cardName, playerTotal), "BLACKJACK");
                    }
                }
                // Update local copy
                m_aLocalPlayerHand.Copy(currentHand);
            }
        }

        Print("Player hands updated.");
    }

    // Local tracking copy of the dealer's hand for notification
    protected ref array<int> m_aLocalDealerHand = new array<int>();

    void OnDealerHandChanged()
    {
        if (RL_Utils.IsDedicatedServer()) return;
        RefreshCardVisuals();

        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
        if (!character || character.IsDeleted()) return;

        int characterId = character.GetCharacterId().ToInt();
        if (m_aActivePlayers && m_aActivePlayers.Contains(characterId))
        {
            // Compare local dealer hand to current dealer hand
            if (m_aDealerHand.Count() > m_aLocalDealerHand.Count())
            {
                // Notify for each new card
                for (int i = m_aLocalDealerHand.Count(); i < m_aDealerHand.Count(); i++)
                {
                    int cardNum = m_aDealerHand[i];
                    string cardName;
                    if (cardNum >= 1 && cardNum <= m_aCardNames.Count())
                        cardName = m_aCardNames[cardNum - 1];
                    else
                        cardName = string.Format("Card %1", cardNum);

                    int dealerTotal = RL_BlackJackUtils.CalculateHandValue(m_aDealerHand);
                    RL_Utils.Notify(string.Format("Dealer drew: %1 (Total: %2)", cardName, dealerTotal), "Blackjack");
                }
            }
            // Update local copy
            m_aLocalDealerHand.Copy(m_aDealerHand);
        }

        Print("Dealer hand updated.");
    }
}
