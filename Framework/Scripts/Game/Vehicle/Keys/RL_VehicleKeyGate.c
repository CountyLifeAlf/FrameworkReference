//! Owner-or-key-holder check for vehicle actions only the people with a vehicle's keys may use (the Cascadia
//! slide-outs and side door). Unowned vehicles (admin or editor spawns) stay open, as the lock does.
//! Works on the server (keys load from EPF) and on the acting player's client (keys sync to the owner only),
//! so call it for the local player or on the server, never for another player on a client.
class RL_VehicleKeyGate
{
	protected static const int RECHECK_MS = 1000;

	protected string m_sCheckedCharacterId;
	protected int m_iNextCheck;
	protected bool m_bHasKeys;

	//! For prompt checks, which run every frame: the key list is parsed string by string, so the answer is kept
	//! for about a second per character. A stale answer only shows the prompt a moment too long or too short.
	bool HasKeysCached(IEntity actionOwner, IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		string characterId = character.GetCharacterId();
		int now = System.GetTickCount();
		if (characterId == m_sCheckedCharacterId && now < m_iNextCheck)
			return m_bHasKeys;

		m_sCheckedCharacterId = characterId;
		m_iNextCheck = now + RECHECK_MS;
		m_bHasKeys = HasKeys(actionOwner, character);
		return m_bHasKeys;
	}

	static bool HasKeys(IEntity actionOwner, SCR_ChimeraCharacter character)
	{
		if (!actionOwner || !character || character.IsDeleted())
			return false;

		Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(actionOwner, true));
		if (!vehicle || vehicle.IsDeleted())
			return false;

		RL_VehicleManagerComponent vehicleMgr = vehicle.GetManagerComp();
		if (!vehicleMgr)
			return true;

		string ownerId = vehicleMgr.GetOwnerId();
		if (ownerId.IsEmpty())
			return true;

		if (character.GetCharacterId() == ownerId)
			return true;

		int garageId = vehicleMgr.GetGarageId();
		if (garageId <= 0)
			return false;

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(character);
		return keysComp && keysComp.HasVehicleKeyById(garageId);
	}

	static string GetNoKeysReason()
	{
		return "You need this vehicle's keys";
	}
}
