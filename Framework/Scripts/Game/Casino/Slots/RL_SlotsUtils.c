sealed class RL_SlotsUtils
{


    static array<ref RL_SlotReel> GetReels()
	{
		array<ref RL_SlotReel> reels = {};
		
		RL_SlotReel reel1 = new RL_SlotReel();
		reel1.AddSymbol(0, 5);  // APPLE
		reel1.AddSymbol(1, 2);  // GOLD_BARS
		reel1.AddSymbol(2, 5);  // PEACH
		reel1.AddSymbol(3, 2);  // RUBY
		reel1.AddSymbol(4, 4);  // BOMB
		reel1.AddSymbol(5, 1);  // DIAMOND
		reel1.AddSymbol(6, 1);  // CAR
		reels.Insert(reel1);
		
		RL_SlotReel reel2 = new RL_SlotReel();
		reel2.AddSymbol(0, 3);  // APPLE
		reel2.AddSymbol(1, 3);  // GOLD_BARS
		reel2.AddSymbol(2, 4);  // PEACH
		reel2.AddSymbol(3, 1);  // RUBY
		reel2.AddSymbol(4, 5);  // BOMB
		reel2.AddSymbol(5, 1);  // DIAMOND
		reel2.AddSymbol(6, 3);  // CAR
		reels.Insert(reel2);
		
		RL_SlotReel reel3 = new RL_SlotReel();
		reel3.AddSymbol(0, 4);  // APPLE
		reel3.AddSymbol(1, 1);  // GOLD_BARS
		reel3.AddSymbol(2, 3);  // PEACH
		reel3.AddSymbol(3, 3);  // RUBY
		reel3.AddSymbol(4, 3);  // BOMB
		reel3.AddSymbol(5, 1);  // DIAMOND
		reel3.AddSymbol(6, 5);  // CAR
		reels.Insert(reel3);
		
		return reels;
	}
	static int GetWinnings(int bet, array<ref RL_SlotSymbol> slotSymbols, array<int> spinResult)
	{
		int slot1 = spinResult[0];
		int slot2 = spinResult[1];
		int slot3 = spinResult[2];
		
		// Check for three of a kind (jackpot)
		if (slot1 == slot2 && slot2 == slot3)
		{
			if (slot1 < slotSymbols.Count())
			{
				int symbolMultiplier = slotSymbols[slot1].multiplier;
				return bet * symbolMultiplier * 3;
			}
		}
		
		// Check for two of a kind
		if (slot1 == slot2 || slot2 == slot3 || slot1 == slot3)
		{
			int matchingSymbol = -1;
			if (slot1 == slot2) matchingSymbol = slot1;
			else if (slot2 == slot3) matchingSymbol = slot2;
			else if (slot1 == slot3) matchingSymbol = slot1;
			
			if (matchingSymbol >= 0 && matchingSymbol < slotSymbols.Count())
			{
				int symbolMultiplier = slotSymbols[matchingSymbol].multiplier;
				return bet * symbolMultiplier;
			}
		}
		
		return 0; // No win
	}
}