enum RL_HeistItemState
{
	IDLE,           // Not in use
	IN_PROGRESS,    // Operation is running
	PAUSED,         // Operation paused
	COMPLETED,      // Operation finished successfully
	FAILED          // Operation failed
}

enum RL_HeistItemType
{
	NONE,
	DRILL,
	HACKER
}

enum RL_MinigameType
{
	SPIN_TO_STOP,
	TEMPERATURE_BALANCE,
	TIMING_BAR,
	BINARY_BRIDGE
}