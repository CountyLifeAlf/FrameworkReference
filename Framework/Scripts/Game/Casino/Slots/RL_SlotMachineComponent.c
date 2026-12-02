class RL_SlotMachineComponentClass : ScriptComponentClass
{
}

// Per-machine bet settings. Override them on the machine instance in the world to run machines at different stakes.
// Read by the client UI for the bet buttons and by the server to validate every spin.
class RL_SlotMachineComponent : ScriptComponent
{
	[Attribute(defvalue: "50", uiwidget: UIWidgets.EditBox, desc: "Lowest bet this machine accepts.", params: "1 10000000 1", category: "Slots")]
	protected int m_iMinBet;

	[Attribute(defvalue: "1000", uiwidget: UIWidgets.EditBox, desc: "Highest bet this machine accepts.", params: "1 10000000 1", category: "Slots")]
	protected int m_iMaxBet;

	[Attribute(defvalue: "50", uiwidget: UIWidgets.EditBox, desc: "How much the bet changes per click of the bet buttons.", params: "1 10000000 1", category: "Slots")]
	protected int m_iBetIncrement;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (m_iMinBet < 1) m_iMinBet = 1;
		if (m_iMaxBet < m_iMinBet) m_iMaxBet = m_iMinBet;
		if (m_iBetIncrement < 1) m_iBetIncrement = 1;
	}

	int GetMinBet()
	{
		return m_iMinBet;
	}

	int GetMaxBet()
	{
		return m_iMaxBet;
	}

	int GetBetIncrement()
	{
		return m_iBetIncrement;
	}

	bool IsValidBet(int bet)
	{
		return bet >= m_iMinBet && bet <= m_iMaxBet;
	}
}
