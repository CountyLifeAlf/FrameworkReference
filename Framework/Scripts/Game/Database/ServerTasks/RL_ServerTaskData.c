class RL_ServerTaskData : JsonApiStruct {
	protected int id = 0;
	protected int task_type;
	protected string target;
	protected string content = "";

	RL_SERVER_TASK GetType() {
		return task_type;
	}

	string GetTarget() {
		if (!target) return string.Empty;
		return target;
	}

	string GetContent() { return content; }

	void RL_ServerTaskData() {
		RegV("id");
		RegV("task_type");
		RegV("target");
		RegV("content");
	}
}

enum RL_SERVER_TASK {
	JOIN_DISCORD,			// 0
	SERVER_MESSAGE,			// 1
	HOUSE_NEWOWNER,			// 2
	MAJORTIMER_SET,			// 3
	JAILTIME_UPDATE,		// 4
	ALERT_LEVEL,			// 5
	GANG_MESSAGE,			// 6
	FACTION_MESSAGE,		// 7
	RESTRAIN_PLAYER,		// 8
	REVIVE_PLAYER,			// 9
	BURNSTATE_PARENT,		// 10
	LIGHTNING_LOCATION,		// 11
	GIVEKEYS_VEHICLE,		// 12
	REFRESH_MONEY,			// 13
	FACTION_UPDATE,			// 14
	UNSTICK_PLAYER,			// 15
	KICK_PLAYER,			// 16
	REVIVE_ALL,				// 17
	RESTART,				// 18
	RESTART_LOCKED,			// 19
	RESTART_CRASHED,		// 20
	EVENT_CHEMLEAK,			// 21
	EVENT_CHEMTRUCK,		// 22
	EVENT_HELICRASH,		// 23
	EVENT_CARTELSHIPMENT,	// 24
	EVENT_HELIDROP,			// 25
	RONA_INFECT,			// 26
	RONA_DISINFECT,			// 27
	RONA_DISINFECT_ALL,		// 28
	REPAIRVEHICLE_PARENT,	// 29
	EVENT_RANDOMFIRE,		// 30
	PLAYER_MESSAGE,			// 31
	NONE = 999999
}
