[ComponentEditorProps(category: "NarcosLife/Police", description: "Marks a computer as a police fingerprint terminal")]
class RL_FingerprintTerminalComponentClass : ScriptComponentClass {}

//! The "tag" on a computer prefab (Prefabs/Props/Services/Sheriff/FingerprintTerminal.et). Police can
//! fingerprint a handcuffed suspect when both stand within RANGE of one (RL_FingerprintAction).
//! Terminals register themselves so prompt checks loop this list instead of querying the world.
class RL_FingerprintTerminalComponent : ScriptComponent
{
	static const float RANGE = 5.0;

	// Every terminal in this world (server, and clients once streamed in)
	protected static ref array<RL_FingerprintTerminalComponent> s_aLive = {};

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_aLive.Insert(this);
	}

	override void OnDelete(IEntity owner)
	{
		s_aLive.RemoveItem(this);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	static bool AnyLive()
	{
		return !s_aLive.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! True when one terminal is within RANGE of both positions (origin distance, not bounds)
	static bool IsNearTerminal(vector a, vector b)
	{
		float rangeSq = RANGE * RANGE;
		foreach (RL_FingerprintTerminalComponent terminal : s_aLive)
		{
			if (!terminal) continue;
			IEntity owner = terminal.GetOwner();
			if (!owner || owner.IsDeleted()) continue;
			vector origin = owner.GetOrigin();
			if (vector.DistanceSq(origin, a) <= rangeSq && vector.DistanceSq(origin, b) <= rangeSq) return true;
		}
		return false;
	}
}
