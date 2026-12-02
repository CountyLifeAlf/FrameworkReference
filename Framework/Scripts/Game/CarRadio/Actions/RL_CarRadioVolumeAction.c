[BaseContainerProps()]
class RL_CarRadioVolumeAction : ScriptedUserAction
{
	[Attribute("1", UIWidgets.EditBox, "Direction")]
	int m_iDirection;

	protected RL_CarRadioComponent m_Receiver;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Receiver = RL_Comp<RL_CarRadioComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Receiver) return;

		int dir = 0;
		if (m_iDirection > 0) dir = 1;
		else if (m_iDirection < 0) dir = -1;
		if (dir == 0) return;

		m_Receiver.NudgeVolume(dir);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return IsActionAvailable();
	}

	override bool CanBeShownScript(IEntity user)
	{
		return IsActionAvailable();
	}

	override bool GetActionNameScript(out string outName)
	{
		float volPct = 0;
		if (m_Receiver) volPct = Math.Round(m_Receiver.GetVolumePercent());

		string label;
		if (m_iDirection > 0)
			label = "Volume Up";
		else
			label = "Volume Down";

		outName = label + " - " + volPct.ToString() + "%";
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}

	protected bool IsActionAvailable()
	{
		if (!m_Receiver || !m_Receiver.IsTuned())
			return false;

		if (m_iDirection > 0)
			return !m_Receiver.IsVolumeAtMax();
		if (m_iDirection < 0)
			return !m_Receiver.IsVolumeAtMin();
		return false;
	}
}
