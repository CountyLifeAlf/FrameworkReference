[ComponentEditorProps(category: "RL/Casings", description: "Bullet casing")]
class RL_BulletCasingComponentClass : ScriptComponentClass {}

class RL_BulletCasingComponent : ScriptComponent
{
	[RplProp()]
	protected int m_iCalibreType;

	[RplProp()]
	protected int m_iShotCount;

	[RplProp()]
	protected int m_iTimestamp;

	int GetCalibreType()
	{
		return m_iCalibreType;
	}

	int GetShotCount()
	{
		return m_iShotCount;
	}

	int GetTimestamp()
	{
		return m_iTimestamp;
	}

	void Setup(int calibreType, int shotCount)
	{
		if (!Replication.IsServer()) return;

		m_iCalibreType = calibreType;
		m_iShotCount = shotCount;
		m_iTimestamp = System.GetUnixTime();
		Replication.BumpMe();
	}
}
