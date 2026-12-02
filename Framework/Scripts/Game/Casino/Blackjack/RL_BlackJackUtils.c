class RL_BlackJackUtils
{
    static const int CARD_OFFSET_DISTANCE = 0.02;
    

    static array<int> GetNewDeck()
    {
        array<int> deck = {};
        for (int suit = 0; suit < 4; suit++)
        {
            for (int card = 1; card <= 13; card++)
            {
                deck.Insert(card);
            }
        }

        for (int i = deck.Count() - 1; i > 0; i--)
        {
            int j = Math.RandomInt(0, i + 1);
            int temp = deck[i];
            deck[i] = deck[j];
            deck[j] = temp;
        }
        return deck;
    }
    static int CalculateHandValue(array<int> hand)
    {
        int handValue = 0;
        int aces = 0;
        
        foreach (int card : hand)
        {
            if (card == 1) // Ace
            {
                aces++;
                handValue += 11;
            }
            else if (card > 10) // Face cards
            {
                handValue += 10;
            }
            else
            {
                handValue += card;
            }
        }
        
        // Handle aces
        while (handValue > 21 && aces > 0)
        {
            handValue -= 10; // Convert ace from 11 to 1
            aces--;
        }
        
        return handValue;
    }

}