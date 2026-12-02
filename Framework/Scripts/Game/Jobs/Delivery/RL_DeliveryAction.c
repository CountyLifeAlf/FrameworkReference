enum RL_EDeliveryActionMode
{
	START,
	CANCEL,
	COLLECT,
	DELIVER,
	AUTO	// shop NPCs: collect or deliver, whichever your job needs here
}

// Client-side copy of the local player's delivery target, set by the owner RPC that also draws the waypoint.
// Only used to keep the shop prompt hidden unless this NPC is your current target; the server re-checks everything.
class RL_DeliveryClient
{
	static int s_iStage;		// 0 none, 1 going to pickup, 2 carrying to drop-off
	static vector s_vTarget;
	static int s_iOwnerToken;	// token of the local character instance that set it (0 none)
	static int s_iLastToken;

	static bool IsTarget(vector position)
	{
		return s_iStage > 0 && vector.DistanceSqXZ(position, s_vTarget) < 25;
	}
}

// One action class for every delivery NPC; the mode is set per action on the prefab.
class RL_DeliveryAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, "What this action does", enums: ParamEnumArray.FromEnum(RL_EDeliveryActionMode))]
	protected RL_EDeliveryActionMode m_eMode;

	protected RL_DeliveryPointComponent m_Point;
	protected string m_sName;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Point = RL_DeliveryPointComponent.Cast(pOwnerEntity.FindComponent(RL_DeliveryPointComponent));
		switch (m_eMode)
		{
			case RL_EDeliveryActionMode.START: m_sName = "Start delivery job"; break;
			case RL_EDeliveryActionMode.CANCEL: m_sName = "Cancel delivery job"; break;
			case RL_EDeliveryActionMode.COLLECT: m_sName = "Collect package"; break;
			case RL_EDeliveryActionMode.DELIVER: m_sName = "Deliver package"; break;
		}
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Delivery action", pUserEntity);
		if (!Replication.IsServer() || !m_Point) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		RL_DeliveryJobManager manager = RL_DeliveryJobManager.GetInstance();
		switch (m_eMode)
		{
			case RL_EDeliveryActionMode.START: manager.Start(character, m_Point); break;
			case RL_EDeliveryActionMode.CANCEL: manager.Cancel(character, m_Point); break;
			case RL_EDeliveryActionMode.COLLECT: manager.Collect(character, m_Point); break;
			case RL_EDeliveryActionMode.DELIVER: manager.Deliver(character, m_Point); break;
			case RL_EDeliveryActionMode.AUTO: manager.Interact(character, m_Point); break;
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_eMode != RL_EDeliveryActionMode.AUTO)
		{
			outName = m_sName;
			return true;
		}
		if (RL_DeliveryClient.s_iStage == 2) outName = "Deliver package";
		else outName = "Collect delivery package";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Point || !m_Point.IsDeliveryActive()) return false;
		if (m_eMode == RL_EDeliveryActionMode.AUTO) return RL_DeliveryClient.IsTarget(GetOwner().GetOrigin());
		return true;
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return false; }
}
