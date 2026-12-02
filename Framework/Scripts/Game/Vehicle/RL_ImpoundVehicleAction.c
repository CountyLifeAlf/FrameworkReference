class RL_ImpoundVehicleAction : RL_ProgressBarAction
{
	protected RL_VehicleManagerComponent m_VehicleManagerComponent;
	protected Vehicle m_Vehicle;
	protected SCR_BaseCompartmentManagerComponent m_CompartmentManager;
	

	protected int m_iImpoundState = 98;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		
		m_Vehicle = Vehicle.Cast(pOwnerEntity);
		if (m_Vehicle)
		{
			m_VehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(m_Vehicle);
			m_CompartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(m_Vehicle);
		}
		
		m_fProgressTime = 10000;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Impounding vehicle...";
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Impound Vehicle", pUserEntity);
		
		if (!Replication.IsServer())
			return;
		Print("RL_ImpoundVehicleAction");
			
		if (!m_Vehicle)
			return;
			
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter)
			return;
			
		if (!userCharacter.IsPolice())
		{
			userCharacter.Notify("Only police can impound vehicles", "POLICE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (IsVehicleOccupied())
		{
			userCharacter.Notify("Cannot impound vehicle while people are inside", "POLICE", 5, RL_NotificationType.ERROR);
			return;
		}

		int garageId = 0;
		if (m_VehicleManagerComponent)
		{
			garageId = m_VehicleManagerComponent.GetGarageId();
		}

		DeleteVehicle(m_Vehicle);

		if (garageId > 0)
		{
			RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
			garageHelper.UpdateGarageState(garageId, 0);
		}

		userCharacter.Notify("Vehicle successfully impounded", "POLICE", 5, RL_NotificationType.SUCCESS);
	}
	protected void DeleteVehicle(IEntity vehicle, int retryI = 1)
	{
		if (retryI > 4 || !vehicle)
			return;

		if (RL_Utils.EjectAllPlayers(vehicle))
		{
			retryI++;
			GetGame().GetCallqueue().CallLater(DeleteVehicle, (500*retryI), false, vehicle, retryI);
			return;
		}
		
		Print("[DeleteDebug] DeleteVehicle");SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
	}

	protected bool IsVehicleOccupied()
	{
		if (!m_Vehicle)
			return false;
			
		if (m_Vehicle.IsOccupied())
			return true;
			
		if (m_CompartmentManager)
		{
			array<IEntity> occupants = {};
			m_CompartmentManager.GetOccupants(occupants);
			return !occupants.IsEmpty();
		}
		
		return false;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Impound Vehicle";
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Vehicle)
		{
			SetCannotPerformReason("Vehicle components not found");
			return false;
		}
		
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
		{
			SetCannotPerformReason("No user");
			return false;
		}
		
		if (!userCharacter.IsPolice())
		{
			SetCannotPerformReason("Only police can impound vehicles");
			return false;
		}
		
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}
		
		if (IsVehicleOccupied())
		{
			SetCannotPerformReason("Cannot impound vehicle while people are inside");
			return false;
		}
		
		return true;
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
	
} 