[EntityEditorProps()]
class RL_JailReleasePointClass : SCR_PositionClass
{
}

class RL_JailReleasePoint : SCR_Position
{

	protected static ref array<RL_JailReleasePoint> s_aSpawnPoints = {};

	static RL_JailReleasePoint GetRandomSpawnPoint()
	{
		if (!s_aSpawnPoints || s_aSpawnPoints.IsEmpty()) 
			return null;
		
		return s_aSpawnPoints.GetRandomElement();
	}
	
	static array<RL_JailReleasePoint> GetSpawnPoints()
	{
		return s_aSpawnPoints;
	}

	#ifdef WORKBENCH
	override void SetColorAndText()
	{
		m_sText = "Jail Spawn";
		m_iColor = Color.ORANGE;
	}
	#endif

	void RL_JailReleasePoint(IEntitySource src, IEntity parent)
	{
		SetFlags(EntityFlags.STATIC, true);

		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		if (RL_Utils.IsDedicatedServer()) {
			float currentTime = world.GetWorldTime();
			if (currentTime > 1000) {
				Print("[RL_JailReleasePoint] SUS SPAWN " + this);
				return;
			}
		}

		if (GetGame().InPlayMode() && s_aSpawnPoints) 
			s_aSpawnPoints.Insert(this);
	}

	void ~RL_JailReleasePoint()
	{
		if (RL_Utils.IsDedicatedServer()) Print("[RL_JailReleasePoint] Deleted");
		if (s_aSpawnPoints) 
			s_aSpawnPoints.RemoveItem(this);
	}
}