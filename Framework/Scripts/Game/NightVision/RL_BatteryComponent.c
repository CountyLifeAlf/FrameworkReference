[ComponentEditorProps(category: "Narcos/NightVision", description: "Charge carried by a battery item")]
class RL_BatteryComponentClass : ScriptComponentClass
{
}

//! Charge carried by a battery item (the 9V). The server stores the charge (saved with the battery) and
//! replicates the whole percent, which the inventory tooltip shows. Goggles drain it on the wearer's machine,
//! which reports it every 10 % (RL_NightVisionComponent). There is deliberately no HUD for it.
class RL_BatteryComponent : ScriptComponent
{
	[RplProp()]
	protected int m_iChargePercent = 100;

	//! Server only, 0..1
	protected float m_fCharge = 1;

	//------------------------------------------------------------------------------------------------
	//! Server: exact charge 0..1
	float GetCharge() { return m_fCharge; }

	//------------------------------------------------------------------------------------------------
	//! Any machine: replicated charge rounded up to a whole percent
	int GetChargePercent() { return m_iChargePercent; }

	//------------------------------------------------------------------------------------------------
	bool HasCharge()
	{
		if (Replication.IsServer())
			return m_fCharge > 0;

		return m_iChargePercent > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server / persistence load / the wearer's charge report
	void SetCharge(float charge)
	{
		m_fCharge = Math.Clamp(charge, 0, 1);
		int percent = ChargeToPercent(m_fCharge);
		if (percent == m_iChargePercent)
			return;

		m_iChargePercent = percent;
		Replication.BumpMe();

		// goggles holding this battery pass the new percent on to the wearer and the tooltip
		IEntity holder = GetOwner().GetParent();
		if (!holder)
			return;

		RL_NightVisionComponent nightVision = RL_NightVisionComponent.Cast(holder.FindComponent(RL_NightVisionComponent));
		if (nightVision)
			nightVision.OnBatteryChanged_S();
	}

	//------------------------------------------------------------------------------------------------
	//! Whole percent, rounded up so a battery reads 0% only when it is really empty. The small margin keeps float
	//! error (0.07 * 100 = 7.0000001) from rounding up a whole step.
	static int ChargeToPercent(float charge)
	{
		return Math.Ceil(charge * 100 - 0.001);
	}

	//------------------------------------------------------------------------------------------------
	static RL_BatteryComponent FromEntity(IEntity entity)
	{
		if (!entity)
			return null;

		return RL_BatteryComponent.Cast(entity.FindComponent(RL_BatteryComponent));
	}
}
