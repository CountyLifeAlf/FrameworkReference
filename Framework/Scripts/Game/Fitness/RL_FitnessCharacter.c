modded class SCR_ChimeraCharacter {
	protected static const int WORKOUT_FITNESS_XP = 30, WORKOUT_CHARACTER_XP = 2, WORKOUT_COOLDOWN = 4;
	protected static const float WORKOUT_FOOD_DRAIN = 0.0004, WORKOUT_THIRST_DRAIN = 0.0008, WORKOUT_MAX_DISTANCE = 4.0;

	// About one workout every 4.3 s for a full hour: 33,600 Fitness XP for a cop with max FITNESS + PATROL_READY,
	// the most an honest player can earn in an hour. Caps AFK bots that skip the minigame.
	protected static const int WORKOUT_HOURLY_CAP = 840, WORKOUT_CAP_WINDOW = 3600;

	protected int m_iLastWorkoutTime = 0;
	protected int m_iWorkoutWindowStart = 0;
	protected int m_iWorkoutWindowCount = 0;

	void WorkoutSkillCheckSuccess(RplId ownerRplId) {
		Rpc(RpcAsk_WorkoutSkillCheckSuccess, ownerRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_WorkoutSkillCheckSuccess(RplId ownerRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_WorkoutSkillCheckSuccess", this);
		if (IsDeleted()) return;

		int now = System.GetUnixTime();
		if (now - m_iLastWorkoutTime < WORKOUT_COOLDOWN) return;
		m_iLastWorkoutTime = now;

		IEntity ownerEntity = EPF_NetworkUtils.FindEntityByRplId(ownerRplId);
		if (!ownerEntity) return;

		RL_FitnessObjectComponent fitnessObject = RL_Comp<RL_FitnessObjectComponent>.Find(ownerEntity);
		if (!fitnessObject) return;

		if (vector.Distance(GetOrigin(), ownerEntity.GetOrigin()) > WORKOUT_MAX_DISTANCE) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(this);
		if (!userCharacter) return;

		if (now - m_iWorkoutWindowStart >= WORKOUT_CAP_WINDOW) {
			m_iWorkoutWindowStart = now;
			m_iWorkoutWindowCount = 0;
		}

		if (m_iWorkoutWindowCount >= WORKOUT_HOURLY_CAP) {
			int minutesLeft = (WORKOUT_CAP_WINDOW - (now - m_iWorkoutWindowStart)) / 60 + 1;
			Notify("You're worn out. Rest " + minutesLeft + " min before training again.", "FITNESS", 5, RL_NotificationType.ERROR);
			return;
		}
		m_iWorkoutWindowCount++;

		int fitnessXp = WORKOUT_FITNESS_XP;
		fitnessXp = Math.Round(fitnessXp * RL_PerksUtils.GetBonusMultiplier(userCharacter, "FITNESS", {0.10, 0.20}));
		if (userCharacter.IsPolice()) fitnessXp = Math.Round(fitnessXp * RL_PerksUtils.GetBonusMultiplier(userCharacter, "PATROL_READY", {0.10}));

		userCharacter.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.FITNESS, fitnessXp, WORKOUT_CHARACTER_XP);
		userCharacter.Notify(string.Format("Workout complete +%1 Fitness XP", fitnessXp), "FITNESS");

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(userCharacter);
		if (metabolism) {
			metabolism.SetFoodLevel(metabolism.GetFoodLevel() - WORKOUT_FOOD_DRAIN);
			metabolism.SetThirstLevel(metabolism.GetThirstLevel() - WORKOUT_THIRST_DRAIN);
		}
	}
}
