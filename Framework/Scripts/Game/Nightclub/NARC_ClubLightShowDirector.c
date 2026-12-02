//------------------------------------------------------------------------------------------------
//! Optional shared clock for a room full of NARC_ClubLight_* fixtures. Give several fixtures'
//! NARC_ClubLightColorCycleComponent / NARC_ClubLightSweepComponent the same Sync Group name (e.g.
//! "MainFloor") and they all read the same elapsed time instead of each running its own local
//! clock - so a Palette crossfade or a Pendulum sweep stays choreographed across the whole bank of
//! fixtures instead of drifting apart.
//!
//! This is a plain static utility, not an entity or a placed prefab - nothing needs to reference it
//! directly, and nothing needs to exist in the world for fixtures with no Sync Group set to work
//! exactly as before. Mirrors ARGH_StaticEffectManager's "static call, no instance" shape.
//!
//! WHY "FIRST CALLER PER TICK WINS" INSTEAD OF EACH FIXTURE ADDING ITS OWN timeSlice. Every fixture
//! in a group calls TickGroup() from its own EOnFrame with that frame's timeSlice. If every caller
//! added its own timeSlice the group clock would run N times too fast for N synced fixtures. Instead
//! only the first call observed at a given System.GetTickCount() millisecond actually advances the
//! stored clock; every other fixture calling within that same engine frame reads the value already
//! advanced by whichever fixture happened to run first. Order between fixtures is otherwise
//! unspecified and does not matter - they all see the same number by the time their frame runs.
class NARC_ClubLightShowDirector
{
	protected static ref map<string, float> s_mGroupElapsed;
	protected static ref map<string, int> s_mGroupLastTickMs;

	//------------------------------------------------------------------------------------------------
	//! Advances (at most once per engine tick) and returns the shared elapsed seconds for a sync
	//! group. Call this every frame from any fixture that wants to read or drive the group clock -
	//! there is no separate "register" step.
	static float TickGroup(string group, float timeSlice)
	{
		if (group == string.Empty)
			return 0;

		if (!s_mGroupElapsed)
		{
			s_mGroupElapsed = new map<string, float>();
			s_mGroupLastTickMs = new map<string, int>();
		}

		int nowMs = System.GetTickCount();
		float elapsed;
		int lastMs;

		if (!s_mGroupElapsed.Find(group, elapsed))
		{
			elapsed = 0;
			s_mGroupElapsed.Insert(group, elapsed);
			s_mGroupLastTickMs.Insert(group, nowMs);
			return elapsed;
		}

		s_mGroupLastTickMs.Find(group, lastMs);
		if (nowMs != lastMs)
		{
			elapsed += timeSlice;
			s_mGroupElapsed.Set(group, elapsed);
			s_mGroupLastTickMs.Set(group, nowMs);
		}

		return elapsed;
	}
}
