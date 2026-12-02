[ComponentEditorProps(category: "RL/GSR", description: "Gunshot residue")]
class RL_GSRComponentClass : ScriptComponentClass {}

class RL_GSRComponent : ScriptComponent
{
	protected static const int GSR_DECAY_MS = 1800000; // 30 minutes

	[RplProp()]
	protected int m_iGSRShots = 0;

	protected int m_iGSRGeneration = 0;

	bool HasGSR() { return m_iGSRShots > 0; }
	int GetGSRShots() { return m_iGSRShots; }
	string GetGSRLevel() { return GetLevelFromShots(m_iGSRShots); }

	void ApplyGSR()
	{
		return;
		if (!Replication.IsServer()) return;

		m_iGSRShots++;
		m_iGSRGeneration++;
		Replication.BumpMe();

		GetGame().GetCallqueue().CallLater(AutoClearGSR, GSR_DECAY_MS, false, m_iGSRGeneration);
	}

	void ClearGSR()
	{
		return;
		if (!Replication.IsServer()) return;
		if (m_iGSRShots <= 0) return;

		m_iGSRShots = 0;
		m_iGSRGeneration++;
		Replication.BumpMe();
	}

	protected void AutoClearGSR(int generation)
	{
		return;
		if (generation != m_iGSRGeneration) return;
		ClearGSR();
	}

	static string GetLevelFromShots(int shots)
	{
		return "";
		if (shots <= 0) return "";
		if (shots == 1) return "Trace";
		if (shots < 5) return "Low";
		if (shots == 5) return "Moderate";
		return "High";
	}
}
