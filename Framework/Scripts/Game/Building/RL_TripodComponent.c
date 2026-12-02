[EntityEditorProps(category: "NarcosLife/Building", description: "Shooting tripod: owns the networked signals its procedural animation reads")]
class RL_TripodComponentClass : ScriptComponentClass
{
}

//! The tripod's telescoping, leg splay and unfolding are done by its procedural animation (.siga/.pap),
//! which reads two signals. This component only registers them on the authority as networked signals,
//! so proxies and late joiners get the current height, and starts the unfold when the tripod is placed.
class RL_TripodComponent : ScriptComponent
{
	// Signal names are returned from functions: string constants count against the Game module's static initializer cap
	static string GetHeightSignalName() { return "TripodHeight"; }
	static string GetDeploySignalName() { return "TripodDeploy"; }

	//! Saddle-top height range the animation covers (m)
	static const float HEIGHT_MIN = 0.63;
	static const float HEIGHT_MAX = 1.98;

	protected static const float SIGNAL_BLEND_SPEED = 4.0;
	protected static const int DEPLOY_DELAY_MS = 150;

	[Attribute("1.4", UIWidgets.Slider, desc: "Saddle height when placed (m)", params: "0.63 1.98 0.01")]
	protected float m_fDefaultHeight;

	protected SignalsManagerComponent m_SignalsManager;
	protected int m_iHeightSignal = -1;
	protected int m_iDeploySignal = -1;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		m_SignalsManager = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		if (!m_SignalsManager)
			return;

		// Proxies receive both signals from the authority. The local placement preview is its own authority.
		RplComponent rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
		if (rpl && rpl.IsProxy())
			return;

		m_iHeightSignal = m_SignalsManager.AddOrFindMPSignal(GetHeightSignalName(), 0, SIGNAL_BLEND_SPEED, m_fDefaultHeight);
		m_iDeploySignal = m_SignalsManager.AddOrFindMPSignal(GetDeploySignalName(), 0, SIGNAL_BLEND_SPEED, 0);
		GetGame().GetCallqueue().CallLater(Deploy, DEPLOY_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	//! Current saddle height (m), as replicated to this machine
	float GetHeight()
	{
		if (!m_SignalsManager)
			return 0;

		if (m_iHeightSignal == -1)
			m_iHeightSignal = m_SignalsManager.FindSignal(GetHeightSignalName());

		return m_SignalsManager.GetSignalValue(m_iHeightSignal);
	}

	//------------------------------------------------------------------------------------------------
	//! Server only: set the saddle height; the networked signal carries it to every client
	void SetHeight(float height)
	{
		if (!Replication.IsServer() || !m_SignalsManager || m_iHeightSignal == -1)
			return;

		m_SignalsManager.SetSignalValue(m_iHeightSignal, Math.Clamp(height, HEIGHT_MIN, HEIGHT_MAX));
	}

	//------------------------------------------------------------------------------------------------
	protected void Deploy()
	{
		if (m_SignalsManager && m_iDeploySignal != -1)
			m_SignalsManager.SetSignalValue(m_iDeploySignal, 1);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Deploy);
		super.OnDelete(owner);
	}
}
