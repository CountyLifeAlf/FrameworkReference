// Every tunable number for the DPW garbage, DPW fallen tree and delivery jobs.
// Turn-in pay per item lives on the NPC prefabs (RL_DpwTurnInComponent attributes).
class RL_JobTuning
{
	// Dev server only (RL_Utils.IsDevServer()): treat at least this many DPW as online, and roll the DPW jobs
	// DEV_KICKOFF_MS after boot instead of waiting for the first event roll. No effect on live servers.
	static const int DEV_SIM_DPW_ONLINE = 5;
	static const int DEV_KICKOFF_MS = 20000;

	// DPW garbage
	// Bags in the world = DPW online x GARBAGE_BAGS_PER_DPW, capped. Collected bags are replaced after the refill delay.
	static const int GARBAGE_MIN_DPW = 2;
	static const int GARBAGE_BAGS_PER_DPW = 4;
	static const int GARBAGE_MAX_ACTIVE_BAGS = 32;
	static const int GARBAGE_MAX_PER_BATCH = 8;
	static const int GARBAGE_REFILL_DELAY_MS = 90000;
	static const int GARBAGE_BAG_LIFETIME_S = 60 * 60;

	// DPW fallen tree: active trees = DPW online / TREE_DPW_PER_TREE (at least 1 once the minimum is met), capped.
	// 1-3 DPW = 1 tree, 4-5 = 2, 6+ = 3. An uncut tree holds its slot until TREE_LIFETIME_S runs out.
	static const int TREE_MIN_DPW = 1;
	static const int TREE_DPW_PER_TREE = 2;
	static const int TREE_MAX_ACTIVE = 3;
	static const int TREE_LIFETIME_S = 30 * 60;
	static const int TREE_CUT_MS = 8000;
	static const float TREE_CUT_MAX_DISTANCE = 4.0;
	static const float TREE_SPAWN_CLEAR_RADIUS = 6.0;
	static const int TREE_DEBRIS_LIFETIME_S = 30 * 60;	// dropped wood still on the ground after this is deleted

	// DPW shared
	static const float DPW_PICKUP_MAX_DISTANCE = 3.0;
	static const int DPW_TURNIN_COOLDOWN_S = 5;
	static const int DPW_TURNIN_XP_PER_ITEM = 10;
	static const int DPW_SWEEP_INTERVAL_MS = 30000;

	// Delivery
	static const int DELIVERY_BASE_PAY = 300;
	static const float DELIVERY_PAY_PER_METER = 0.5;
	static const int DELIVERY_MAX_PAY = 2500;
	// Rural stops: fewer than DELIVERY_RURAL_MIN_NEIGHBORS other stops within DELIVERY_RURAL_RADIUS. A trip with a
	// rural pickup or drop-off pays on the rural curve instead (most land near DELIVERY_RURAL_MAX_PAY).
	static const float DELIVERY_RURAL_RADIUS = 700;
	static const int DELIVERY_RURAL_MIN_NEIGHBORS = 3;
	static const int DELIVERY_RURAL_BASE_PAY = 3000;
	static const float DELIVERY_RURAL_PAY_PER_METER = 1.0;
	static const int DELIVERY_RURAL_MAX_PAY = 7500;
	static const float DELIVERY_MIN_ROUTE_DISTANCE = 300;
	static const float DELIVERY_MIN_SPEED_MPS = 45;
	static const int DELIVERY_COOLDOWN_S = 120;
	static const int DELIVERY_TIMEOUT_S = 30 * 60;
	static const float DELIVERY_NPC_MAX_DISTANCE = 4.0;
	static const float DELIVERY_VEHICLE_RADIUS = 30;	// package goes into / comes out of a vehicle this close to the NPC
	static const int DELIVERY_XP = 50;
}
