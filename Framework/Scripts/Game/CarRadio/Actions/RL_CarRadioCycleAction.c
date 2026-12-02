[BaseContainerProps()]
class RL_CarRadioCycleAction : ScriptedUserAction
{
	[Attribute("1", UIWidgets.EditBox, "Station step")]
	int m_iStep;

	protected RL_CarRadioComponent m_Receiver;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Receiver = RL_Comp<RL_CarRadioComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Receiver) return;

		int step = 1;
		if (m_iStep < 0) step = -1;
		m_Receiver.CycleStation(step);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return m_Receiver != null && m_Receiver.IsTuned();
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_Receiver != null && m_Receiver.IsTuned();
	}

	override bool GetActionNameScript(out string outName)
	{
		int step = 1;
		if (m_iStep < 0)
			step = -1;

		string prefix;
		if (step < 0)
			prefix = "Prev";
		else
			prefix = "Next";

		if (m_Receiver)
		{
			int targetIdx = m_Receiver.GetCycledStationIndex(step);
			if (targetIdx >= 0)
			{
				string label = m_Receiver.GetStationLabel(targetIdx);
				if (label != string.Empty)
				{
					outName = prefix + " (" + label + ")";
					return true;
				}
			}
		}

		if (step < 0)
			outName = "Previous Station";
		else
			outName = "Next Station";
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
