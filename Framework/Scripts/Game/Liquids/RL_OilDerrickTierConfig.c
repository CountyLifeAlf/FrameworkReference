class RL_OilDerrickTierConfig
{
	static float GetProductionRate(RL_EOilDerrickTier tier)
	{
		switch (tier)
		{
			case RL_EOilDerrickTier.LOW:
				return 15;
			
			case RL_EOilDerrickTier.MEDIUM:
				return 20;
			
			case RL_EOilDerrickTier.HIGH:
				return 23;
		}
		
		return 0;
	}

	static float GetMaxStorage(RL_EOilDerrickTier tier)
	{
		switch (tier)
		{
			case RL_EOilDerrickTier.LOW:
				return 40000;
			
			case RL_EOilDerrickTier.MEDIUM:
				return 80000;
			
			case RL_EOilDerrickTier.HIGH:
				return 80000;
		}
		
		return 0;
	}

	static string GetName(RL_EOilDerrickTier tier)
	{
		switch (tier)
		{
			case RL_EOilDerrickTier.LOW:
				return "Low";
			
			case RL_EOilDerrickTier.MEDIUM:
				return "Medium";
			
			case RL_EOilDerrickTier.HIGH:
				return "High";
		}
		
		return "Unknown";
	}
}
