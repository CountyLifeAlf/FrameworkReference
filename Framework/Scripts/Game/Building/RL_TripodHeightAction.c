//! "Adjust height" on a placed tripod. Vanilla manual signal adjustment (hold the action, scroll or D-pad),
//! with the current saddle height shown in the prompt.
class RL_TripodHeightAction : SCR_AdjustSignalAction
{
	protected RL_PickupComponent m_Pickup;
	protected int m_iShownCm = -1;
	protected string m_sShownName;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Pickup = RL_PickupComponent.Cast(pOwnerEntity.FindComponent(RL_PickupComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void OnActionStart(IEntity pUserEntity)
	{
		// Init ran before the networked height reached this client (it read 0 and clamped to the minimum),
		// so start every adjustment from the tripod's live height
		m_fTargetValue = Math.Clamp(SCR_GetCurrentValue(), SCR_GetMinimumValue(), SCR_GetMaximumValue());
		super.OnActionStart(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! Vanilla applies the sender's value to the signal unchecked. A real client always sends a value inside
	//! the range (HandleAction clamps it), so anything else is dropped. NaN fails both comparisons.
	override protected bool OnLoadActionData(ScriptBitReader reader)
	{
		float targetValue;
		reader.ReadFloat(targetValue);

		if (m_bIsAdjustedByPlayer)
			return true;

		if (!(targetValue >= SCR_GetMinimumValue() && targetValue <= SCR_GetMaximumValue()))
			return true;

		m_fTargetValue = targetValue;
		SetSignalValue(m_fTargetValue);
		PlayMovementAndStopSound(Math.InverseLerp(SCR_GetMinimumValue(), SCR_GetMaximumValue(), m_fTargetValue));

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		// The placement preview is a local copy of this prefab
		if (m_Pickup && m_Pickup.IsBeingPlaced())
			return false;

		return super.CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		int cm = Math.Round(SCR_GetCurrentValue() * 100);
		if (cm != m_iShownCm)
		{
			m_iShownCm = cm;
			UIInfo info = GetUIInfo();
			string name;
			if (info)
				name = info.GetName();

			m_sShownName = name + " (" + (cm * 0.01).ToString(-1, 2) + " m)";
		}

		outName = m_sShownName;
		return true;
	}
}
