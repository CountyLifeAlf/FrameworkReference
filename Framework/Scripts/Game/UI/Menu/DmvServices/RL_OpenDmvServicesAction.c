//! DMV clerk: opens DMV Services (RL_DmvServicesMenu): license plates and ticket payments in one window.
//! Replaces the separate "Manage License Plates" and "Pay Tickets" actions. Local only: the menu asks the server for
//! everything it shows, and the server checks every request again, including that the player is at a clerk
//! (IsAtClerk).
class RL_OpenDmvServicesAction : ScriptedUserAction
{
	//! Interaction distance to the clerk NPC plus tolerance for movement and replication delay.
	static const float CLERK_REACH = 8.0;

	//------------------------------------------------------------------------------------------------
	//! Server: the character stands within reach of a DMV clerk (an entity carrying this action).
	static bool IsAtClerk(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted()) return false;
		RL_DmvClerkQuery query = new RL_DmvClerkQuery(character.GetOrigin());
		return query.Run();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.GetCharacterId().IsEmpty()) return;

		RL_Utils.LogPerformAction("Open DMV Services", pUserEntity);
		GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_DmvServicesMenu);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Plates and Tickets";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && !character.IsDeleted() && !character.GetCharacterId().IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//! One sphere query for a DMV clerk near a position (RL_OpenDmvServicesAction.IsAtClerk). Runs per DMV request, which
//! the request locks and rate limits already throttle, never per frame.
sealed class RL_DmvClerkQuery
{
	protected vector m_vOrigin;
	protected bool m_bFound;

	//------------------------------------------------------------------------------------------------
	void RL_DmvClerkQuery(vector origin)
	{
		m_vOrigin = origin;
	}

	//------------------------------------------------------------------------------------------------
	bool Run()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return false;
		world.QueryEntitiesBySphere(m_vOrigin, RL_OpenDmvServicesAction.CLERK_REACH, OnEntityFound);
		return m_bFound;
	}

	//------------------------------------------------------------------------------------------------
	// Returns false to stop the query once a clerk is found.
	protected bool OnEntityFound(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return true;

		BaseActionsManagerComponent actionsManager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (!actionsManager) return true;

		array<BaseUserAction> actions = {};
		actionsManager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			if (!RL_OpenDmvServicesAction.Cast(action)) continue;
			m_bFound = true;
			return false;
		}
		return true;
	}
}
