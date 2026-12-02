[EntityEditorProps()]
class RL_TractorBeamSpawnPointClass : SCR_PositionClass { }

class RL_TractorBeamSpawnPoint : SCR_Position {
	protected static ref array<RL_TractorBeamSpawnPoint> s_aSpawnPoints = {};

	static RL_TractorBeamSpawnPoint GetRandomSpawnPoint() {
		if (!s_aSpawnPoints || s_aSpawnPoints.IsEmpty()) return null;
		return s_aSpawnPoints.GetRandomElement();
	}

	static array<RL_TractorBeamSpawnPoint> GetSpawnPoints() { return s_aSpawnPoints; }

	#ifdef WORKBENCH
	override void SetColorAndText() {
		m_sText = "Alien Probe Spawn";
		m_iColor = Color.GREEN;
	}
	#endif

	void RL_TractorBeamSpawnPoint(IEntitySource src, IEntity parent) {
		SetFlags(EntityFlags.STATIC, true);
		if (!Replication.IsServer()) return;
		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[RL_TractorBeamSpawnPoint] SUS SPAWN " + this);
			return;
		}

		if (GetGame().InPlayMode() && s_aSpawnPoints) s_aSpawnPoints.Insert(this);
	}

	void ~RL_TractorBeamSpawnPoint() {
		//Print("[RL_TractorBeamSpawnPoint] Deleted");
		if (s_aSpawnPoints) s_aSpawnPoints.RemoveItem(this);
	}
}
