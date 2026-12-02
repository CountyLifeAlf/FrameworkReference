//! "Stand up" for chair parts slotted inside a vehicle (Cascadia Command Center console and briefing chairs).
//! Their cargo compartment plays the Ural bench get-out, which climbs out over the truck bed: it ends about a
//! metre from the chair whatever the door or override exit points say, on a console, in the next chair or on
//! the roof (cascadiaMcc test, 2026-11-04). The exit itself is NARCOS_TeleportGetOutAction's; once the animation
//! is over the owner client moves the character onto the first free stand point around the chair.
class RL_VehicleChairStandUpAction : NARCOS_TeleportGetOutAction
{
	protected static const int PLACE_DELAY_MS = 1200;
	protected static const int PLACE_RETRY_MS = 200;
	protected static const int PLACE_RETRIES = 5;
	protected static const float STAND_CLEARANCE = 0.3;

	//------------------------------------------------------------------------------------------------
	//! Stand points in the chair's space (x right, y up from the seat point, z forward), floor level for a seat
	//! point 0.5 m above it. Diagonally behind first: straight behind is the gap between back-to-back chairs.
	protected void GetStandPoints(notnull array<vector> points)
	{
		points.Insert(Vector(0.5, -0.45, -0.5));
		points.Insert(Vector(-0.5, -0.45, -0.5));
		points.Insert(Vector(0, -0.45, -0.7));
		points.Insert(Vector(1.0, -0.45, 0));
		points.Insert(Vector(-1.0, -0.45, 0));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// picked while still seated, before the climb-out moves the character into another candidate's space
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		IEntity root;
		if (pOwnerEntity) root = pOwnerEntity.GetRootParent();
		vector standLocal;
		bool found;
		if (character && root) found = FindStandPoint(pOwnerEntity, root, character, standLocal);

		super.PerformAction(pOwnerEntity, pUserEntity);

		if (!found) return;
		GetGame().GetCallqueue().CallLater(PlaceOnStandPoint, PLACE_DELAY_MS, false, EPF_NetworkUtils.GetRplId(character), EPF_NetworkUtils.GetRplId(root), standLocal, PLACE_RETRIES);
	}

	//------------------------------------------------------------------------------------------------
	//! First stand point with room for a character, in the root vehicle's space (it can drive or slide meanwhile).
	protected bool FindStandPoint(IEntity chair, IEntity root, IEntity character, out vector standLocal)
	{
		array<vector> points = {};
		GetStandPoints(points);
		array<IEntity> exclude = {character, chair};
		foreach (vector point : points)
		{
			TraceSphere trace = new TraceSphere();
			trace.Radius = STAND_CLEARANCE;
			trace.Start = chair.CoordToParent(point + Vector(0, 0.35, 0));
			trace.End = chair.CoordToParent(point + Vector(0, 1.7, 0));
			trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			trace.ExcludeArray = exclude;
			trace.LayerMask = EPhysicsLayerPresets.Character;
			if (GetGame().GetWorld().TraceMove(trace, null) < 1) continue;
			standLocal = root.CoordToLocal(chair.CoordToParent(point));
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client. Teleport, not SetOrigin: a character standing in the vehicle is attached to it on the server,
	//! and SetOrigin's world position then lands at twice the coordinates.
	protected static void PlaceOnStandPoint(RplId characterId, RplId rootId, vector standLocal, int retries)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(EPF_NetworkUtils.FindEntityByRplId(characterId));
		IEntity root = EPF_NetworkUtils.FindEntityByRplId(rootId);
		if (!character || character.IsDeleted() || !root || root.IsDeleted()) return;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && (controller.IsDead() || controller.IsUnconscious())) return;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access || access.IsInCompartment() || access.IsGettingIn()) return;	// exit refused, or seated again
		if (access.IsGettingOut())
		{
			if (retries > 0) GetGame().GetCallqueue().CallLater(PlaceOnStandPoint, PLACE_RETRY_MS, false, characterId, rootId, standLocal, retries - 1);
			return;
		}

		vector mat[4];
		character.GetWorldTransform(mat);
		mat[3] = root.CoordToParent(standLocal);
		character.Teleport(mat);
	}
}
