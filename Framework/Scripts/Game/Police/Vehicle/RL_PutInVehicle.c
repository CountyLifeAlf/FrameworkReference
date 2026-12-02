class RL_PutInVehicle : ScriptedUserAction
{
	protected float VEHICLE_SEARCH_RADIUS = 4.0;

	protected IEntity m_NearVehicle;
    protected SCR_ChimeraCharacter m_character;
    protected SCR_ChimeraCharacter m_ownerCharacter;
	protected ref array<IEntity> m_FoundVehicles = {};

	bool AddVehicle(IEntity ent)
	{
		if(!m_FoundVehicles) return false;
		m_FoundVehicles.Insert(ent);
		return true;
	}

	bool FilterVehicles(IEntity ent)
	{
		return (ent.IsInherited(Vehicle));
	}

	protected RplId FindClosestVehicle()
	{
		IEntity eOwner = GetOwner();
		if(!eOwner || eOwner.IsDeleted()) return RplId.Invalid();
		vector ownerOrigin = eOwner.GetOrigin();
		m_FoundVehicles = {};
		GetGame().GetWorld().QueryEntitiesBySphere(ownerOrigin, VEHICLE_SEARCH_RADIUS, AddVehicle, FilterVehicles);
		
		if (m_FoundVehicles.Count() == 0)
			return RplId.Invalid();
			
		IEntity closestVehicle = null;
		float closestDistance = float.MAX;
		
		foreach (IEntity vehicle : m_FoundVehicles)
		{
			if (!vehicle || vehicle.IsDeleted()) continue;
			float distance = vector.Distance(ownerOrigin, vehicle.GetOrigin());
			if (distance < closestDistance)
			{
				closestDistance = distance;
				closestVehicle = vehicle;
			}
		}
		RplId vehicleRplId = EPF_NetworkUtils.GetRplId(closestVehicle);
		if (!vehicleRplId.IsValid())
			return RplId.Invalid();
		
		m_FoundVehicles = {};
		
		return vehicleRplId;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Put in Vehicle", pUserEntity);
		
		if(RL_Utils.IsDedicatedServer()) return;

			
		RplId vehicleRplId = FindClosestVehicle();
		if (!vehicleRplId || !vehicleRplId.IsValid())
			return;
			
		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!targetCharacter || !userCharacter)
			return;

			
		userCharacter.PutCharacterInVehicle(vehicleRplId, EPF_NetworkUtils.GetRplId(pOwnerEntity));
		m_FoundVehicles = null;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Put in Vehicle";
		
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
        SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		SCR_CharacterControllerComponent charController = SCR_CharacterControllerComponent.Cast(m_character.GetCharacterController());
		if (!m_character || !charController || !userCharacter || charController.IsDead() || userCharacter == m_character)
			return false;

		if(userCharacter.IsInVehicle() || m_character.IsInVehicle())
			return false;

		// Police can put handcuffed people in vehicles
		bool canPutInVehicle = false;
		if (userCharacter.IsPolice() && m_character.IsHandcuffed())
			canPutInVehicle = true;
		// Civs can put ziptied people in vehicles
		else if (m_character.IsZiptied())
			canPutInVehicle = true;
		else if (userCharacter.IsMedic() && charController.GetLifeState() != ECharacterLifeState.ALIVE)
			canPutInVehicle = true;
		
		if (!canPutInVehicle)
			return false;

		RplId vehicleRplId = FindClosestVehicle();

		return (vehicleRplId && vehicleRplId.IsValid());
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
        m_character = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
