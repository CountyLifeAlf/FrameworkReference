[BaseContainerProps()]
class RL_CarRadioPowerAction : ScriptedUserAction
{
	protected RL_CarRadioComponent m_Receiver;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Receiver = RL_Comp<RL_CarRadioComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Receiver)
			return;

		if (m_Receiver.IsTuned())
			m_Receiver.PowerOff();
		else
			m_Receiver.CycleStation(1);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return m_Receiver != null;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_Receiver != null;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_Receiver && m_Receiver.IsTuned())
			outName = "Power Off";
		else
			outName = "Power On";
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
