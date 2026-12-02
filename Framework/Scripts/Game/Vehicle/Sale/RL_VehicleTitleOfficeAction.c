//! Title office on the courthouse clerk NPC. On-duty Government employees open it to see the vehicles listed
//! for sale in the lot and the listed houses of the people at the counter (RL_HouseSaleManager), and send an offer
//! to someone at the counter. The lot is a circle around this NPC, set per instance. The server finds the office
//! itself (FindOffice); the client never names it.
class RL_VehicleTitleOfficeAction : ScriptedUserAction
{
	[Attribute("0 0 0", UIWidgets.Coords, "Centre of the sale lot, relative to this NPC")]
	protected vector m_vLotOffset;

	[Attribute("60", UIWidgets.Slider, "Radius of the sale lot in metres", "5 200 1")]
	protected float m_fLotRadius;

	//------------------------------------------------------------------------------------------------
	vector GetLotCenter()
	{
		IEntity owner = GetOwner();
		if (!owner) return vector.Zero;

		vector mat[4];
		owner.GetWorldTransform(mat);
		return mat[3] + mat[0] * m_vLotOffset[0] + mat[1] * m_vLotOffset[1] + mat[2] * m_vLotOffset[2];
	}

	float GetLotRadius() { return m_fLotRadius; }

	//------------------------------------------------------------------------------------------------
	bool IsInLot(IEntity vehicle)
	{
		if (!vehicle) return false;
		return vector.DistanceXZ(vehicle.GetOrigin(), GetLotCenter()) <= m_fLotRadius;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the title office the character is standing at, or false.
	static bool FindOffice(SCR_ChimeraCharacter character, out IEntity officeEntity, out RL_VehicleTitleOfficeAction office)
	{
		officeEntity = null;
		office = null;
		if (!character || character.IsDeleted()) return false;

		RL_VehicleTitleOfficeQuery query = new RL_VehicleTitleOfficeQuery(character.GetOrigin(), RL_VehicleSaleRules.CLERK_REACH);
		if (!query.Run()) return false;

		officeEntity = query.m_FoundEntity;
		office = query.m_FoundAction;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a result or refusal for the clerk (SCR_ChimeraCharacter.SendTitleOfficeNotice). The house sale code
	//! (Property/Sale) compiles before the vehicle sale layer, so it reaches the notice through this static.
	static void NotifyClerk(SCR_ChimeraCharacter clerk, bool ok, string title, string message)
	{
		if (clerk && !clerk.IsDeleted()) clerk.SendTitleOfficeNotice(ok, title, message);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open title office", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character != RL_Utils.GetLocalCharacter()) return;

		character.RequestTitleOffice();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Title office";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && character.IsGovernment();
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

//! Finds the nearest title office action whose NPC (or one of its action contexts) is within reach.
sealed class RL_VehicleTitleOfficeQuery
{
	protected vector m_vOrigin;
	protected float m_fReachSq;

	IEntity m_FoundEntity;
	RL_VehicleTitleOfficeAction m_FoundAction;

	void RL_VehicleTitleOfficeQuery(vector origin, float reach)
	{
		m_vOrigin = origin;
		m_fReachSq = reach * reach;
	}

	bool Run()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return false;
		world.QueryEntitiesBySphere(m_vOrigin, Math.Sqrt(m_fReachSq) + 4, OnEntityFound);
		return m_FoundAction != null;
	}

	// Returns false to stop the query once an office is found.
	protected bool OnEntityFound(IEntity entity)
	{
		if (!entity || entity.IsDeleted()) return true;

		BaseActionsManagerComponent actionsManager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (!actionsManager) return true;

		array<BaseUserAction> actions = {};
		actionsManager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			RL_VehicleTitleOfficeAction office = RL_VehicleTitleOfficeAction.Cast(action);
			if (!office || !IsWithinReach(entity, actionsManager)) continue;

			m_FoundEntity = entity;
			m_FoundAction = office;
			return false;
		}

		return true;
	}

	protected bool IsWithinReach(IEntity entity, BaseActionsManagerComponent actionsManager)
	{
		array<UserActionContext> contexts = {};
		actionsManager.GetContextList(contexts);
		foreach (UserActionContext context : contexts)
		{
			vector mat[4];
			if (!context || !context.GetTransformationWorld(mat)) continue;
			if (vector.DistanceSq(mat[3], m_vOrigin) <= m_fReachSq) return true;
		}

		return vector.DistanceSq(entity.GetOrigin(), m_vOrigin) <= m_fReachSq;
	}
}
