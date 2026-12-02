//! One-press tripod height (controller friendly). The server sets the networked height signal and the
//! procedural animation telescopes the legs to it.
class RL_TripodPresetAction : ScriptedUserAction
{
	[Attribute("1.4", UIWidgets.EditBox, desc: "Saddle height this preset sets (m)")]
	protected float m_fPresetHeight;

	protected RL_TripodComponent m_Tripod;
	protected RL_PickupComponent m_Pickup;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Tripod = RL_TripodComponent.Cast(pOwnerEntity.FindComponent(RL_TripodComponent));
		m_Pickup = RL_PickupComponent.Cast(pOwnerEntity.FindComponent(RL_PickupComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		// The placement preview is a local copy of this prefab
		if (!m_Tripod || (m_Pickup && m_Pickup.IsBeingPlaced()))
			return false;

		// Hide the preset the tripod is already at
		return Math.AbsFloat(m_Tripod.GetHeight() - m_fPresetHeight) > 0.005;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !m_Tripod)
			return;

		m_Tripod.SetHeight(m_fPresetHeight);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
