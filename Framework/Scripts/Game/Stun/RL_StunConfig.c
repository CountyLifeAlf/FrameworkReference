class RL_StunConfig
{
	static float GetStunDamage(RL_StunType type)
	{
		switch (type)
		{
			case RL_StunType.BEANBAG:
				return 99;
			
			case RL_StunType.TASER:
				return 100;
			
			case RL_StunType.TRAINING_ROUND:
				return 25;
			
			case RL_StunType.MELEE_LIGHT:
				return 25;
			
			case RL_StunType.MELEE_HEAVY:
				return 50;
			
			case RL_StunType.MELEE_KNOCKOUT:
				return 125;
		}
		
		return 0;
	}

	static float GetStunDuration(RL_StunType type)
	{
		switch (type)
		{
			case RL_StunType.BEANBAG:
				return 35;
			
			case RL_StunType.TASER:
				return 15;
			
			case RL_StunType.TRAINING_ROUND:
				return 10;
			
			case RL_StunType.MELEE_LIGHT:
				return 30;
			
			case RL_StunType.MELEE_HEAVY:
				return 60;
			
			case RL_StunType.MELEE_KNOCKOUT:
				return 60;
		}
		
		return 30;
	}
}